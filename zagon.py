#!/usr/bin/env python3
"""Odpre ORION prek lokalnega spletnega strežnika, brez zunanjih odvisnosti."""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import argparse
import threading
import webbrowser

ROOT = Path(__file__).resolve().parent

class OrionHandler(SimpleHTTPRequestHandler):
    extensions_map = {
        **SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".js": "text/javascript",
        ".data": "application/octet-stream",
    }

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8000)
    parser.add_argument("--brez-brskalnika", action="store_true", help="Ne odpri brskalnika samodejno.")
    args = parser.parse_args()
    handler = partial(OrionHandler, directory=str(ROOT))
    try:
        server = ThreadingHTTPServer(("127.0.0.1", args.port), handler)
    except OSError as error:
        print(f"Vrat {args.port} ni mogoče uporabiti: {error}.")
        print("Poskusi: python zagon.py --port 8001")
        return 1
    with server:
        url = f"http://127.0.0.1:{server.server_port}/"
        print(f"ORION je na voljo na {url}", flush=True)
        print("Za ustavitev strežnika pritisni Ctrl+C.", flush=True)
        if not args.brez_brskalnika:
            threading.Timer(0.3, webbrowser.open, args=(url,)).start()
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            print("\nStrežnik je ustavljen.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
