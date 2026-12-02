#!/usr/bin/env python3
"""Fails when data/voice.pak is not the pack the firmware needs: the version in the pack (its record "_version") must equal
kRequiredVersion in src/audio/VoicePack.h, and the records must run exactly to the end of the file.
Run by the GitHub build. Fix: raise kRequiredVersion if the clips changed, then python tools/make_voice.py, and commit both."""
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
need = int(re.search(r"kRequiredVersion\s*=\s*(\d+)", open(os.path.join(ROOT, "src", "audio", "VoicePack.h"), encoding="utf-8").read()).group(1))
data = open(os.path.join(ROOT, "data", "voice.pak"), "rb").read()
if data[:4] != b"PVP1":
    sys.exit("data/voice.pak: not a voice pack")
pos, have, clips = 4, None, 0
while pos + 24 <= len(data):
    name = data[pos:pos + 20].split(b"\0")[0].decode()
    size = struct.unpack_from("<I", data, pos + 20)[0]
    if pos + 24 + size > len(data):
        sys.exit("data/voice.pak: a record is cut short")
    if name == "_version":
        have = struct.unpack_from("<I", data, pos + 24)[0]
    else:
        clips += 1
    pos += 24 + size
if pos != len(data):
    sys.exit("data/voice.pak: bytes after the last record")
if have != need:
    sys.exit(f"data/voice.pak has version {have}, the firmware needs {need}")
print(f"voice pack OK: version {have}, {clips} clips")
