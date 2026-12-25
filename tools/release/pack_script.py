#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 HUCraft
# pack the built NBTmonitor files into a signed update for the phone app: build/NBTmonitor-<version>.jar
#
#   python tools/release/pack_script.py <your keystore> <key alias>

import json
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

REPOSITORY = Path(__file__).resolve().parents[2]
PAYLOAD = REPOSITORY / "build" / "payload"


def jarsigner():
    """the signing program of a jdk: from the path, JAVA_HOME or the one android studio brings"""
    homes = [os.environ.get("JAVA_HOME"), Path(os.environ.get("ProgramFiles", "C:/Program Files")) /
             "Android/Android Studio/jbr", "/Applications/Android Studio.app/Contents/jbr/Contents/Home"]
    found = shutil.which("jarsigner")
    for home in filter(None, homes):
        found = found or shutil.which("jarsigner", path=str(Path(home) / "bin"))
    if not found:
        sys.exit("jarsigner not found: install Android Studio or set JAVA_HOME")
    return found


def main(arguments):
    if len(arguments) < 2:
        sys.exit("usage: python tools/release/pack_script.py <keystore> <key alias>")
    keystore, alias, extra = arguments[0], arguments[1], arguments[2:]
    listing = PAYLOAD / "payload.json"
    if not listing.is_file():
        sys.exit("build the car files first: python tools/build/build.py")
    version = json.loads(listing.read_text(encoding="utf-8"))["version"]
    target = REPOSITORY / "build" / f"NBTmonitor-{version}.jar"
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as package:
        for file in sorted(PAYLOAD.iterdir()):
            if file.is_file():
                package.write(file, file.name)
    subprocess.run([jarsigner(), "-keystore", keystore, *extra, str(target), alias], check=True)
    print(f"Signed: {target}\nAttach it to a GitHub release.")


if __name__ == "__main__":
    main(sys.argv[1:])
