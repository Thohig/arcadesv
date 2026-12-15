#!/usr/bin/env python3
"""Step 1 of the art pipeline: rasterize the prototype's SVG art in a browser.

The web version (platform/web/index.html) draws everything with the prototype's SVG code.
This tool serves the built web site together with tools/bilder/capture/capture.html. Open the
printed address in any modern browser: the page loads the game page in a frame, renders
every figure, pose, creature, item, GUI piece and background layer at the Mac's scale
(480/460, so the picture fills the screen's height; the GUI at 640/900) and sends the pixels back here. They are written as PNG files plus a manifest to
assets/art/, which tools/bilder/build_assets.py turns into the 8-bit data the Mac version draws.

Standard library only. Usage:
    python3 tools/bilder/capture_art.py [build-web/site] [port]
then open http://localhost:8643/capture.html (the tool exits when the page is done), or
capture.html?jul for only the Christmas night's pictures (docs/JUL.md).
"""
import http.server
import json
import os
import struct
import sys
import threading
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SITE = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build-web", "site"))
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 8643
OUT = os.path.join(ROOT, "assets", "art")
CAPTURE_PAGE = os.path.join(ROOT, "tools", "bilder", "capture", "capture.html")


def write_png(path, w, h, rgba):
    """Writes 8-bit RGBA pixels as a PNG file."""
    raw = b"".join(b"\x00" + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))

    def chunk(kind, data):
        c = struct.pack(">I", len(data)) + kind + data
        return c + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


done = threading.Event()


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **k):
        super().__init__(*a, directory=SITE, **k)

    def log_message(self, fmt, *args):
        pass

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def do_GET(self):
        if self.path.split("?")[0] == "/capture.html":
            body = open(CAPTURE_PAGE, "rb").read()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        super().do_GET()

    def do_POST(self):
        n = int(self.headers["Content-Length"])
        body = self.rfile.read(n)
        if self.path.startswith("/save/"):
            name = self.path[len("/save/"):]
            if not all(c.isalnum() or c in "_-" for c in name):
                self.send_error(400)
                return
            w, h = int(self.headers["X-Width"]), int(self.headers["X-Height"])
            if len(body) != w * h * 4:
                self.send_error(400)
                return
            write_png(os.path.join(OUT, name + ".png"), w, h, body)
        elif self.path == "/manifest":
            manifest = json.loads(body)
            # the Christmas pictures captured before stay (capture.html?jul draws them anew), and
            # pictures no longer drawn go
            try:
                with open(os.path.join(OUT, "manifest.json")) as f:
                    manifest["images"] += [i for i in json.load(f)["images"] if i.get("jul")]
            except (OSError, ValueError, KeyError):
                pass
            keep = {i["name"] + ".png" for i in manifest["images"]}
            for name in os.listdir(OUT):
                if name.endswith(".png") and name not in keep:
                    os.remove(os.path.join(OUT, name))
            with open(os.path.join(OUT, "manifest.json"), "w") as f:
                json.dump(manifest, f, indent=1, ensure_ascii=False)
            print("wrote", len(manifest["images"]), "images to", os.path.relpath(OUT, ROOT))
            done.set()
        elif self.path == "/manifest_jul":
            # capture.html?jul: the Christmas night's pictures, put after all the others in place
            # of the ones captured before (docs/JUL.md)
            jul = json.loads(body)["images"]
            with open(os.path.join(OUT, "manifest.json")) as f:
                manifest = json.load(f)
            manifest["images"] = [i for i in manifest["images"] if not i.get("jul")] + jul
            with open(os.path.join(OUT, "manifest.json"), "w") as f:
                json.dump(manifest, f, indent=1, ensure_ascii=False)
            print("wrote", len(jul), "Christmas images to", os.path.relpath(OUT, ROOT))
            done.set()
        else:
            self.send_error(404)
            return
        self.send_response(204)
        self.end_headers()


def main():
    if not os.path.exists(os.path.join(SITE, "index.html")):
        sys.exit("build the web version first: " + SITE)
    os.makedirs(OUT, exist_ok=True)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    print(f"open http://localhost:{PORT}/capture.html")
    done.wait()
    server.shutdown()


if __name__ == "__main__":
    main()
