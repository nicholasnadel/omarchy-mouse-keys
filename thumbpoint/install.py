#!/usr/bin/env python3
"""Install the optional touchpad helper for one explicitly selected device."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from control import ROOT, inspect_pad, devices, require_session, active


def install(node, update):
    require_session()
    info = inspect_pad(node)
    launcher = Path.home() / ".local/bin/thumbpoint-zone"
    if active():
        raise ValueError("Stop ThumbPoint with thumbpoint-zone off before updating.")
    if (launcher.exists() or ROOT.exists()) and not update:
        raise ValueError("Helper files exist. Review them before using --update.")
    source = Path(__file__).resolve().parent
    if source == ROOT.resolve():
        raise ValueError("Install from the plugin source directory.")
    with tempfile.TemporaryDirectory() as tmp:
        # Keep the checkout clean and run the gesture tests before installing.
        build = Path(tmp) / "source"
        shutil.copytree(source, build, ignore=shutil.ignore_patterns("reader", "__pycache__"))
        subprocess.run(["bash", "build.sh"], cwd=build, check=True)
        ROOT.mkdir(parents=True, exist_ok=True)
        launcher.parent.mkdir(parents=True, exist_ok=True)
        lua = (build / "zone.lua").read_text().replace("@DEVICE@", info["hypr"])
        (ROOT / "zone.lua").write_text(lua)
        shutil.copy2(build / "reader", ROOT / "reader")
        (ROOT / "device.json").write_text(json.dumps(info) + "\n")
        shutil.copy2(build / "control.py", launcher)
        launcher.chmod(0o755)
    print("Installed. Use the MK bar panel or run thumbpoint-zone on.")
    if not info["readable"]:
        print("Read access required. Run thumbpoint-zone access for this boot.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    options = parser.add_mutually_exclusive_group(required=True)
    options.add_argument("--list", action="store_true")
    options.add_argument("--device", type=Path, help="Exact touchpad link from --list")
    parser.add_argument("--update", action="store_true", help="Replace existing helper files")
    args = parser.parse_args()
    try:
        if args.list:
            for path in devices():
                print(path)
        else:
            install(args.device, args.update)
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
