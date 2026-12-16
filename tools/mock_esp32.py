"""Simulador del ESP32 para probar la pantalla y el panel sin la placa.

Uso:  python tools/mock_esp32.py   →  http://localhost:8032/pantalla  y  http://localhost:8032/
Sirve los HTML reales de firmware/trendscope_station_v2/pages.h (o v1 con FW=v1) y una API falsa.
Playlist propia (por ejemplo, el Paseo Aldrey):  PLAYLIST=assets-aldrey/playlist-aldrey.json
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
# FW=v1 sirve el firmware que anda en la placa; por defecto, el v2 (firmware/trendscope_station_v2).
_FW = "trendscope_station" if os.environ.get("FW") == "v1" else "trendscope_station_v2"
PAGES = os.path.join(ROOT, "firmware", _FW, "pages.h")
INO = os.path.join(ROOT, "firmware", _FW, _FW + ".ino")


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
                        offerTitle=s[6], offerText=s[7], image="",
                        teaser=s[9] if len(s) > 9 else "", terms=s[10] if len(s) > 10 else ""))
    return out


VARIANTS = variants()
STATE = dict(offerSeq=0, offerUntil=0.0, voteSeq=0, lastVote=0, variant=-1, code="K7P2", offerVariant=0,
             distance=None, likes=7)
MEDIA = "https://raw.githubusercontent.com/matiasmns/TrendScope/main/media/"
IMAGES = ["", MEDIA + "rabas-volcan.jpg", MEDIA + "c.jpg", MEDIA + "d.jpg", MEDIA + "e.jpg"]
BRAND, ROTATION_MS = "La Filomena", 15000

# PLAYLIST=ruta/a/playlist.json reemplaza las publicidades del firmware por otras (por ejemplo, locales
# de un shopping). Las fotos se sirven desde la carpeta del JSON en /media-local/. No toca el firmware.
PLAYLIST = os.environ.get("PLAYLIST")
PLAYLIST_DIR = None
if PLAYLIST:
    _pl = json.load(open(PLAYLIST, encoding="utf-8"))
    PLAYLIST_DIR = os.path.dirname(os.path.abspath(PLAYLIST))
    BRAND, ROTATION_MS = _pl.get("brand", BRAND), int(_pl.get("rotationMs", ROTATION_MS))
    VARIANTS = [dict(key=v["key"], style=v.get("style", v.get("rubro", "")), headline=v["headline"], sub=v.get("sub", ""),
                     bg=v.get("bg", "#111827"), fg=v.get("fg", "#ffffff"), offerTitle=v["offerTitle"],
                     offerText=v["offerText"], image="", teaser=v.get("teaser", ""), terms=v.get("terms", ""),
                     store=v.get("store", ""), rubro=v.get("rubro", "")) for v in _pl["variants"]]
    IMAGES = [("/media-local/" + v["image"]) if v.get("image") else "" for v in _pl["variants"]]

# Cartel con el nombre del local arriba a la izquierda (solo con PLAYLIST): en un shopping la pantalla rota
# avisos de varios locales y hay que saber de quién es cada uno. Se inyecta acá para no tocar pages.h.
STORE_CHIP = """<style>#storechip{position:fixed;top:4vh;left:4vh;z-index:5;max-width:60vw;padding:2.2vh 3vh;border-radius:2vh;
background:rgba(10,12,16,.72);backdrop-filter:blur(6px);color:#fff;transition:opacity .5s}#storechip.off{opacity:0}
#storechip small{display:block;font-size:2.2vh;letter-spacing:.12em;text-transform:uppercase;opacity:.75}
#storechip b{display:block;font-size:6.4vh;line-height:1.05;margin:.6vh 0}#storechip span{font-size:3vh;opacity:.92}</style>
<div id="storechip" class="off"><small></small><b></b><span></span></div>
<script>(function(){const c=document.getElementById('storechip');
function upd(){const v=cfg&&cfg.variants[current];if(!v||!v.store){c.classList.add('off');return}
c.querySelector('small').textContent=v.rubro||'';c.querySelector('b').textContent=v.store;
c.querySelector('span').textContent=v.headline+(v.sub?' · '+v.sub:'');
c.classList.toggle('off',offerShowing||(typeof nearShown==='function'&&nearShown()))}
const a=applyShow;applyShow=function(i){a(i);upd()};setInterval(upd,500)})();</script></body>"""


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
            page = extract("SCREEN_HTML")
            if PLAYLIST:
                page = page.replace("</body>", STORE_CHIP, 1)
            return self.send(200, page, "text/html; charset=utf-8")
        if u.path.startswith("/media-local/") and PLAYLIST_DIR:
            f = os.path.normpath(os.path.join(PLAYLIST_DIR, u.path[len("/media-local/"):]))
            if not f.startswith(PLAYLIST_DIR + os.sep) or not os.path.isfile(f):
                return self.send(404, "No encontrado", "text/plain")
            ext = os.path.splitext(f)[1].lower()
            ctype = {".png": "image/png", ".webp": "image/webp"}.get(ext, "image/jpeg")
            return self.send(200, open(f, "rb").read(), ctype)
        if u.path == "/api/config":
            vs = [dict(v, image=IMAGES[i] if i < len(IMAGES) else "") for i, v in enumerate(VARIANTS)]
            return self.send(200, json.dumps(dict(rotationMs=ROTATION_MS, offerMs=20000, brand=BRAND, whatsapp=True, variants=vs)))
        if u.path == "/api/screen":
            STATE["variant"] = int(q.get("v", -1))
            return self.send(200, json.dumps(dict(offerSeq=STATE["offerSeq"], offerActive=now < STATE["offerUntil"],
                                                  voteSeq=STATE["voteSeq"], lastVote=STATE["lastVote"],
                                                  zone=("lejos" if STATE["distance"] is None else ("cerca" if STATE["distance"] < 120 else "media")),
                                                  present=STATE["distance"] is not None, distanceCm=STATE["distance"],
                                                  farCm=290, nearCm=120, likes=STATE["likes"],
                                                  offerVariant=STATE["offerVariant"], offerCode=STATE["code"])))
        if u.path == "/api/offer":
            rows = fake_qr()
            return self.send(200, json.dumps(dict(seq=STATE["offerSeq"], code=STATE["code"], variant=STATE["offerVariant"],
                                                  remainingMs=max(0, int((STATE["offerUntil"] - now) * 1000)),
                                                  size=len(rows), rows=rows)))
        if u.path == "/api/status":
            # Datos variados (uno con pocos datos) para ver el ranking y el aviso de muestra chica.
            demo = [(48, 19, 9, 8, 7, 2, 7), (35, 9, 3, 3, 2, 3, 5), (52, 26, 14, 13, 11, 1, 9), (7, 3, 1, 1, 1, 0, 6), (29, 10, 4, 4, 3, 2, 4)]
            vs = []
            for i, v in enumerate(VARIANTS):
                p, st, ap, of, lk, dl, dw = demo[i % len(demo)]
                vs.append(dict(key=v["key"], style=v["style"], passes=p, stops=st, approaches=ap, offers=of,
                               likes=lk, dislikes=dl, stopDwellMs=dw * 1000 * st, airtimeMs=600000 + i * 45000))
            vs.append(dict(key="—", style="sin pantalla", passes=0, stops=0, approaches=0, offers=0, likes=0, dislikes=0,
                           stopDwellMs=0, airtimeMs=0))
            ph = int(now) % 20
            zone = "lejos" if ph < 8 else ("media" if ph < 15 else "cerca")
            dist = None if zone == "lejos" else (187.4 if zone == "media" else 92.0)
            return self.send(200, json.dumps(dict(distanceCm=dist, referenceCm=320.0, thresholdCm=290.0, zone=zone,
                                                  calibrating=False, calOk=True, sessionActive=zone != "lejos",
                                                  sessionMs=(ph - 8) * 1000 if zone != "lejos" else 0,
                                                  sessionApproach=zone == "cerca", screenAlive=STATE["variant"] >= 0,
                                                  variantKey=VARIANTS[STATE["variant"]]["key"] if STATE["variant"] >= 0 else "-",
                                                  clock=time.strftime("%H:%M:%S"), uptimeMs=3_600_000, ip="192.168.4.1",
                                                  rawCm=dist if dist else 318.0, noiseCm=4.0, calBlockedCm=None,
                                                  tune=dict(farCm=300, nearCm=120, deltaCm=30, enterMs=400, stopMs=3000,
                                                            approachMs=1000, gapMs=1200),
                                                  wifi=dict(ssid="", connected=False, staIp="", apIp="192.168.4.1",
                                                            apSsid="TrendScope-Station"),
                                                  variants=vs)))
        if u.path == "/api/live":
            import math
            raw, filt = [], []
            for k in range(60):
                t = now - (59 - k) * 0.1
                ph = int(t) % 20
                base = 318 if ph < 8 else (187 if ph < 15 else 92)
                r = base + int(6 * math.sin(t * 7))
                raw.append(-1 if k % 17 == 5 else r)
                filt.append(base)
            return self.send(200, json.dumps(dict(raw=raw, filt=filt, threshold=290.0, near=120, reference=320.0)))
        if u.path == "/api/wifi-scan":
            return self.send(200, json.dumps([dict(ssid="Celu de Mati", rssi=-48), dict(ssid="La Filomena WiFi", rssi=-71)]))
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
        if u.path == "/mock/near":  # /mock/near?cm=200  (sin cm = se fue)
            STATE["distance"] = float(q["cm"]) if "cm" in q else None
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
