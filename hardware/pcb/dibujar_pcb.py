"""Dibuja una vista simple de la PCB (contorno, pistas, pads y referencias) en SVG.

    python3 hardware/pcb/dibujar_pcb.py        → hardware/pcb/pcb_vista.svg

Solo lee ESP32-PINOUT.kicad_pcb; no necesita KiCad instalado.
"""
import math, pathlib, re

AQUI = pathlib.Path(__file__).resolve().parent
texto = (AQUI / "ESP32-PINOUT.kicad_pcb").read_text(encoding="utf-8")


def leer(s):
    tokens = re.findall(r'\(|\)|"(?:[^"\\]|\\.)*"|[^\s()]+', s)
    pila, actual = [], []
    for t in tokens:
        if t == "(":
            pila.append(actual); actual = []
        elif t == ")":
            hecho = actual; actual = pila.pop(); actual.append(hecho)
        else:
            actual.append(t.strip('"'))
    return actual[0]


def hijos(nodo, nombre):
    return [h for h in nodo if isinstance(h, list) and h and h[0] == nombre]


def uno(nodo, nombre):
    r = hijos(nodo, nombre)
    return r[0] if r else None


arbol = leer(texto)
COLORES = {"/3.3V": "#c0392b", "/5V": "#e67e22", "/GND": "#555", "/TDS": "#2E6BB5", "/TSW": "#8e44ad",
           "/PH": "#0b6666", "/Temp": "#c9a227", "/Trig": "#d35400", "/Echo": "#16a085"}
partes = []
xs, ys = [], []
for g in hijos(arbol, "gr_rect"):
    if uno(g, "layer")[1] == "Edge.Cuts":
        x1, y1 = map(float, uno(g, "start")[1:3]); x2, y2 = map(float, uno(g, "end")[1:3])
        partes.append(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" rx="5" fill="#0f3d2a" stroke="#d9b44a" stroke-width="0.4"/>')
        xs += [x1, x2]; ys += [y1, y2]
for s in hijos(arbol, "segment"):
    x1, y1 = map(float, uno(s, "start")[1:3]); x2, y2 = map(float, uno(s, "end")[1:3])
    w = float(uno(s, "width")[1]); red = uno(s, "net")[1]
    partes.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{COLORES.get(red, "#7fb3a0")}" stroke-width="{max(w, 0.35)}" stroke-linecap="round"/>')
for fp in hijos(arbol, "footprint"):
    at = uno(fp, "at"); fx, fy = float(at[1]), float(at[2]); ang = float(at[3]) if len(at) > 3 else 0.0
    t = math.radians(ang); c, sn = math.cos(t), math.sin(t)
    ref = next((p[2] for p in hijos(fp, "property") if p[1] == "Reference"), "")
    val = next((p[2] for p in hijos(fp, "property") if p[1] == "Value"), "")
    pts = []
    for pad in hijos(fp, "pad"):
        px, py = map(float, uno(pad, "at")[1:3])
        ax, ay = fx + px * c + py * sn, fy - px * sn + py * c
        pts.append((ax, ay))
        forma = pad[3]
        if forma == "rect":
            partes.append(f'<rect x="{ax-0.85}" y="{ay-0.85}" width="1.7" height="1.7" fill="#e0c068"/>')
        else:
            partes.append(f'<circle cx="{ax}" cy="{ay}" r="0.8" fill="#e0c068"/>')
        partes.append(f'<circle cx="{ax}" cy="{ay}" r="0.4" fill="#0f3d2a"/>')
    if pts:
        cx = sum(p[0] for p in pts) / len(pts); cy = sum(p[1] for p in pts) / len(pts)
        etiqueta = ref + ("" if val.startswith("Conn") or val == "R" else f" {val}")
        partes.append(f'<text x="{cx+1.6}" y="{cy}" font-size="1.6" fill="#ffffff" font-family="DejaVu Sans" font-weight="bold">{etiqueta}</text>')
x0, y0, x1, y1 = min(xs) - 2, min(ys) - 2, max(xs) + 2, max(ys) + 2
svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{x0} {y0} {x1-x0} {y1-y0}" width="{(x1-x0)*8:.0f}" height="{(y1-y0)*8:.0f}">'
       + "".join(partes) + "</svg>")
(AQUI / "pcb_vista.svg").write_text(svg, encoding="utf-8")
print("Listo:", AQUI / "pcb_vista.svg")
