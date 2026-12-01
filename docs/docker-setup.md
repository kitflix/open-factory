# Set up Docker Engine on a fresh Linux gateway

Run the commands in your gateway's terminal as a user with `sudo` access. A VPS uses the same commands as its installed OS. Open Factory's test results are documented in the [release checklist](release-checklist.md).

If `docker run --rm hello-world` and `docker compose version` already succeed as the user who will run Open Factory, skip to [Download Open Factory](../README.md#3-download-open-factory). If the engine works and only the Compose plugin is missing, follow Docker's [plugin installation instructions](https://docs.docker.com/compose/install/linux/).

The commands below assume a fresh installation. If the host already runs Docker or another container runtime, review Docker's distribution-specific instructions for conflicting packages before changing it.

## Ubuntu or Ubuntu-based Linux Mint

Run this block on an Ubuntu desktop, server or VPS with a release listed in Docker's Ubuntu requirements. The same block is the intended route for the **Ubuntu-based edition of Linux Mint** because it selects the upstream Ubuntu codename. Docker does not officially support Mint. Linux Mint Debian Edition is outside this command block. [Docker Engine on Ubuntu](https://docs.docker.com/engine/install/ubuntu/)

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

## Debian or 64-bit Raspberry Pi OS

Run this block on a Debian desktop, server or VPS with a release listed by Docker, or on a Raspberry Pi running **64-bit Raspberry Pi OS**. On a Pi, run `dpkg --print-architecture` first and confirm it prints `arm64`. Docker directs 64-bit Raspberry Pi OS users to its Debian packages. [Docker Engine on Debian](https://docs.docker.com/engine/install/debian/) · [Docker's Raspberry Pi OS guidance](https://docs.docker.com/engine/install/raspberry-pi-os/)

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

## Verify the installation

```sh
sudo docker run --rm hello-world
sudo docker compose version
```

The test container should print `Hello from Docker!` and exit. The second command should print the Compose plugin version. If the first command cannot reach the daemon, check `sudo systemctl status docker`. If Docker cannot download the image, check the gateway's internet access.

## Give the installer user access to Docker

On a standard Docker Engine installation, `sudo docker` controls the root-owned daemon. The Open Factory installer invokes Docker as your current user. For the standard installation documented here, give Docker access to the specific trusted administrator who will run Open Factory.

**Membership in the `docker` group gives root-level control of the gateway.** Members can start containers with access to host files, and programs run by a group member inherit that access. Grant it only to trusted administrators. For an alternative with reduced privileges, see [Docker Rootless mode](https://docs.docker.com/engine/security/rootless/). Open Factory has not been validated in Rootless mode. [Docker's permissions guidance](https://docs.docker.com/engine/install/linux-postinstall/)

Run these as the intended installer user:

```sh
getent group docker >/dev/null || sudo groupadd docker
sudo usermod -aG docker "$USER"
```

Sign out completely and sign back in. For an SSH session, disconnect and reconnect. Then verify that the same commands work without `sudo`:

```sh
docker run --rm hello-world
docker compose version
```

Continue with [downloading Open Factory](../README.md#3-download-open-factory).
