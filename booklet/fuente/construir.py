"""Arma el PDF del booklet a partir de booklet.html.

1. Genera los códigos QR (img/qr_*.svg) con las ligas del proyecto.
2. Abre booklet.html en Chrome sin ventana y lo imprime a ../Booklet_Water_Boys.pdf.

    pip install segno playwright
    python3 booklet/fuente/construir.py            # usa /usr/bin/google-chrome
    python3 booklet/fuente/construir.py RUTA_A_CHROME

Las capturas de la página se toman aparte con capturas.py.
"""
import pathlib, sys
import segno
from playwright.sync_api import sync_playwright

AQUI = pathlib.Path(__file__).resolve().parent
IMG = AQUI / "img"
PDF = AQUI.parent / "Booklet_Water_Boys.pdf"
CHROME = sys.argv[1] if len(sys.argv) > 1 else "/usr/bin/google-chrome"

QRS = {
    "repo": "https://github.com/Marcoflesh/IoT-interface-design-",
    "pagina": "https://marcoflesh.github.io/IoT-interface-design-/",
    "firmware": "https://github.com/Marcoflesh/IoT-interface-design-/tree/main/esp32",
    "hardware": "https://github.com/Marcoflesh/IoT-interface-design-/tree/main/hardware",
    "guias": "https://github.com/Marcoflesh/IoT-interface-design-/tree/main/guias",
    "arduino": "https://www.arduino.cc/en/software",
    "esp32core": "https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html",
    "thingspeak": "https://thingspeak.mathworks.com/",
    "docker": "https://docs.docker.com/engine/install/",
}

IMG.mkdir(exist_ok=True)
for nombre, url in QRS.items():
    segno.make(url, error="m").save(str(IMG / f"qr_{nombre}.svg"), scale=4, border=1, dark="#0C2340")

with sync_playwright() as p:
    nav = p.chromium.launch(executable_path=CHROME)
    pg = nav.new_page()
    pg.goto((AQUI / "booklet.html").as_uri())
    pg.wait_for_load_state("networkidle")
    pg.pdf(path=str(PDF), prefer_css_page_size=True, print_background=True)
    nav.close()
print("Listo:", PDF)
