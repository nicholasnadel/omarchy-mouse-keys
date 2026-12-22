#!/usr/bin/env python3
"""Session controls for the optional Mouse Keys touchpad helper."""
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
import tempfile
import time

ROOT = Path.home() / ".local/lib/thumbpoint/zone"
SETTINGS = Path.home() / ".local/state/thumbpoint/settings"
RIGHT = SETTINGS.with_name("top-right")
NO_HALO = SETTINGS.with_name("no-halo")
UNIT = "thumbpoint-zone.service"
BY_PATH = Path("/dev/input/by-path")
DEFAULTS = (1, 8, 100, 100)
MODES = ("two-finger", "strip-on", "strip-off")


def get_mode(runtime):
    if (runtime / "thumbpoint-zone-fingers").exists():
        return "two-finger"
    if (runtime / "thumbpoint-zone-strip").exists():
        return "strip-on"
    if (runtime / "thumbpoint-zone-classic").exists():
        return "strip-off"
    return "two-finger"


def select_mode(runtime, mode):
    markers = dict(zip(MODES, ("fingers", "strip", "classic")))
    if mode not in markers:
        raise ValueError("Unknown mode")
    for name, suffix in markers.items():
        path = runtime / ("thumbpoint-zone-" + suffix)
        if name == mode:
            path.touch(mode=0o600)
        else:
            path.unlink(missing_ok=True)


def set_halo(value):
    if value == "off":
        NO_HALO.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        NO_HALO.touch(mode=0o600)
    elif value == "on":
        NO_HALO.unlink(missing_ok=True)
    else:
        raise ValueError("Unknown halo setting")


def select_position(position):
    if position == "right":
        RIGHT.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        RIGHT.touch(mode=0o600)
    elif position == "center":
        RIGHT.unlink(missing_ok=True)
    else:
        raise ValueError("Unknown position")


def require_session():
    if os.geteuid() == 0 or not os.getenv("XDG_RUNTIME_DIR") or not os.getenv("HYPRLAND_INSTANCE_SIGNATURE"):
        raise ValueError("Run as the desktop user in Hyprland.")


def active():
    return subprocess.run(["systemctl", "--user", "is-active", "--quiet", UNIT]).returncode == 0


def output(*args):
    return subprocess.check_output(args, text=True, timeout=4)


def devices():
    for link in sorted(BY_PATH.glob("*-event-*")):
        if link.is_symlink() and link.exists():
            props = output("udevadm", "info", "--query=property", "--name", str(link)).splitlines()
            if "ID_INPUT_TOUCHPAD=1" in props and "ID_INPUT_KEYBOARD=1" not in props:
                yield link


def inspect_pad(link):
    if link not in devices():
        raise ValueError("Select a connected touchpad using a path from --list.")
    node = link.resolve(strict=True)
    if node.parent != Path("/dev/input") or not re.fullmatch(r"event[0-9]+", node.name):
        raise ValueError("Unexpected input node.")
    dev = Path("/sys/class/input") / node.name / "device"
    name = (dev / "name").read_text().rstrip("\n")
    # Only use a device name confirmed by Hyprland. Never guess a numbered suffix.
    hypr = name.lower().replace(" ", "-")
    mice = json.loads(output("hyprctl", "-j", "devices"))["mice"]
    matches = [m["name"] for m in mice if re.fullmatch(re.escape(hypr) + r"(-[0-9]+)?", m["name"])]
    if matches != [hypr] or not re.fullmatch(r"[a-z0-9._:+()-]+", hypr):
        raise ValueError("Could not identify a unique Hyprland touchpad.")
    return dict(path=str(link), name=name, hypr=hypr, node=str(node),
                vendor=(dev / "id/vendor").read_text().strip(),
                product=(dev / "id/product").read_text().strip(), readable=os.access(node, os.R_OK))


def selected():
    saved = json.loads((ROOT / "device.json").read_text())
    live = inspect_pad(Path(saved["path"]))
    if any(live[k] != saved[k] for k in ("name", "hypr", "vendor", "product")):
        raise ValueError("Touchpad identity changed. Review the device before reinstalling.")
    return live


def parse_settings(values):
    if len(values) != 4 or any(not re.fullmatch("[0-9]{1,3}", v) for v in values):
        raise ValueError("Invalid settings")
    enabled, steps, pointer, scroll = map(int, values)
    if enabled > 1 or not 4 <= steps <= 16 or not 25 <= pointer <= 200 or not 25 <= scroll <= 200:
        raise ValueError("Settings out of range")
    return enabled, steps, pointer, scroll


def settings():
    try:
        return parse_settings(SETTINGS.read_text().split())
    except (OSError, ValueError):
        return DEFAULTS


def save(values):
    data = parse_settings(values)
    SETTINGS.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(mode="w", dir=SETTINGS.parent, delete=False) as f:
        print(*data, file=f)
    os.replace(f.name, SETTINGS)


def start():
    pad = selected()
    if not pad["readable"] or not os.access("/dev/uinput", os.W_OK):
        raise ValueError("Check touchpad and uinput access. See the setup guide.")
    if active():
        return
    subprocess.run(["systemd-run", "--user", "--collect", "--unit=" + UNIT,
                    "--property=Type=exec", "--property=PartOf=graphical-session.target",
                    "--property=StandardOutput=null",
                    "--property=ExecStopPost=/usr/bin/python3 " +
                    shlex.quote(str(Path.home() / ".local/bin/thumbpoint-zone")) + " cleanup",
                    "--setenv=HYPRLAND_INSTANCE_SIGNATURE=" + os.environ["HYPRLAND_INSTANCE_SIGNATURE"],
                    str(ROOT / "reader"), pad["path"], pad["vendor"], pad["product"],
                    pad["name"], str(SETTINGS), str(RIGHT), str(NO_HALO)], check=True)
    time.sleep(.35)
    if not active():
        raise ValueError("Reader did not start. Check the user journal.")


def main(args):
    require_session()
    cmd = args[0] if args else "status"
    runtime = Path(os.environ["XDG_RUNTIME_DIR"])
    if cmd == "cleanup":
        subprocess.run(["hyprctl", "eval", "if thumbpoint_zone then thumbpoint_zone.close() end"])
        for name in ("grant", "beat", "precise", "hyper"):
            (runtime / ("thumbpoint-zone-" + name)).unlink(missing_ok=True)
    elif cmd == "access":
        pad = selected()
        if not pad["readable"]:
            subprocess.run(["pkexec", "/usr/bin/setfacl", "-m", f"u:{os.getuid()}:r--", pad["node"]], check=True)
        if not selected()["readable"]:
            raise ValueError("Could not read the selected touchpad.")
    elif cmd == "off":
        if active():
            subprocess.run(["systemctl", "--user", "stop", UNIT], check=True)
    elif cmd == "halo" and len(args) == 2:
        set_halo(args[1])
    elif cmd == "position" and len(args) == 2:
        select_position(args[1])
    elif cmd == "mode" and len(args) == 2:
        select_mode(runtime, args[1])
    elif cmd in MODES or cmd == "on":
        select_mode(runtime, cmd if cmd in MODES else get_mode(runtime))
        start()
    elif cmd == "settings":
        save(args[1:])
    elif cmd in ("status", "panel"):
        print(json.dumps(dict(active=active(), mode=get_mode(runtime), settings=settings(),
                              halo=not NO_HALO.exists(), position="right" if RIGHT.exists() else "center")))
    else:
        raise ValueError("Unknown command")


if __name__ == "__main__":
    try:
        main(sys.argv[1:])
    except (ValueError, OSError, subprocess.SubprocessError, KeyError) as exc:
        sys.exit(str(exc))
