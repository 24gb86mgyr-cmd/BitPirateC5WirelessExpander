#!/bin/bash
set -eu
cd "$(dirname "$0")"
python3 - <<'PY'
import http.server,subprocess,sys,webbrowser
with http.server.ThreadingHTTPServer(('127.0.0.1',0),http.server.SimpleHTTPRequestHandler) as server:
    url='http://127.0.0.1:%d/' % server.server_port
    print(url,flush=True)
    if sys.platform=='darwin':
        for app in ('Google Chrome','Microsoft Edge'):
            if subprocess.run(['open','-a',app,url],stderr=subprocess.DEVNULL).returncode==0:
                break
        else: print("Open the address above in Chrome or Edge.",flush=True)
    else: webbrowser.open(url)
    try: server.serve_forever()
    except KeyboardInterrupt: pass
PY
