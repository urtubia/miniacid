"""Serve only the Cardputer build and the local ESP Web Tools assets."""
import hashlib
import json
import os
import ssl
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit

IMAGE = Path("/firmware/miniacid-cardputer.bin")
ASSETS = {"/": Path("index.html")}
ASSETS.update({"/" + str(path): path for path in Path("dist/web").glob("*.js")})


def read_build():
    image = IMAGE.read_bytes()
    if len(image) != 8 * 1024 * 1024 or image[:1] != b"\xe9" or image[65536] != 0xE9:
        raise ValueError("Expected an 8 MB merged image with bootloader and application.")
    digest = hashlib.sha256(image).hexdigest()
    if IMAGE.with_suffix(".bin.sha256").read_text().split()[:1] != [digest]:
        raise ValueError("Checksum mismatch. Wait for the build to finish or rebuild.")
    return image, digest


class Handler(BaseHTTPRequestHandler):
    def reply(self, content, mime, status=200):
        self.send_response(status)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        self.wfile.write(content)

    def do_GET(self):
        path = urlsplit(self.path).path
        if path in ASSETS:
            mime = "text/html; charset=utf-8" if path == "/" else "text/javascript"
            return self.reply(ASSETS[path].read_bytes(), mime)
        if path != "/manifest.json" and not path.startswith("/build/"):
            return self.send_error(404)

        try:
            image, digest = read_build()
        except OSError:
            return self.reply(b"Run ./platform_arduino/build.sh, then reload this page.", "text/plain", 503)
        except ValueError as error:
            return self.reply(str(error).encode(), "text/plain", 409)

        # Bind both installer requests to the exact bytes shown on the page.
        prefix = f"/build/{digest}/"
        if path == prefix + IMAGE.name:
            return self.reply(image, "application/octet-stream")
        if path not in ("/manifest.json", prefix + "manifest.json"):
            return self.reply(b"Build changed. Reload the page.", "text/plain", 409)
        manifest = {
            "name": "MiniAcid Cardputer ADV",
            "version": digest[:12],
            "new_install_improv_wait_time": 0,
            "builds": [{"chipFamily": "ESP32-S3", "parts": [
                {"path": prefix + IMAGE.name, "offset": 0}
            ]}],
            "sha256": digest,
        }
        self.reply(json.dumps(manifest).encode(), "application/json")


if __name__ == "__main__":
    server = ThreadingHTTPServer(("0.0.0.0", 8080), Handler)
    if os.getenv("HTTPS"):
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain("/cert.pem", "/key.pem")
        server.socket = context.wrap_socket(server.socket, server_side=True)
    server.serve_forever()
