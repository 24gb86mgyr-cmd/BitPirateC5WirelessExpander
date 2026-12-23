#!/bin/bash
set -eu
cd "$(dirname "$0")"
python3 - <<'PY'
import http.server,webbrowser
with http.server.ThreadingHTTPServer(('127.0.0.1',0),http.server.SimpleHTTPRequestHandler) as server:
    url='http://127.0.0.1:%d/' % server.server_port
    print(url,flush=True)
    webbrowser.open(url)
    try: server.serve_forever()
    except KeyboardInterrupt: pass
PY
