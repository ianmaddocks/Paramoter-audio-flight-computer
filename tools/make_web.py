#!/usr/bin/env python3
"""Build data/index.html from the C++ raw-string template in src/comms/WebPage.h.

The template keeps the existing PV_HAS_SPECTRUM conditional blocks and Version.h URL defaults,
but the resulting HTML is stored in LittleFS rather than in the firmware image.
"""
import os
import re


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "src", "comms", "WebPage.h")
VERSION = os.path.join(ROOT, "src", "Version.h")
OUTPUT = os.path.join(ROOT, "data", "index.html")


def _defines(env):
    result = {}
    for item in env.get("CPPDEFINES", []) or []:
        if isinstance(item, (tuple, list)) and len(item) == 2:
            result[str(item[0])] = str(item[1]).strip('\\"')
        elif isinstance(item, str):
            if item.startswith("-D"):
                item = item[2:]
            name, sep, value = item.partition("=")
            result[name] = value.strip('\\"') if sep else "1"
    return result


def _version_defaults():
    result = {}
    with open(VERSION, encoding="utf-8") as f:
        for line in f:
            m = re.match(r'\s*#define\s+(PV_(?:HELP_RAW_URL|HELP_WEB_URL|REPO))\s+"([^"]*)"', line)
            if m:
                result[m.group(1)] = m.group(2)
    return result


def _select_spectrum_blocks(source, enabled):
    """Remove only the #if PV_HAS_SPECTRUM blocks, without mistaking CSS #selectors for directives."""
    out = []
    active = True
    parents = []
    in_raw = False
    for line in source.splitlines(keepends=True):
        directive = line.strip() if not in_raw else ""
        if directive == "#if PV_HAS_SPECTRUM":
            parents.append(active)
            active = active and enabled
            continue
        if directive == "#endif" and parents:
            active = parents.pop()
            continue
        if active:
            out.append(line)
        for token in re.finditer(r'R"HTML\(|\)HTML"', line):
            in_raw = token.group(0) == 'R"HTML('
    if parents:
        raise ValueError("unclosed PV_HAS_SPECTRUM block in WebPage.h")
    return "".join(out)


def build(env=None):
    env = env or {}
    with open(SOURCE, encoding="utf-8") as f:
        source = f.read()
    defines = _defines(env)
    off = ("0", "false", "False")
    # As in src/Hardware.h: the spectrum is made from the microphone, so no microphone means no spectrum.
    enabled = defines.get("PV_HAS_SPECTRUM", "1") not in off and defines.get("PV_HAS_MIC", "1") not in off
    source = _select_spectrum_blocks(source, enabled)

    start = source.find('R"HTML(')
    end = source.rfind(')HTML"')
    if start < 0 or end < start:
        raise ValueError("WebPage.h: HTML raw-string template not found")
    body = source[start:end + len(')HTML"')]

    values = _version_defaults()
    values.update({k: v for k, v in defines.items() if k in values})
    parts = []
    pos = 0
    raw = re.compile(r'R"HTML\((.*?)\)HTML"', re.DOTALL)
    for match in raw.finditer(body):
        between = body[pos:match.start()]
        macro = between.strip()
        if macro:
            if macro not in values:
                raise ValueError("unexpected C++ between HTML strings: " + repr(macro))
            parts.append(values[macro])
        parts.append(match.group(1))
        pos = match.end()
    if body[pos:].strip() not in ("", ";"):
        raise ValueError("unexpected text after HTML template")
    html = "".join(parts)
    if not html.lstrip().lower().startswith("<!doctype html") or not html.rstrip().lower().endswith("</html>"):
        raise ValueError("generated web page failed its HTML boundary check")

    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    old = None
    if os.path.exists(OUTPUT):
        with open(OUTPUT, encoding="utf-8") as f:
            old = f.read()
    if old != html:
        with open(OUTPUT, "w", encoding="utf-8", newline="\n") as f:
            f.write(html)
    print("Web UI: %d bytes -> %s (spectrum %s)" %
          (len(html.encode("utf-8")), os.path.relpath(OUTPUT, ROOT), "on" if enabled else "off"))


if __name__ == "__main__":
    build()
