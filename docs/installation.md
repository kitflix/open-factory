# Installation and troubleshooting

## Fresh gateway

Use a lab host with TCP ports 18086 and 13000 available and a free MQTT host port. MQTT defaults to 1883. For a side-by-side validation, use `--mqtt-port 11883` and connect the test publisher to that port. The stock Arduino sketch connects to 1883. Use a separate test board and a temporary sketch copy configured for 11883 when validating both installations on one host. Pass `--no-pull` to test with images already cached on the host. The bootstrap runs under the Compose project `open-factory-fresh`, which creates its own containers and named volumes. Keep `.factory-local/credentials.json` alongside those volumes so a rerun can use the same credentials.

Run `python3 scripts/start_fresh.py` from the repository root. By default the broker is reachable only from the gateway and its containers. For Arduino access, pass `--mqtt-bind <gateway-lab-IPv4>` and allow TCP 1883 only from the Arduino or isolated lab subnet in the gateway firewall. Keep the broker away from untrusted clients. The baseline firmware connects anonymously over plain MQTT, so any client that can reach the broker can send lab telemetry. Grafana and InfluxDB are exposed on gateway loopback only, on ports 13000 and 18086 respectively. For remote dashboard viewing, use an SSH tunnel to gateway loopback.

The bootstrap initializes InfluxDB and creates separate bucket-scoped credentials for Telegraf writes and Grafana reads. It generates provisioning copies from the original Grafana imports and provisions the dashboards and Flux datasource automatically. The generated CNC speed trend has a corrected display name. Grafana signs in as `admin` and InfluxDB as `factory-admin`. Passwords are stored in `.factory-local/credentials.json`. Restrict access to that directory, including via filesystem ACLs on Windows.

To stop the fresh stack while retaining data, run:

```sh
docker compose -p open-factory-fresh -f compose.fresh.yaml stop
```

Rerun the bootstrap with the same MQTT bind and port options to start it again. For a status check, replace `stop` with `ps`.

## Arduino UNO R4 WiFi

1. Install the Arduino UNO R4 Boards core, PubSubClient and ArduinoJson 7.
2. In `firmware/factory_simulator/`, copy `secrets.example.h` to `secrets.h`. Set your Wi-Fi SSID, password and gateway lab IP. Keep the private header local.
3. Select Arduino UNO R4 WiFi and upload `factory_simulator.ino`. Open Serial Monitor at 115200 baud. Look for Wi-Fi and MQTT connection messages.
4. Open Grafana Overview and check for CNC-01, IMM-02 and EM-01 telemetry.

| Action | CNC | IMM |
| --- | --- | --- |
| Start | 1 | 6 |
| Idle | 2 | 7 |
| Trigger fault | 3 | 8 |
| Power off | 4 | 9 |
| Reset fault | 5 | 0 |

Use `E` to read and publish the meter and `M` to print the menu.

| Scenario | Serial commands | Expected result |
| --- | --- | --- |
| Both running | `1`, `6`, `E` | 33 kW |
| Both faulted while running | `3`, `8`, `E` | 4.5 kW with both fault codes latched |
| Start while faulted | `1`, `6` | Both reject the command |
| Reset while faulted | `5`, `0` | Both IDLE with fault code NONE |
| Power off with latched faults | `1`, `6`, `3`, `8`, `4`, `9`, `E` | 3 kW with both OFF and fault codes still latched |
| Reset while off | `5`, `0`, `E` | Both stay OFF, codes clear and meter stays at 3 kW |

## Manual gateway setup

On an isolated trusted LAN, copy `.env.example` to `.env`. Run `docker compose up -d mosquitto influxdb`. Open InfluxDB on port 8086 and initialize organization `open-factory` and bucket `factory-data`. Create a write token scoped to that bucket and set `INFLUX_TOKEN` in `.env`. Run `docker compose up -d`.

Open Grafana on port 3000, change the initial admin password and create a Flux datasource called `Factory InfluxDB` with URL `http://influxdb:8086`, organization `open-factory`, default bucket `factory-data` and a bucket-scoped read token. Import all five JSON files from `grafana/dashboards/`, selecting that datasource. Open Open Factory V3 | Overview. Restrict all published ports to the isolated LAN.

## Troubleshooting

- **Wi-Fi fails.** Check the exact SSID and password, including trailing whitespace, and confirm the board can join the lab network.
- **MQTT keeps retrying.** Check the IP in `secrets.h`, which interface the broker is bound to, the configured gateway port and the firewall rule. Use one board per broker with this sketch because its MQTT client ID is fixed.
- **No recent data in Grafana.** Allow one firmware publish interval plus the Telegraf flush interval. Verify `factory_telemetry` in InfluxDB first. Check the three asset tags and the Telegraf write token, then test the Grafana Flux datasource and its read token.
- **Grafana resets a connection just after startup.** Give Grafana time to finish initializing, then check `/api/health` on the Grafana port before opening Overview.
- **Startup times out.** Check Compose service status and confirm ports are available. If the stack has existing InfluxDB data, verify you are using the credentials associated with that instance. Back up volumes and credentials before recovering access.
