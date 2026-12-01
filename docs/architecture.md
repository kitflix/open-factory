# Architecture and data contract

Open Factory is an end-to-end industrial IoT telemetry system designed to run on an isolated network. An Arduino UNO R4 WiFi simulates two machines and one three-phase meter. Mosquitto receives MQTT telemetry, Telegraf parses it into InfluxDB 2, and Grafana queries it with Flux.

| MQTT topic | Asset |
| --- | --- |
| factory/plant01/cnc01/telemetry | CNC-01 |
| factory/plant01/imm02/telemetry | IMM-02 |
| factory/plant01/em01/telemetry | EM-01 |

MQTT uses QoS 0. The sketch publishes every 60 seconds, after machine transitions, and after reconnecting. The meter also publishes when its simulated demand changes or the operator requests a reading. Telegraf writes measurement `factory_telemetry` to bucket `factory-data` in organization `open-factory`, deriving tags `plant` and `asset_id` from the topic. The payload also carries `asset_id` and numerical `schema_version` (currently 1).

| Asset | Fields |
| --- | --- |
| Both machines | `machine_state`, `fault_code`, `power_kw`, `production_count`, `reject_count`, `cycle_time_s`, `running_time_s` |
| CNC only | `spindle_rpm`, `spindle_temp_c`, `vibration_rms_mm_s` |
| IMM only | `barrel_temp_c`, `injection_pressure_bar` |
| Energy meter | `voltage_v`, `current_a`, `frequency_hz`, `power_factor`, `power_kw`, `energy_kwh`, `cnc_power_kw`, `imm_power_kw`, `base_load_kw` |

`machine_state` and `fault_code` are stored as strings. Other stored fields are numerical. Machine states are RUNNING, IDLE, FAULT and OFF. Fault codes are SPINDLE_OVERHEAT, INJECTION_OVERPRESSURE and NONE. An OFF machine can still report a latched fault until reset. Reset takes a faulted machine to IDLE and leaves a powered-off machine OFF. Repeated fault samples are observations of one condition.

Total meter demand sums CNC demand, IMM demand and a 3 kW base load. Production counts include rejects. Production, rejects, running time and energy accumulation all reset on reboot. Grafana live cards look back three minutes. Historical panels use the selected dashboard time range.

The Overview links to CNC, IMM, Energy and Alarms. Their respective UIDs are `of-v3-overview`, `of-v3-cnc`, `of-v3-imm`, `of-v3-energy` and `of-v3-alarms`.
