# Open Factory

Open Factory is a local-first, end-to-end industrial IoT system for machine telemetry, energy monitoring and fault visualization. An Arduino UNO R4 WiFi generates telemetry for a simulated CNC machine, injection moulding machine and three-phase energy meter. A Raspberry Pi 5 runs the gateway stack from MQTT ingestion through time-series storage and dashboards.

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
