#!/usr/bin/env python3
"""Upload only the web page to a ParaVario, without replacing LittleFS or erasing flight logs.

Run pio run -e release first to generate data/index.html, then:
  python tools/upload_web.py
  python tools/upload_web.py --host 192.168.4.1
"""
import argparse
import http.client
import os
import socket
import time
import uuid


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAGE = os.path.join(ROOT, "data", "index.html")


def reachable(host):
    try:
        socket.create_connection((host, 80), timeout=3).close()
        return True
    except OSError:
        return False


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--host", help="vario host (default: paravario.local, then 192.168.4.1)")
    args = ap.parse_args()
    if not os.path.isfile(PAGE):
        ap.error("data/index.html not found; run pio run -e release first")
    with open(PAGE, "rb") as f:
        data = f.read()
    if len(data) > 160000:
        ap.error("web page is unexpectedly large (%d bytes)" % len(data))

    hosts = [args.host] if args.host else ["paravario.local", "192.168.4.1"]
    host = next((h for h in hosts if h and reachable(h)), None)
    if not host:
        ap.error("vario not found; join its Wi-Fi or pass --host")
    boundary = uuid.uuid4().hex
    body = (("--%s\r\nContent-Disposition: form-data; name=\"file\"; filename=\"index.html\"\r\n"
             "Content-Type: text/html; charset=utf-8\r\n\r\n") % boundary).encode()
    body += data + ("\r\n--%s--\r\n" % boundary).encode()
    conn = http.client.HTTPConnection(host, 80, timeout=120)
    conn.putrequest("POST", "/api/web?size=%d" % len(data))
    conn.putheader("Content-Type", "multipart/form-data; boundary=" + boundary)
    conn.putheader("Content-Length", str(len(body)))
    conn.endheaders()
    for i in range(0, len(body), 1200):
        conn.send(body[i:i + 1200])
        time.sleep(0.025)
    response = conn.getresponse()
    result = response.read().decode(errors="replace")
    conn.close()
    if response.status != 200:
        raise SystemExit("Upload failed: HTTP %d: %s" % (response.status, result))
    print("Web page installed on %s (%d bytes). Flight logs and other files were not touched." % (host, len(data)))
    print(result)


if __name__ == "__main__":
    main()
