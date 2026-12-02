# Booklet del proyecto

📘 **[Booklet_Water_Boys.pdf](Booklet_Water_Boys.pdf)** · 26 páginas, en el formato del *NodeMCU Project Booklet* de la clase.

| Sección | Contenido |
|---|---|
| Descargas necesarias | Códigos QR al repositorio, la página, Arduino IDE, ESP32, ThingSpeak y Docker |
| 01 · Presentación del kit | ESP32 y los cinco sensores, con sus datos clave |
| 02 · Conexiones | Tabla de pines, reglas, diagrama de conexiones y la PCB |
| 03 · Programa del ESP32 | Arduino IDE, `secretos.h`, partes del firmware, monitor serie, calibración de turbidez y pH, detección de agua y LCD |
| 04 · Nube y base de datos | Arquitectura, canal de ThingSpeak, Docker y tabla de MariaDB |
| 05 · Página web | Las cuatro pantallas, interacción y reglas del semáforo |
| Referencias | Libros de la clase, hojas de datos y lista para replicar |

## Volver a generarlo

Las fuentes están en [`fuente/`](fuente/): `booklet.html` (el contenido), `capturas.py` (capturas de la página con datos de ejemplo) y `construir.py` (códigos QR y PDF).

```bash
pip install segno playwright
python3 booklet/fuente/capturas.py     # solo si cambió la página
python3 booklet/fuente/construir.py    # genera booklet/Booklet_Water_Boys.pdf
```

Los dos scripts usan Google Chrome (`/usr/bin/google-chrome`); si está en otra ruta, pásenla como primer argumento.
