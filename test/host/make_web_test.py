#!/usr/bin/env python3
"""PC test of tools/make_web.py (the web page built from src/comms/WebPage.h) and of how tools/pio_ota.py loads it."""
import os
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import make_web  # noqa: E402


def built(defines):
    make_web.build({"CPPDEFINES": defines})
    with open(make_web.OUTPUT, encoding="utf-8") as f:
        return f.read()


with tempfile.TemporaryDirectory() as tmp:
    make_web.OUTPUT = os.path.join(tmp, "index.html")
    full = built([])
    assert full.startswith("<!doctype html>") and full.endswith("</html>")  # what POST /api/web checks
    assert "#if PV_" not in full and 'R"HTML(' not in full and ')HTML"' not in full
    assert len(full.encode()) <= 160000  # kWebMaxBytes in src/comms/WebUi.cpp

    no_spectrum = built([("PV_HAS_SPECTRUM", 0)])
    assert len(no_spectrum) < len(full)
    assert built(["PV_HAS_MIC=0"]) == no_spectrum  # no microphone, no spectrum (src/Hardware.h)

    fork = built([("PV_REPO", '\\"someone/fork\\"')])  # escaped as a -D flag in platformio.ini
    assert "someone/fork" in fork and '\\"someone/fork' not in fork

# SCons runs extra scripts without __file__ and with nothing imported for them.
with open(os.path.join(ROOT, "tools", "pio_ota.py"), encoding="utf-8") as f:
    script = f.read()
assert "__file__" not in script.replace("without __file__", "")
assert "\nimport sys\n" in script

print("make_web_test: ok")
