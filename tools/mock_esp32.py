"""Simulador del ESP32 para probar la pantalla y el panel sin la placa.

Uso:  python tools/mock_esp32.py   →  http://localhost:8032/pantalla  y  http://localhost:8032/
Sirve los HTML reales de firmware/trendscope_station/pages.h y una API falsa.
Teclas en la consola: no hace falta; usá el botón "Probar oferta" del panel
(PIN cualquiera) o GET /mock/approach y /mock/vote?v=1 para simular eventos.
"""
import json
import os
import re
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAGES = os.path.join(ROOT, "firmware", "trendscope_station", "pages.h")
INO = os.path.join(ROOT, "firmware", "trendscope_station", "trendscope_station.ino")


def extract(name: str) -> str:
    src = open(PAGES, encoding="utf-8").read()
    m = re.search(name + r'\[\] PROGMEM = R"tshtml\((.*?)\)tshtml"', src, re.S)
    if not m:
        sys.exit(f"No encontré {name} en pages.h")
    return m.group(1)


def variants():
    src = open(INO, encoding="utf-8").read()
    block = re.search(r"Variant VARIANTS\[\d+\] = \{(.*?)\n\};", src, re.S).group(1)
    out = []
    for item in re.findall(r"\{(.*?)\}", block, re.S):
        s = re.findall(r'"((?:[^"\\]|\\.)*)"', item)
        out.append(dict(key=s[0], style=s[1], headline=s[2], sub=s[3], bg=s[4], fg=s[5],
                        offerTitle=s[6], offerText=s[7], image=""))
    return out


VARIANTS = variants()
STATE = dict(offerSeq=0, offerUntil=0.0, voteSeq=0, lastVote=0, variant=-1, code="K7P2", offerVariant=0)


def fake_qr(size=33):
    # Patrón de prueba (no es un QR válido): solo sirve para ver el layout.
    rows = []
    for y in range(size):
        row = ""
        for x in range(size):
            finder = any(x0 <= x < x0 + 7 and y0 <= y < y0 + 7 for x0, y0 in ((0, 0), (size - 7, 0), (0, size - 7)))
            row += "1" if (finder or (x * 7 + y * 3) % 5 == 0) else "0"
        rows.append(row)
    return rows


class H(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, code, body, ctype="application/json"):
        data = body.encode("utf-8") if isinstance(body, str) else body
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def approach(self):
        STATE["offerSeq"] += 1
        STATE["offerUntil"] = time.time() + 20
        STATE["offerVariant"] = max(STATE["variant"], 0)

    def do_GET(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        now = time.time()
        if u.path == "/":
            return self.send(200, extract("PANEL_HTML"), "text/html; charset=utf-8")
        if u.path == "/pantalla":
            return self.send(200, extract("SCREEN_HTML"), "text/html; charset=utf-8")
        if u.path == "/api/config":
            return self.send(200, json.dumps(dict(rotationMs=10000, offerMs=20000, variants=VARIANTS)))
        if u.path == "/api/screen":
            STATE["variant"] = int(q.get("v", -1))
            return self.send(200, json.dumps(dict(offerSeq=STATE["offerSeq"], offerActive=now < STATE["offerUntil"],
                                                  voteSeq=STATE["voteSeq"], lastVote=STATE["lastVote"], zone="media",
                                                  present=False, offerVariant=STATE["offerVariant"], offerCode=STATE["code"])))
        if u.path == "/api/offer":
            rows = fake_qr()
            return self.send(200, json.dumps(dict(seq=STATE["offerSeq"], code=STATE["code"], variant=STATE["offerVariant"],
                                                  remainingMs=max(0, int((STATE["offerUntil"] - now) * 1000)),
                                                  size=len(rows), rows=rows)))
        if u.path == "/api/status":
            vs = [dict(key=v["key"], style=v["style"], passes=12 + i * 3, stops=4 + i, approaches=1 + i, offers=1 + i,
                       likes=2 + i, dislikes=1, stopDwellMs=(5 + i) * 1000 * (4 + i), airtimeMs=600000) for i, v in enumerate(VARIANTS)]
            vs.append(dict(key="—", style="sin pantalla", passes=0, stops=0, approaches=0, offers=0, likes=0, dislikes=0,
                           stopDwellMs=0, airtimeMs=0))
            return self.send(200, json.dumps(dict(distanceCm=187.4, referenceCm=320.0, thresholdCm=290.0, zone="media",
                                                  calibrating=False, calOk=True, sessionActive=True, sessionMs=4200,
                                                  sessionApproach=False, screenAlive=STATE["variant"] >= 0,
                                                  variantKey=VARIANTS[STATE["variant"]]["key"] if STATE["variant"] >= 0 else "-",
                                                  clock=time.strftime("%H:%M:%S"), uptimeMs=3_600_000, ip="192.168.4.1",
                                                  variants=vs)))
        if u.path == "/api/sessions":
            return self.send(200, json.dumps([dict(startMs=1000, clock="20:41:07", durationMs=6200, minCm=92.0, kind="se acercó",
                                                   variant="C", code="K7P2", vote=1),
                                              dict(startMs=900, clock="20:39:55", durationMs=3800, minCm=176.0, kind="se frenó",
                                                   variant="A", code="", vote=0),
                                              dict(startMs=800, clock="20:39:12", durationMs=1400, minCm=240.0, kind="pasó",
                                                   variant="B", code="", vote=0)]))
        if u.path == "/api/images":
            return self.send(200, json.dumps(dict(fsOk=True, totalBytes=1441792, usedBytes=8192, maxBytes=430080,
                                                  images=[dict(key=v["key"], url="", bytes=0, extUrl="") for v in VARIANTS])))
        if u.path == "/mock/approach":
            self.approach()
            return self.send(200, '{"ok":true}')
        if u.path == "/mock/vote":
            STATE["voteSeq"] += 1
            STATE["lastVote"] = int(q.get("v", 1))
            return self.send(200, '{"ok":true}')
        return self.send(404, "No encontrado", "text/plain")

    def do_POST(self):
        u = urlparse(self.path)
        if u.path == "/api/test-offer":
            self.approach()
        return self.send(200, '{"ok":true}')


if __name__ == "__main__":
    port = int(os.environ.get("PORT", "8032"))
    print(f"Simulador en http://localhost:{port}/pantalla  y  http://localhost:{port}/")
    ThreadingHTTPServer(("127.0.0.1", port), H).serve_forever()
