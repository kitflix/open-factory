# First public release checklist

## Local review

- [x] Review firmware topics, payloads, Telegraf mappings and dashboard links.
- [x] Preserve the five import exports and record the CNC label correction in the provisioning path.
- [x] Compile the UNO R4 WiFi sketch with the sample header and Arduino Renesas UNO core 1.6.0. The build used 75,764 bytes of flash and 8,052 bytes of RAM.
- [x] Simulate bootstrap and rerun to check dashboard generation and distinct read/write scopes. The readiness test also verifies retry after a connection reset.
- [x] Document manual install, fresh install and the 33 / 4.5 / 3 kW scenarios.
- [x] Compare live Pi broker and Telegraf settings and record the running images. See Pi baseline below.
- [x] Render the fresh Compose file on the Pi and run it alongside the live stack in a separate Compose project. Verify automatic InfluxDB initialization, scoped read and write use, successful rerun, a healthy Flux datasource and all five provisioned dashboards.
- [ ] Render the manual Compose file with `docker compose config --quiet` and a dummy environment file.
- A second empty-volume run was skipped. The readiness retry passed a local test, and the corrected installer completed on the Pi using the first test project's volumes.
- [x] Verify Arduino publishing for all three assets and confirm 33 kW in the isolated bucket. The operator verified the 4.5 kW fault scenario, start lockout and the reset sequence in Serial Monitor. InfluxDB recorded both machines staying OFF as their faults cleared, with the meter holding at 3 kW.
- [x] Verify energy accumulation at 3 kW. The reported 21.1-second interval added 0.01749 kWh against 0.01761 kWh expected using the stored timestamps.
- [ ] Visually check the Grafana panels and navigation using live test data.
- [ ] Confirm origin and permission to publish the firmware, configs and all dashboard JSON. Review any screenshots or video independently before including them.
- [x] Amit Rana approved the MIT license for project-owned files, copyright 2026 Amit Rana.
- [ ] Review the exact pinned dependency versions before shipping any third-party binaries or firmware builds.
- [x] Review a temporary Git staging copy for ignore rules, whitespace and common credential patterns.
- [x] Review the 22 staged files in the local release repository. Confirm credentials, private notes, unreviewed media and private URLs are excluded.
- [ ] Get owner approval before creating a public repository, pushing or publishing a release.

## Pi baseline

The live Mosquitto and Telegraf config files had different raw hashes from the repository copies. The compared broker directives, Telegraf agent settings, MQTT input and InfluxDB output matched. The live broker has an additional log volume. The live broker, InfluxDB and Grafana publish on all host interfaces. The fresh deployment limits InfluxDB and Grafana to loopback and uses an explicit test-only MQTT bind and port for hardware validation.

Observed on the existing Raspberry Pi 5 with Linux ARM64 and Compose 5.8.1. The reported running image ID matched the SHA-256 shown in each repository digest.

| Component | Running version | Configured image | Observed repository digest |
| --- | --- | --- | --- |
| Mosquitto | 2.1.4 | `eclipse-mosquitto:2` | `sha256:fa12172a051310efe5bcb7a6a11b77bd5faacb82cbacd7742aa758bf024fd8e4` |
| Telegraf | 1.40.4 | `telegraf:1.40.4` | `sha256:ed12bf60e0d634c48d403ed02ae8b67fb3f885cbd939c4d4ba7ea05c05a4741a` |
| InfluxDB | 2.10.1 | `influxdb:2` | `sha256:94e98bf5a07587c91bac4f6059aa2ddc172cd246bbd296852a30654192a38a03` |
| Grafana | 13.3.2 | `grafana/grafana:latest` | `sha256:81556409ba48b2b922e0adb69a2511337d8ba7578f11962eefa6149a2d815101` |

The test used cached images with pulling disabled. On the first run, the InfluxDB connection reset while the database was coming up. The installer now retries that condition. Rerunning against the test volumes completed setup, and a later rerun rebound only the test broker for the spare board.

## Dependency review

Compose pulls upstream images and Arduino installs the board core and libraries separately. This source release has no bundled upstream images, library trees or compiled firmware. Retain upstream notices and review the exact versions and bundled components before redistributing builds or images.

- [ArduinoCore-renesas and WiFiS3](https://github.com/arduino/ArduinoCore-renesas) · Review license and notices for each part of the installed platform.
- [PubSubClient](https://github.com/knolleary/pubsubclient) and [ArduinoJson](https://github.com/bblanchon/ArduinoJson) · Libraries under MIT.
- [Mosquitto](https://github.com/eclipse-mosquitto/mosquitto) · Review the upstream Eclipse license and notices for the selected image.
- [InfluxDB OSS 2.10.1](https://github.com/influxdata/influxdb/blob/v2.10.1/LICENSE) and [Telegraf](https://github.com/influxdata/telegraf) · Review upstream MIT notices.
- [Grafana OSS](https://github.com/grafana/grafana) · AGPL-3.0 with upstream exceptions.
