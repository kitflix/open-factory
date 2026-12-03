# Open Factory

**An open-source, local-first Industrial IoT platform for manufacturing intelligence.**

Open Factory provides an end-to-end architecture for machine telemetry, production monitoring, energy analytics and fault visualization using open-source technologies.

The platform is designed to run on compatible Linux systems with Docker, from low-cost edge devices to industrial computers and on-premises servers.

The reference implementation uses a Raspberry Pi 5 as the edge gateway and an Arduino UNO R4 WiFi to simulate two manufacturing machines and a three-phase energy meter.

The telemetry layer is decoupled from the underlying hardware through MQTT and a documented JSON data contract, allowing compatible microcontrollers, industrial gateways, PLC integrations and software simulators to serve as data sources.

The current release has been validated on Raspberry Pi 5 (Linux ARM64). Other Linux deployment environments are potential targets and have not yet been formally validated.

**Data flow** · Arduino → MQTT/Mosquitto → Telegraf → InfluxDB 2 → Grafana

The installer sets up InfluxDB and provisions the Grafana datasource and five dashboards. The dashboards show machine state, production, energy and simulated faults. Live cards use the last three minutes of telemetry. Production and energy totals are since the Arduino booted.

## Before you start: understand the system

You do not need previous experience with software deployment, Git or Docker. The Arduino simulates a factory; the Linux computer (gateway) collects the readings and displays them in your browser.

```mermaid
flowchart LR
 A[Arduino UNO R4 WiFi] -->|MQTT over Wi-Fi| B[Mosquitto]
 subgraph Gateway["Linux gateway — Docker"]
 B --> C[Telegraf]
 C --> D[InfluxDB]
 D --> E[Grafana]
 end
 E --> F[Web browser]
```

| Component | What it means |
| --- | --- |
| MQTT / Mosquitto | A messaging protocol and the broker that receives machine readings. |
| Telegraf | Collects incoming messages and converts them into database records. |
| InfluxDB | Stores readings with timestamps so you can inspect historical data. |
| Grafana | Displays charts, machine states and faults in your browser. |
| Docker | Packages applications into isolated environments called containers. |
| Docker Compose | Starts and manages those containers together. |

You need an Arduino UNO R4 WiFi, a USB data cable, a compatible Linux gateway (the reference Pi 5 has 4 GB RAM), internet access for setup and a trusted local network connecting the board and gateway. For a new Pi, use [Raspberry Pi Imager](https://www.raspberrypi.com/software/) to install 64-bit Raspberry Pi OS. Ubuntu desktop/server is an alternative; a VPS is a rented remote Linux server.

## 1. Choose your deployment environment

Start with a fresh 64-bit Linux installation and a user who can run administrative commands with `sudo`. The Linux computer hosting Docker is your **gateway**. It can run without a monitor if you can sign in over SSH.

| Gateway | Docker installation route | Open Factory validation |
| --- | --- | --- |
| Raspberry Pi with 64-bit Raspberry Pi OS | Debian packages for ARM64 | Reference hardware is Raspberry Pi 5. See the [validation record](docs/release-checklist.md) for the tested configuration. |
| Ubuntu or Debian desktop/server | Ubuntu or Debian packages for your installed release | Intended target. Formal validation is pending. |
| Linux Mint (Ubuntu-based edition) | Ubuntu package route using the underlying Ubuntu release | Intended target. Formal validation is pending, and Docker does not officially support Mint. |
| VPS running Ubuntu or Debian | Same package route as the installed Linux distribution, with [VPS-specific access rules](#remote-vps) | Intended target. Formal validation is pending. |

## 2. Install Docker

**Where to run commands:** Open Terminal on the Raspberry Pi or Ubuntu computer. On a remote server, connect using SSH with your server username and address. Run gateway commands there unless stated otherwise. Copy and paste each command block. When sudo asks for your Linux password, typing may not display characters; this is normal.

Already have Docker? Run:

```sh
docker run --rm hello-world
docker compose version
```

If both succeed, skip to Step 3. Otherwise choose one of the two options below. These commands are for fresh installations; if you already run another container runtime, review Docker's official instructions before changing packages.

### Option A — Raspberry Pi 5 (64-bit Raspberry Pi OS)

```sh
dpkg --print-architecture
```

Expect `arm64`. If the result is `armhf`, install a 64-bit OS first.

Paste the complete block below, including its last line. It adds Docker's official Debian package source and installs Docker Engine and Compose.

```sh
sh -eu <<'INSTALL_DOCKER'
. /etc/os-release
suite="$VERSION_CODENAME"
sudo apt update
sudo apt install -y ca-certificates curl
sudo install -d -m 0755 /etc/apt/keyrings
sudo curl -fsSL https://download.docker.com/linux/debian/gpg -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc

sudo tee /etc/apt/sources.list.d/docker.sources >/dev/null <<EOF
Types: deb
URIs: https://download.docker.com/linux/debian
Suites: $suite
Components: stable
Architectures: $(dpkg --print-architecture)
Signed-By: /etc/apt/keyrings/docker.asc
EOF

sudo apt update
sudo apt install -y docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin
sudo systemctl enable --now docker
INSTALL_DOCKER
```

### Option B — Ubuntu (desktop, server or VPS)

Use the following block on a supported Ubuntu release. It installs the same software using the Ubuntu package source.

```sh
sh -eu <<'INSTALL_DOCKER'
. /etc/os-release
suite="${UBUNTU_CODENAME:-$VERSION_CODENAME}"
sudo apt update
sudo apt install -y ca-certificates curl
sudo install -d -m 0755 /etc/apt/keyrings
sudo curl -fsSL https://download.docker.com/linux/ubuntu/gpg -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc

sudo tee /etc/apt/sources.list.d/docker.sources >/dev/null <<EOF
Types: deb
URIs: https://download.docker.com/linux/ubuntu
Suites: $suite
Components: stable
Architectures: $(dpkg --print-architecture)
Signed-By: /etc/apt/keyrings/docker.asc
EOF

sudo apt update
sudo apt install -y docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin
sudo systemctl enable --now docker
INSTALL_DOCKER
```

For other Linux distributions, follow the [official Docker installation instructions](https://docs.docker.com/engine/install/). See also [Docker setup details](docs/docker-setup.md).

### Verify and configure Docker permissions

```sh
sudo docker run --rm hello-world
sudo docker compose version
```

Expect "Hello from Docker!" and a Compose version number. If the daemon is unavailable, check `sudo systemctl status docker` (press Q to exit).

Allow your trusted Linux administrator account to run Docker without sudo:

```sh
getent group docker >/dev/null || sudo groupadd docker
sudo usermod -aG docker "$USER"
```

**Security:** membership of the docker group gives root-level control. Only grant this to trusted administrators.

Sign out completely and sign back in (disconnect and reconnect if using SSH). Verify again:

```sh
docker run --rm hello-world
docker compose version
```

Both should work without sudo before you continue.

## 3. Download Open Factory

GitHub hosts the project files. Git is a tool for downloading them and retrieving later updates. Choose either the Git method or the ZIP method, not both.

### Method A — Git

On the gateway, install Git and download the project:

```sh
sudo apt update
sudo apt install -y git
git clone https://github.com/kitflix/open-factory.git
cd open-factory
```

### Method B — ZIP

You can also [download the ZIP](https://github.com/kitflix/open-factory/archive/refs/heads/main.zip), extract it, and open a terminal in the extracted `open-factory-main` folder. On a headless gateway, run the following instead of the Git commands:

```sh
sudo apt update
sudo apt install -y curl unzip
curl -fL https://github.com/kitflix/open-factory/archive/refs/heads/main.zip -o open-factory.zip
unzip open-factory.zip
cd open-factory-main
```

Run `pwd` to see your current directory and `ls` to list its files. You should see `README.md`, `compose.fresh.yaml` and the `scripts` folder.

## 4. Deploy Open Factory

Run these commands from the project folder on the gateway. The current installer requires Python 3.9 or newer on the gateway. Python runs the automatic setup helper; you do not need to write Python code.

```sh
sudo apt update
sudo apt install -y python3
python3 --version
```

For a gateway on a trusted local network with a physical Arduino, find the gateway's LAN IPv4 address with `hostname -I`. If several addresses appear, choose the address on the network the Arduino uses. Enter that address when prompted:

```sh
printf 'Gateway LAN IPv4 address: '
read -r GATEWAY_LAN_IP
python3 scripts/start_fresh.py --mqtt-bind "$GATEWAY_LAN_IP"
```

For a VPS or a first look without a physical board, use the loopback defaults:

```sh
python3 scripts/start_fresh.py
```

The first run downloads images, creates private credentials, initializes InfluxDB, and provisions Grafana. Check the services:

```sh
docker compose -p open-factory-fresh -f compose.fresh.yaml ps --all
```

Expect `mosquitto`, `influxdb`, `telegraf`, and `grafana` to show `Up` or `running`. Grafana can take a little longer to accept connections. The dashboards may show no recent data until a publisher sends telemetry. If a container is restarting or exited, see [checking logs](#7-basic-maintenance) and [troubleshooting](docs/installation.md#troubleshooting).

The planned Docker-only command is `docker compose up -d`. It will become the beginner deployment path after the new initializer is validated. Today, that command selects the [manual setup](docs/installation.md#manual-gateway-setup), which requires separate configuration and uses different port bindings.

## 5. Access Grafana

Sign in as `admin`. Show only the Grafana password on the gateway with the command below. Keep its output and the credentials file private.

```sh
python3 -c 'import json; from pathlib import Path; print(json.loads(Path(".factory-local/credentials.json").read_text())["FACTORY_GRAFANA_PASSWORD"])'
```

### On the gateway

Open [Grafana Overview](http://127.0.0.1:13000/d/of-v3-overview) in the gateway's browser.

### From another computer on the local network

Enable SSH on the gateway if needed. On Raspberry Pi OS, this can be selected in Raspberry Pi Imager or enabled under **Interface Options** in `sudo raspi-config`. On Ubuntu, Debian or Linux Mint, you can install and start the server from the gateway's terminal:

```sh
sudo apt update
sudo apt install -y openssh-server
sudo systemctl enable --now ssh
```

From a terminal on your **other computer**, use your usual gateway SSH username and replace `GATEWAY_LAN_IP` with the gateway address:

```sh
ssh -N -o ExitOnForwardFailure=yes -L 127.0.0.1:13000:127.0.0.1:13000 YOUR_GATEWAY_USER@GATEWAY_LAN_IP
```

Keep the SSH session open and open [Grafana Overview](http://127.0.0.1:13000/d/of-v3-overview) on that computer. This forwards your local port through SSH while Grafana stays private on the gateway.

### Remote VPS

Use the provider's normal SSH login with a key and keep the deployment on the script's default loopback bindings. Allow SSH from trusted source addresses through the provider firewall where practical. Keep MQTT, InfluxDB and Grafana off the public internet. Skip the manual Compose path on a public host because it publishes service ports on all interfaces.

Run the tunnel from your own computer. Replace the user and address with the SSH destination provided by the VPS host:

```sh
ssh -N -o ExitOnForwardFailure=yes -L 127.0.0.1:13000:127.0.0.1:13000 YOUR_VPS_USER@VPS_ADDRESS
```

Open [Grafana Overview](http://127.0.0.1:13000/d/of-v3-overview) while the tunnel is open. The stock Arduino setup below is for a trusted local network. A remote telemetry source needs a separately secured private connection to the VPS. Keep the anonymous broker private.

> Docker-published ports can bypass rules in tools such as UFW. Bind only to the intended interface and use a Docker-aware firewall or an isolated lab network to restrict MQTT clients. [Docker firewall guidance](https://docs.docker.com/engine/network/packet-filtering-firewalls/)

## 6. Connect the Arduino

1. On the computer connected to the Arduino by USB, install [Arduino IDE](https://www.arduino.cc/en/software). In **Boards Manager**, install **Arduino UNO R4 Boards**. In **Library Manager**, install **PubSubClient** and **ArduinoJson 7**.
2. Open `firmware/factory_simulator/factory_simulator.ino` in your local copy of the project. Copy `secrets.example.h` to `secrets.h` in the same folder. Enter the Wi-Fi SSID and password, and set `mqtt_server` to the gateway's **LAN IPv4 address**. Keep `secrets.h` private.
3. Put the Arduino on the trusted network that can reach the gateway. The stock sketch uses broker port `1883`. The gateway must have been started with `--mqtt-bind` set to its address on that network.
4. Select **Arduino UNO R4 WiFi** and the board's USB port in Arduino IDE, then upload. Open **Serial Monitor** at **115200 baud** and look for the Wi-Fi and MQTT connection messages and telemetry from `cnc01`, `imm02`, and `em01`.
5. Open Grafana Overview. Both simulated machines start in RUNNING, and the meter should show **33 kW**. Send `E` in Serial Monitor for an immediate meter reading. See the [serial commands and expected results](docs/installation.md#arduino-uno-r4-wifi) to test faults, resets, and energy readings.

### Try operating the virtual factory

In Arduino IDE's Serial Monitor, send one character at a time.

| Action | CNC-01 | IMM-02 |
| --- | --- | --- |
| Start | 1 | 6 |
| Idle | 2 | 7 |
| Trigger fault | 3 | 8 |
| Power off | 4 | 9 |
| Reset fault | 5 | 0 |

Send M for the menu or E to publish a meter reading. Both running should show 33 kW; both faulted should show 4.5 kW; both off should show 3 kW. Fault codes remain latched until reset, even when the machines are off. Wait for the telemetry to reach Grafana.

## 7. Basic maintenance

Run these commands from the same project folder on the gateway. Use the same MQTT bind and port options whenever you rerun the installer.

| Task | Command |
| --- | --- |
| Start after stopping (loopback defaults) | `python3 scripts/start_fresh.py` |
| Start with the Arduino-accessible LAN bind | `python3 scripts/start_fresh.py --mqtt-bind "$GATEWAY_LAN_IP"` with the variable set to your gateway IP, as shown in step 4 |
| Show status | `docker compose -p open-factory-fresh -f compose.fresh.yaml ps --all` |
| Stop and preserve data | `docker compose -p open-factory-fresh -f compose.fresh.yaml stop` |
| Restart existing containers with their current settings | `docker compose -p open-factory-fresh -f compose.fresh.yaml restart` |
| Follow recent logs | `docker compose -p open-factory-fresh -f compose.fresh.yaml logs --tail=100 -f` (press Ctrl+C to stop watching) |

Before updating, review the release changes and back up the persistent volumes **and** the private `.factory-local/credentials.json` file. For a Git download:

```sh
git pull --ff-only
docker compose -p open-factory-fresh -f compose.fresh.yaml pull
```

Then rerun the same installer command you used in step 4 and check status again. For a ZIP download, stop the stack, extract the new ZIP into a separate folder, and transfer your existing private `.factory-local/credentials.json` into that folder before rerunning the installer with the same settings. Keep the old folder until you verify the update.

`stop` retains the containers and named volumes. The volumes hold stored telemetry and dashboard data. **Adding `--volumes` to Compose `down` deletes the project's named volumes and can erase that data.** Keep the credentials file with the volumes whenever you back up or move the deployment.

## Project documentation

- [Architecture and JSON data contract](docs/architecture.md)
- [Installation details, manual setup and troubleshooting](docs/installation.md)
- [Release validation and known limits](docs/release-checklist.md)
- [MIT License](LICENSE)
