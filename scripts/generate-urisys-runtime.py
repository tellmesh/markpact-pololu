#!/usr/bin/env python3
"""Generate urisys-compatible resolver YAML from profiles/targets.yaml."""

from __future__ import annotations

import argparse
import copy
import sys
from pathlib import Path

try:
    import yaml
except ImportError as exc:  # pragma: no cover
    raise SystemExit("PyYAML required: pip install pyyaml") from exc

ROOT = Path(__file__).resolve().parents[1]
TARGETS_PATH = ROOT / "profiles" / "targets.yaml"
OUT_DIR = ROOT / "profiles"

PROFILE_MAP = {
    "pc-linux-usb-http-mqtt-ticcmd": {
        "file": "urisys.runtime.pc-only.yaml",
        "environment": "pc-linux",
        "authorities": {"tic-t249": "pc-linux-usb-http-mqtt-ticcmd"},
        "transport": "http",
    },
    "esp32-i2c-http-mqtt": {
        "file": "urisys.runtime.esp32-only.yaml",
        "environment": "esp32",
        "authorities": {"tic-t249": "esp32-i2c-http-mqtt"},
        "transport": "http",
    },
    "mqtt-pc": {
        "file": "urisys.runtime.mqtt-pc.yaml",
        "environment": "pc-linux-mqtt",
        "authorities": {"tic-t249": "pc-linux-usb-http-mqtt-ticcmd"},
        "transport": "mqtt",
    },
    "hybrid": {
        "file": "urisys.runtime.hybrid.yaml",
        "environment": "hybrid-lab",
        "authorities": {
            "tic-t249": "pc-linux-usb-http-mqtt-ticcmd",
            "tic-t249-pc": "pc-linux-usb-http-mqtt-ticcmd",
            "tic-t249-esp32": "esp32-i2c-http-mqtt",
        },
        "transport": "http",
        "include_runtime_profiles": True,
    },
}


def load_targets(path: Path) -> dict:
    data = yaml.safe_load(path.read_text(encoding="utf-8")) or {}
    if not isinstance(data, dict):
        raise ValueError(f"expected mapping in {path}")
    return data


def mqtt_meta(data: dict) -> dict:
    block = data.get("mqtt") or {}
    return dict(block) if isinstance(block, dict) else {}


def profile_transport(
    profile: dict,
    profile_name: str,
    *,
    prefer: str,
    mqtt: dict,
) -> dict | None:
    transports = profile.get("transports") or {}
    if not isinstance(transports, dict):
        return None
    platform = "esp32" if "esp32" in profile_name else "pc-linux"

    if prefer == "mqtt":
        block = transports.get("mqtt") if isinstance(transports.get("mqtt"), dict) else {}
        broker = str(block.get("broker") or mqtt.get("native_broker") or "tcp://127.0.0.1:1883")
        base = str(block.get("base") or mqtt.get("base") or "tellmesh/tic-t249")
        endpoint = str(mqtt.get("call_topic") or f"{base}/call/{{request_id}}")
        return {
            "platform": platform,
            "transport": "mqtt",
            "endpoint": endpoint,
            "adapter": "external",
            "options": {
                "broker": broker,
                "response_topic": str(mqtt.get("response_topic") or f"{base}/response/{{request_id}}"),
                "timeout_ms": 15000,
            },
        }

    block = transports.get("http")
    if not isinstance(block, dict):
        for key, value in transports.items():
            if key == "mqtt":
                continue
            if isinstance(value, dict) and value.get("endpoint"):
                block = value
                break
        else:
            return None
    endpoint = str(block.get("endpoint") or "").strip()
    if not endpoint:
        return None
    return {
        "platform": platform,
        "transport": "http",
        "endpoint": endpoint,
        "adapter": "external",
        "options": {"timeout_ms": 15000 if platform == "esp32" else 10000},
    }


def runtime_profiles(profiles: dict, mqtt: dict) -> dict:
    out: dict = {}
    for name, profile in profiles.items():
        if not isinstance(profile, dict):
            continue
        mapped = profile_transport(profile, str(name), prefer="http", mqtt=mqtt)
        if mapped:
            out[str(name)] = mapped
    return out


def build_resolver(data: dict, spec: dict) -> dict:
    profiles = data.get("profiles") or {}
    mqtt = mqtt_meta(data)
    prefer = str(spec.get("transport") or "http")
    targets_out: dict = {}

    for authority, profile_name in spec["authorities"].items():
        profile = profiles.get(profile_name)
        if not isinstance(profile, dict):
            raise KeyError(f"profile {profile_name!r} missing in targets.yaml")
        mapped = profile_transport(profile, profile_name, prefer=prefer, mqtt=mqtt)
        if not mapped:
            raise ValueError(f"no {prefer} mapping for profile {profile_name!r}")
        entry = copy.deepcopy(mapped)
        if spec.get("include_runtime_profiles") and authority == "tic-t249":
            nested = runtime_profiles(profiles, mqtt)
            if nested:
                entry["profiles"] = nested
        targets_out[authority] = entry

    safety = {}
    return {
        "environment": spec["environment"],
        "targets": targets_out,
        "runtime": {
            "default_environment": "mock",
            "dry_run": True,
            "device_profile": {
                "axes": {"x": {"driver": "pololu-tic-t249"}},
                "safety": {
                    "x": {
                        "max_single_move_steps": safety.get("max_single_move_steps", 100000),
                        "max_speed_sps": safety.get("max_speed_sps", 1200),
                    }
                },
            },
        },
    }


def render_header(spec: dict) -> str:
    transport = spec.get("transport") or "http"
    return (
        "# AUTO-GENERATED by scripts/generate-urisys-runtime.py — do not edit by hand.\n"
        "# Source: profiles/targets.yaml\n"
        f"# Profile map: {spec['authorities']}\n"
        f"# Transport: {transport}\n"
        "# Regenerate: make resolver\n"
        "#\n"
        "# MQTT native delegation requires paho-mqtt in urisys/uricore (pip install uricore[mqtt]).\n"
        "\n"
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="exit 1 if outputs drift")
    parser.add_argument("--targets", type=Path, default=TARGETS_PATH)
    parser.add_argument("--out-dir", type=Path, default=OUT_DIR)
    args = parser.parse_args()

    data = load_targets(args.targets)
    drift = False
    for spec in PROFILE_MAP.values():
        out_path = args.out_dir / spec["file"]
        body = yaml.safe_dump(build_resolver(data, spec), sort_keys=False, allow_unicode=True)
        content = render_header(spec) + body
        if args.check:
            if not out_path.is_file() or out_path.read_text(encoding="utf-8") != content:
                print(f"drift: {out_path}", file=sys.stderr)
                drift = True
            continue
        out_path.write_text(content, encoding="utf-8")
        print(f"wrote {out_path}")
    return 1 if drift else 0


if __name__ == "__main__":
    raise SystemExit(main())
