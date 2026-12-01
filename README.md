# Open Factory

**An open-source, local-first Industrial IoT platform for manufacturing intelligence.**

Open Factory provides an end-to-end architecture for machine telemetry, production monitoring, energy analytics and fault visualization using open-source technologies.

The platform is designed to run on compatible Linux systems with Docker, from low-cost edge devices to industrial computers and on-premises servers.

The reference implementation uses a Raspberry Pi 5 as the edge gateway and an Arduino UNO R4 WiFi to simulate two manufacturing machines and a three-phase energy meter.

The telemetry layer is decoupled from the underlying hardware through MQTT and a documented JSON data contract, allowing compatible microcontrollers, industrial gateways, PLC integrations and software simulators to serve as data sources.

The current release has been validated on Raspberry Pi 5 (Linux ARM64). Other Linux deployment environments are potential targets and have not yet been formally validated.

**Data flow** · Arduino → MQTT/Mosquitto → Telegraf → InfluxDB 2 → Grafana

The installer sets up InfluxDB and provisions the Grafana datasource and five dashboards. The dashboards show machine state, production, energy and simulated faults. Live cards use the last three minutes of telemetry. Production and energy totals are since the Arduino booted.

## Deploy the system

On an isolated lab network, install Docker with the Compose plugin and Python 3.9 or newer. From this directory, run:

```sh
python3 scripts/start_fresh.py
```

Use `python` if that is your Python 3 command. After Grafana finishes starting, open [Overview](http://127.0.0.1:13000/d/of-v3-overview) on the gateway and sign in as `admin`. The script stores the generated password in the ignored file `.factory-local/credentials.json`.

To receive telemetry from the Arduino, run the same script with `--mqtt-bind` set to the gateway's IPv4 address on the isolated lab network. Follow the [installation guide](docs/installation.md) to configure the Arduino, exercise the simulator and troubleshoot missing telemetry. It also documents the original manual setup.

See the [architecture and data contract](docs/architecture.md) for topics, fields and state behavior. The fresh setup was tested alongside the existing stack on a Raspberry Pi 5 with Compose 5.8.1 and a separate Arduino UNO R4 WiFi. See the [release checklist](docs/release-checklist.md) for tested versions, differences from the live gateway and remaining checks.

Project source is licensed under the [MIT License](LICENSE).
