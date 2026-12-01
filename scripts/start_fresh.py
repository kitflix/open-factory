"""Start a separate Open Factory lab deployment with scoped InfluxDB tokens."""

import argparse
from ipaddress import IPv4Address
import json
import os
from pathlib import Path
import secrets
import subprocess
import sys
import time
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen


ROOT = Path(__file__).resolve().parents[1]
LOCAL = ROOT / ".factory-local"
CREDENTIALS = LOCAL / "credentials.json"
COMPOSE = [
    "docker", "compose", "-p", "open-factory-fresh", "-f", "compose.fresh.yaml",
]
BUCKET = "/api/v2/buckets?org=open-factory&name=factory-data"


def save_credentials(credentials):
    temporary = CREDENTIALS.with_suffix(".tmp")
    fd = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8") as output:
        json.dump(credentials, output, indent=2)
    temporary.replace(CREDENTIALS)


def prepare_dashboards():
    destination = LOCAL / "dashboards"
    destination.mkdir(exist_ok=True)
    for original in sorted((ROOT / "grafana" / "dashboards").glob("*.json")):
        data = json.loads(
            original.read_text(encoding="utf-8-sig").replace(
                "${DS_INFLUXDB}", "factory-influxdb"
            )
        )
        data.pop("__inputs", None)
        if data["uid"] == "of-v3-cnc":
            for panel in data["panels"]:
                if panel.get("title") == "Spindle speed trend":
                    panel["fieldConfig"]["defaults"]["displayName"] = "Spindle speed trend"
        (destination / original.name).write_text(
            json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )


def influx(path, token, body=None):
    request = Request(
        "http://127.0.0.1:18086" + path,
        data=json.dumps(body).encode() if body is not None else None,
        headers={"Authorization": f"Token {token}", "Content-Type": "application/json"},
    )
    with urlopen(request, timeout=4) as response:
        return json.load(response)


def wait_for_bucket(token):
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        try:
            buckets = influx(BUCKET, token)["buckets"]
            if buckets:
                return buckets[0]
        except (URLError, TimeoutError, ConnectionError):
            pass
        time.sleep(2)
    raise RuntimeError("InfluxDB did not return the lab bucket. Check service status and local credentials.")


def ensure_tokens(credentials, bucket):
    for permission in ("read", "write"):
        key = f"FACTORY_INFLUX_{permission.upper()}_TOKEN"
        if key in credentials:
            continue
        authorization = influx("/api/v2/authorizations", credentials["FACTORY_INFLUX_ADMIN_TOKEN"], {
            "orgID": bucket["orgID"],
            "description": f"Open Factory fresh lab {permission}",
            "permissions": [{
                "action": permission,
                "resource": {"type": "buckets", "id": bucket["id"], "orgID": bucket["orgID"]},
            }],
        })
        credentials[key] = authorization["token"]
        save_credentials(credentials)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mqtt-bind", type=IPv4Address, default=IPv4Address("127.0.0.1"),
                        help="specific gateway IPv4 address for the broker listener")
    parser.add_argument("--mqtt-port", type=int, default=1883, help="broker port published on the gateway")
    parser.add_argument("--no-pull", action="store_true", help="use the existing local Docker images")
    args = parser.parse_args()
    if not 1 <= args.mqtt_port <= 65535:
        parser.error("--mqtt-port must be between 1 and 65535")
    if args.mqtt_bind.is_unspecified or args.mqtt_bind.is_multicast:
        parser.error("--mqtt-bind requires a specific unicast IPv4 address")

    subprocess.run(["docker", "compose", "version"], cwd=ROOT, check=True)
    LOCAL.mkdir(mode=0o700, exist_ok=True)
    if CREDENTIALS.exists():
        credentials = json.loads(CREDENTIALS.read_text(encoding="utf-8"))
    else:
        credentials = {
            "FACTORY_INFLUX_PASSWORD": secrets.token_urlsafe(24),
            "FACTORY_INFLUX_ADMIN_TOKEN": secrets.token_urlsafe(48),
            "FACTORY_GRAFANA_PASSWORD": secrets.token_urlsafe(24),
        }
        save_credentials(credentials)

    prepare_dashboards()
    environment = dict(os.environ, **credentials, FACTORY_MQTT_BIND=str(args.mqtt_bind),
                       FACTORY_MQTT_PORT=str(args.mqtt_port))
    start = COMPOSE + ["up", "-d"]
    if args.no_pull:
        start += ["--pull", "never"]
    subprocess.run(start + ["mosquitto", "influxdb"],
                   cwd=ROOT, env=environment, check=True)
    bucket = wait_for_bucket(credentials["FACTORY_INFLUX_ADMIN_TOKEN"])
    ensure_tokens(credentials, bucket)
    environment.update(credentials)
    subprocess.run(start, cwd=ROOT, env=environment, check=True)
    print("Grafana: http://127.0.0.1:13000/d/of-v3-overview (user: admin)")
    print("InfluxDB: http://127.0.0.1:18086 (user: factory-admin)")
    print("Passwords are stored locally in .factory-local/credentials.json.")


if __name__ == "__main__":
    try:
        main()
    except HTTPError as error:
        sys.exit(f"InfluxDB API request failed (HTTP {error.code}).")
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
