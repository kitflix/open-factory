
#include <WiFiS3.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ==================================================
// NETWORK CONFIGURATION
// ==================================================

#include "secrets.h"
const int mqtt_port = 1883;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);


// ==================================================
// TIMING CONFIGURATION
// ==================================================

const unsigned long PUBLISH_INTERVAL = 60000;
const unsigned long SIMULATION_INTERVAL = 1000;

unsigned long lastSimulation = 0;


// ==================================================
// MACHINE STRUCTURE
// ==================================================

enum MachineState {
  OFF,
  IDLE,
  RUNNING,
  FAULT
};

struct Machine {

  const char* assetId;
  const char* topic;
  const char* faultName;

  unsigned long cycleInterval;
  int rejectProbability;

  float runningPower;
  float idlePower;
  float faultPower;

  float runningTemp;
  float idleTemp;
  float faultTemp;

  MachineState state = RUNNING;

  bool faultActive = false;
  bool publishPending = true;

  float temperature = 30.0;
  float powerKW = 0;

  int spindleRPM = 0;
  float vibration = 0;
  float injectionPressure = 0;

  unsigned long productionCount = 0;
  unsigned long rejectCount = 0;

  uint64_t runningTimeMs = 0;

  unsigned long lastCycle = 0;
  unsigned long lastPublish = 0;
  unsigned long lastUpdate = 0;
};


// ==================================================
// CNC MACHINE CONFIGURATION
// ==================================================

Machine cnc = {
  "cnc01",
  "factory/plant01/cnc01/telemetry",
  "SPINDLE_OVERHEAT",
  30000,
  2,
  12.0, 1.5, 0.5,
  60.0, 35.0, 87.0
};


// ==================================================
// INJECTION MOULDING MACHINE CONFIGURATION
// ==================================================

Machine imm = {
  "imm02",
  "factory/plant01/imm02/telemetry",
  "INJECTION_OVERPRESSURE",
  20000,
  3,
  18.0, 4.0, 1.0,
  210.0, 190.0, 210.0
};


// ==================================================
// FACTORY ENERGY METER
// ==================================================

const char* energyTopic =
  "factory/plant01/em01/telemetry";

const float BASE_LOAD_KW = 3.0;
const float POWER_FACTOR = 0.92;

float voltage = 415.0;
float current = 0.0;
float frequency = 50.0;

float totalPowerKW = 0.0;
double totalEnergyKWh = 0.0;

unsigned long lastEnergyUpdate = 0;
unsigned long lastEnergyPublish = 0;

bool energyPublishPending = true;


// ==================================================
// MACHINE STATE TEXT
// ==================================================

const char* stateToString(MachineState state) {

  switch (state) {
    case RUNNING: return "RUNNING";
    case IDLE:    return "IDLE";
    case FAULT:   return "FAULT";
    case OFF:     return "OFF";
  }

  return "UNKNOWN";
}


// ==================================================
// WIFI CONNECTION
// ==================================================

void connectWiFi() {

  Serial.println("Connecting to WiFi...");

  while (WiFi.status() != WL_CONNECTED) {

    WiFi.begin(ssid, password);
    delay(5000);

    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}


// ==================================================
// MQTT CONNECTION
// ==================================================

void connectMQTT() {

  while (!mqtt.connected()) {

    Serial.print("Connecting to MQTT...");

    if (mqtt.connect("factory-simulator-01")) {

      Serial.println("Connected!");

      cnc.publishPending = true;
      imm.publishPending = true;
      energyPublishPending = true;

    } else {

      Serial.print("Failed, state: ");
      Serial.println(mqtt.state());

      delay(3000);
    }
  }
}


// ==================================================
// MACHINE SIMULATION
// ==================================================

void simulateMachine(Machine &m) {

  float targetTemp = 26.0;

  m.spindleRPM = 0;
  m.injectionPressure = 0;
  m.vibration = 0;

  switch (m.state) {

    case RUNNING:

      m.powerKW = m.runningPower;
      targetTemp = m.runningTemp;

      if (&m == &cnc) {

        m.spindleRPM = random(2800, 3201);
        m.vibration = random(150, 301) / 100.0;

      } else {

        m.injectionPressure = random(80, 121);
      }

      break;

    case IDLE:

      m.powerKW = m.idlePower;
      targetTemp = m.idleTemp;
      m.vibration = 0.2;

      break;

    case FAULT:

      m.powerKW = m.faultPower;
      targetTemp = 30.0;
      m.vibration = 0.1;

      break;

    case OFF:

      m.powerKW = 0;
      targetTemp = 26.0;

      break;
  }

  // Gradual heating and cooling
  m.temperature +=
    (targetTemp - m.temperature) * 0.02;
}


// ==================================================
// PRODUCTION SIMULATION
// ==================================================

void producePart(Machine &m) {

  m.productionCount++;

  Serial.print(m.assetId);
  Serial.print(" | ");

  if (random(0, 100) < m.rejectProbability) {

    m.rejectCount++;
    Serial.print("Rejected part");

  } else {

    Serial.print("Good part");
  }

  Serial.print(" | Total: ");
  Serial.println(m.productionCount);
}


// ==================================================
// ENERGY METER SIMULATION
// ==================================================

void updateEnergy(unsigned long now) {

  unsigned long elapsedMs =
    now - lastEnergyUpdate;

  // Integrate previous power over elapsed time
  totalEnergyKWh +=
    totalPowerKW * (elapsedMs / 3600000.0);

  lastEnergyUpdate = now;

  // Calculate total factory load
  float newPower =
    cnc.powerKW +
    imm.powerKW +
    BASE_LOAD_KW;

  // Publish immediately when power changes
  if (newPower != totalPowerKW) {
    energyPublishPending = true;
  }

  totalPowerKW = newPower;

  // Simulate voltage and frequency
  voltage = random(4100, 4201) / 10.0;
  frequency = random(4990, 5011) / 100.0;

  // Balanced three-phase current calculation
  current = (totalPowerKW * 1000.0) /
            (1.73205 * voltage * POWER_FACTOR);
}


// ==================================================
// PUBLISH MACHINE TELEMETRY
// ==================================================

bool publishTelemetry(Machine &m) {

  JsonDocument doc;

  doc["schema_version"] = 1;
  doc["asset_id"] = m.assetId;

  doc["machine_state"] =
    stateToString(m.state);

  doc["fault_code"] =
    m.faultActive ? m.faultName : "NONE";

  doc["power_kw"] = m.powerKW;

  doc["production_count"] =
    m.productionCount;

  doc["reject_count"] =
    m.rejectCount;

  doc["cycle_time_s"] =
    m.cycleInterval / 1000;

  doc["running_time_s"] =
    m.runningTimeMs / 1000;

  // CNC-specific measurements
  if (&m == &cnc) {

    doc["spindle_rpm"] =
      m.spindleRPM;

    doc["spindle_temp_c"] =
      m.temperature;

    doc["vibration_rms_mm_s"] =
      m.vibration;

  } else {

    // Injection moulding measurements
    doc["barrel_temp_c"] =
      m.temperature;

    doc["injection_pressure_bar"] =
      m.injectionPressure;
  }

  char payload[512];

  serializeJson(doc, payload, sizeof(payload));

  if (mqtt.publish(m.topic, payload)) {

    Serial.print(m.assetId);
    Serial.println(" | Telemetry published");
    Serial.println(payload);

    return true;
  }

  Serial.println("Machine publish failed");

  return false;
}


// ==================================================
// PUBLISH ENERGY METER TELEMETRY
// ==================================================

bool publishEnergyMeter() {

  JsonDocument doc;

  doc["schema_version"] = 1;
  doc["asset_id"] = "em01";

  doc["voltage_v"] = voltage;
  doc["current_a"] = current;
  doc["frequency_hz"] = frequency;
  doc["power_factor"] = POWER_FACTOR;

  doc["power_kw"] = totalPowerKW;
  doc["energy_kwh"] = totalEnergyKWh;

  doc["cnc_power_kw"] = cnc.powerKW;
  doc["imm_power_kw"] = imm.powerKW;
  doc["base_load_kw"] = BASE_LOAD_KW;

  char payload[512];

  serializeJson(doc, payload, sizeof(payload));

  if (mqtt.publish(energyTopic, payload)) {

    Serial.println("em01 | Telemetry published");
    Serial.println(payload);

    return true;
  }

  Serial.println("Energy meter publish failed");

  return false;
}


// ==================================================
// CHANGE MACHINE STATE
// ==================================================

void changeState(Machine &m,
                 MachineState newState) {

  if (m.state == newState) {
    return;
  }

  unsigned long now = millis();

  // Account for energy before changing power
  updateEnergy(now);

  // Update running time before changing state
  if (m.state == RUNNING) {
    m.runningTimeMs += now - m.lastUpdate;
  }

  m.lastUpdate = now;

  m.state = newState;
  m.lastCycle = now;

  simulateMachine(m);

  // Recalculate factory power
  updateEnergy(millis());

  m.publishPending = true;

  Serial.print(m.assetId);
  Serial.print(" | State: ");
  Serial.println(stateToString(m.state));
}


// ==================================================
// MACHINE CONTROL FUNCTIONS
// ==================================================

void startMachine(Machine &m) {

  if (m.faultActive) {

    Serial.println("Reset fault first!");

  } else {

    changeState(m, RUNNING);
  }
}


void idleMachine(Machine &m) {

  if (m.faultActive) {

    Serial.println("Reset fault first!");

  } else {

    changeState(m, IDLE);
  }
}


void triggerFault(Machine &m) {

  if (m.state != RUNNING) {

    Serial.println("Machine must be running");
    return;
  }

  m.faultActive = true;
  m.temperature = m.faultTemp;

  changeState(m, FAULT);
}


void resetFault(Machine &m) {

  if (m.faultActive) {

    m.faultActive = false;

    // Preserve powered-off state
    if (m.state != OFF) {
      changeState(m, IDLE);
    }

    m.publishPending = true;

    Serial.print(m.assetId);
    Serial.println(" | Fault cleared");

  } else {

    Serial.println("No active fault");
  }
}


// ==================================================
// SERIAL CONTROL MENU
// ==================================================

void printMenu() {

  Serial.println();
  Serial.println("===== OPEN FACTORY IoT LAB =====");

  Serial.println();
  Serial.println("CNC-01");
  Serial.println("1 - Start");
  Serial.println("2 - Idle");
  Serial.println("3 - Trigger fault");
  Serial.println("4 - Power off");
  Serial.println("5 - Reset fault");

  Serial.println();
  Serial.println("IMM-02");
  Serial.println("6 - Start");
  Serial.println("7 - Idle");
  Serial.println("8 - Trigger fault");
  Serial.println("9 - Power off");
  Serial.println("0 - Reset fault");

  Serial.println();
  Serial.println("E - Show energy meter");
  Serial.println("M - Show menu");

  Serial.println("================================");
}


// ==================================================
// HANDLE SERIAL COMMANDS
// ==================================================

void handleCommands() {

  if (!Serial.available()) {
    return;
  }

  char command = Serial.read();

  switch (command) {

    case '1': startMachine(cnc); break;
    case '2': idleMachine(cnc); break;
    case '3': triggerFault(cnc); break;
    case '4': changeState(cnc, OFF); break;
    case '5': resetFault(cnc); break;

    case '6': startMachine(imm); break;
    case '7': idleMachine(imm); break;
    case '8': triggerFault(imm); break;
    case '9': changeState(imm, OFF); break;
    case '0': resetFault(imm); break;

    case 'e':
    case 'E':

      updateEnergy(millis());

      Serial.println();
      Serial.println("===== ENERGY METER =====");

      Serial.print("CNC power: ");
      Serial.println(cnc.powerKW);

      Serial.print("IMM power: ");
      Serial.println(imm.powerKW);

      Serial.print("Base load: ");
      Serial.println(BASE_LOAD_KW);

      Serial.print("Total power (kW): ");
      Serial.println(totalPowerKW);

      Serial.print("Total energy (kWh): ");
      Serial.println(totalEnergyKWh, 4);

      Serial.println("========================");

      energyPublishPending = true;

      break;

    case 'm':
    case 'M':

      printMenu();

      break;
  }
}


// ==================================================
// TRACK MACHINE RUNNING TIME
// ==================================================

void updateRunningTime(Machine &m,
                       unsigned long now) {

  if (m.state == RUNNING) {

    m.runningTimeMs += now - m.lastUpdate;
  }

  m.lastUpdate = now;
}


// ==================================================
// PROCESS MACHINE
// ==================================================

void processMachine(Machine &m,
                    unsigned long now) {

  // Manufacture parts only while running
  if (m.state == RUNNING) {

    if (now - m.lastCycle >= m.cycleInterval) {

      m.lastCycle = now;
      producePart(m);
    }
  }

  // Periodic or immediate telemetry
  if (m.publishPending ||
      now - m.lastPublish >= PUBLISH_INTERVAL) {

    if (publishTelemetry(m)) {

      m.lastPublish = now;
      m.publishPending = false;
    }
  }
}


// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(115200);
  delay(2000);

  Serial.println("Open Factory IoT Lab");
  Serial.println("Three Asset Factory Simulator");

  randomSeed(analogRead(A0));

  connectWiFi();

  mqtt.setServer(mqtt_server, mqtt_port);
  mqtt.setBufferSize(1024);

  connectMQTT();

  unsigned long now = millis();

  // Initialize CNC timers
  cnc.lastCycle = now;
  cnc.lastPublish = now;
  cnc.lastUpdate = now;

  // Initialize IMM timers
  imm.lastCycle = now;
  imm.lastPublish = now;
  imm.lastUpdate = now;

  // Initialize machine parameters
  imm.temperature = 190.0;

  simulateMachine(cnc);
  simulateMachine(imm);

  // Initialize energy meter
  lastEnergyUpdate = millis();
  lastEnergyPublish = lastEnergyUpdate;

  totalPowerKW =
    cnc.powerKW +
    imm.powerKW +
    BASE_LOAD_KW;

  updateEnergy(lastEnergyUpdate);

  lastSimulation = millis();

  printMenu();
}


// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  // Maintain WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  // Maintain MQTT connection
  if (!mqtt.connected()) {
    connectMQTT();
  }

  mqtt.loop();

  unsigned long now = millis();

  // Track independent machine running times
  updateRunningTime(cnc, now);
  updateRunningTime(imm, now);

  // Handle manual machine controls
  handleCommands();

  now = millis();

  // Update simulated measurements every second
  if (now - lastSimulation >= SIMULATION_INTERVAL) {

    lastSimulation = now;

    simulateMachine(cnc);
    simulateMachine(imm);

    updateEnergy(now);
  }

  // Process both machines independently
  processMachine(cnc, millis());
  processMachine(imm, millis());

  now = millis();

  // Publish energy meter telemetry
  if (energyPublishPending ||
      now - lastEnergyPublish >= PUBLISH_INTERVAL) {

    updateEnergy(now);

    if (publishEnergyMeter()) {

      lastEnergyPublish = now;
      energyPublishPending = false;
    }
  }
}
