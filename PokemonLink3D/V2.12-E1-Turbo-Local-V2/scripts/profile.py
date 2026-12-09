#!/usr/bin/env python3
"""Select a simulator cap without changing the firmware or wiring."""
from pathlib import Path
import argparse
import shutil
ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("profile", choices=["fast","real"])
args = parser.parse_args()
source = ROOT / "profiles" / ("diagram." + args.profile + ".json")
dest = ROOT / "diagram.json"
shutil.copyfile(source, dest)
print(f"Profile {args.profile.upper()} active; restart Wokwi. Firmware unchanged.")
