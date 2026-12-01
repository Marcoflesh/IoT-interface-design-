"""Toma las capturas de la página (docs/) que usa el booklet.

Levanta un servidor local que sirve docs/ y una API falsa con lecturas de
EJEMPLO (no son mediciones reales), abre la página en Chrome sin ventana y
guarda las capturas en booklet/fuente/img/.

    pip install playwright && python3 booklet/fuente/capturas.py
"""
import datetime, http.server, json, math, pathlib, socketserver, sys, threading
from playwright.sync_api import sync_playwright

RAIZ = pathlib.Path(__file__).resolve().parents[2]
DOCS = RAIZ / "docs"
SALIDA = pathlib.Path(__file__).resolve().parent / "img"
CHROME = sys.argv[1] if len(sys.argv) > 1 else "/usr/bin/google-chrome"

ahora = datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0)
LECTURAS = []
N = 90
for i in range(N):
    t = ahora - datetime.timedelta(seconds=20 * (N - 1 - i))
    ph = 7.2 + 0.15 * math.sin(i / 7)
    turb = 3 + 1.5 * math.sin(i / 9)
    cond = 620 + 40 * math.sin(i / 11)
    temp = 23 + 1.2 * math.sin(i / 13)
    if 40 <= i < 52:          # episodio de ejemplo: el agua se calienta y se enturbia
        temp = 41.5
        turb = 12.5
    if 46 <= i < 49:          # y el pH sale de rango
        ph = 9.2
    LECTURAS.append({"id": i + 1, "fecha": t.strftime("%Y-%m-%dT%H:%M:%S.000Z"),
                     "dispositivo": "esp32-1", "ph": round(ph, 2), "turbidez": round(turb, 2),
                     "conductividad": round(cond), "temperatura": round(temp, 2), "rssi": -58})


class Servidor(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **k):
        super().__init__(*a, directory=str(DOCS), **k)

    def log_message(self, *a):
        pass

    def do_GET(self):
        if self.path.startswith("/api/lecturas"):
            cuerpo = json.dumps({"lecturas": LECTURAS}).encode()
        elif self.path.startswith("/api/salud"):
            cuerpo = json.dumps({"ok": True, "lecturas": N, "ultima": LECTURAS[-1]["fecha"]}).encode()
        else:
            return super().do_GET()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(cuerpo)


socketserver.TCPServer.allow_reuse_address = True
srv = socketserver.TCPServer(("127.0.0.1", 8769), Servidor)
threading.Thread(target=srv.serve_forever, daemon=True).start()
URL = "http://127.0.0.1:8769/"
SALIDA.mkdir(parents=True, exist_ok=True)

with sync_playwright() as p:
    nav = p.chromium.launch(executable_path=CHROME)
    for nombre, vista in [("movil", {"width": 390, "height": 844}), ("escritorio", {"width": 1280, "height": 800})]:
        pg = nav.new_page(viewport=vista, device_scale_factor=2)
        pg.goto(URL)
        pg.evaluate("localStorage.setItem('calidadAgua.ajustes.v1', JSON.stringify({fuente:'api'}))")
        pg.reload()
        pg.wait_for_timeout(1500)
        pg.screenshot(path=str(SALIDA / f"{nombre}_inicio.png"))
        for ruta in ["historial/temperatura", "alertas", "ajustes"]:
            pg.goto(URL + "#" + ruta)
            pg.wait_for_timeout(1000)
            pg.screenshot(path=str(SALIDA / f"{nombre}_{ruta.split('/')[0]}.png"))
        pg.close()
    nav.close()
srv.shutdown()
print("Capturas en", SALIDA)
