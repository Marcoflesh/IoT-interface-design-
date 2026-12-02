<div align="center">

<img src="docs/assets/favicon.svg" width="72" alt="Logo de Water Boys">

# Water Boys · Monitoreo de calidad del agua con ESP32

Un ESP32 mide **pH, turbidez, conductividad y temperatura** cada 20 segundos, guarda las lecturas en **ThingSpeak** y en **MariaDB**, y una página web las resume en un **semáforo**.

[**Página en vivo**](https://marcoflesh.github.io/IoT-interface-design-/) · [**Booklet (PDF)**](booklet/Booklet_Water_Boys.pdf) · [**Hardware y manuales**](hardware/) · [**PCB**](hardware/pcb/) · [**Presentación**](presentacion/) · [**Guías**](guias/)

![ESP32](https://img.shields.io/badge/ESP32-WROOM--32-0C2340) ![Arduino](https://img.shields.io/badge/Arduino_IDE-firmware-2E6BB5) ![ThingSpeak](https://img.shields.io/badge/ThingSpeak-canal_privado-1D4F8F) ![MariaDB](https://img.shields.io/badge/MariaDB-11.4-3A4F7A) ![Docker](https://img.shields.io/badge/Docker-compose-0F7C8C) ![GitHub Pages](https://img.shields.io/badge/GitHub_Pages-docs%2F-0b6666)

*TC1004B · Implementación del Internet de las Cosas · Grupo 502 · Tecnológico de Monterrey*

</div>

---

## ¿Qué hace?

| | |
|---|---|
| **Problema** | Revisar si el agua de un tinaco, depósito o pecera está en buen estado requiere un laboratorio, así que casi nunca se revisa a tiempo. |
| **Solución** | Sondas dentro del agua + ESP32 por WiFi + página web con semáforo, historial y alertas que cualquiera entiende. |

```mermaid
flowchart LR
  S[Sensores<br>pH · turbidez · TDS · temperatura] --> E[ESP32<br>esp32-1]
  E -- HTTPS · Write Key --> T[(ThingSpeak<br>canal privado)]
  T -- Read Key --> P[Página<br>GitHub Pages]
  E -- HTTP POST · X-API-Key --> A[API Node<br>nginx :8080]
  A --> M[(MariaDB<br>tabla lecturas)]
  T -. puente cada 60 s .-> M
  M --> L[Página local<br>localhost:8080]
```

## Semáforo

| Color | Regla |
|---|---|
| Verde | Los 4 parámetros en rango |
| Amarillo | 3 o 2 de 4 en rango |
| Rojo | 1 o 0 de 4 en rango |
| Gris | Falta un dato o la última lectura tiene más de 3 min |

| Variable | Rango aceptable | Crítico |
|---|---|---|
| pH | 6.5 a 8.5 | < 6.0 o > 9.0 |
| Turbidez | 0 a 10 % (0 % = agua limpia) | > 15 % |
| Conductividad | 50 a 1500 µS/cm | > 3000 µS/cm |
| Temperatura | 10 a 40 °C | < 5 o > 45 °C |

Los rangos se pueden cambiar en **Ajustes** de la página.

## Estructura del repositorio

```
IoT-interface-design-/
├── booklet/          Booklet del proyecto (PDF) y sus fuentes
├── hardware/         Lista de materiales, pines, manuales de sensores y PCB (KiCad)
├── esp32/            Programas del ESP32
│   ├── calidad_agua/ firmware principal (pH, turbidez, TDS, DS18B20, HC-SR04T, LCD → ThingSpeak + API)
│   └── prueba_red/   prueba de WiFi y de la API
├── docs/             Página web (HTML, CSS, JS, Chart.js) · la publica GitHub Pages
├── api/              API Node + Express, puente ThingSpeak → MariaDB y migraciones SQL
├── docker/           Dockerfile y configuración de nginx
├── guias/            Paso a paso: Fedora, Windows, Docker general y puesta en marcha
├── scripts/          Scripts de Fedora (bash) y Windows (PowerShell)
├── tests/            Pruebas del semáforo
├── presentacion/     Presentación final (PDF y PowerPoint)
├── proyecto/         handoff, trazabilidad y roadmap
├── docker-compose.yml          MariaDB dentro de Docker (Windows, Mac, Linux)
├── docker-compose.fedora.yml   usa la MariaDB instalada en Fedora
├── .env.example                plantilla de contraseñas y llaves
└── index.html · .nojekyll      entrada de GitHub Pages (redirige a docs/)
```

### Programas

| Programa | Lenguaje | Qué hace |
|---|---|---|
| [`esp32/calidad_agua/calidad_agua.ino`](esp32/calidad_agua/calidad_agua.ino) | C++ (Arduino) | Lee los sensores, publica en ThingSpeak y manda a la API |
| [`esp32/prueba_red/prueba_red.ino`](esp32/prueba_red/prueba_red.ino) | C++ (Arduino) | Prueba el WiFi y la llave de la API sin guardar datos |
| [`api/src/app.js`](api/src/app.js) | Node.js | API REST: `POST /api/lecturas`, `GET /api/lecturas`, `GET /api/salud` |
| [`api/src/puente-thingspeak.js`](api/src/puente-thingspeak.js) | Node.js | Copia a MariaDB lo que solo llegó a ThingSpeak, sin duplicar |
| [`api/migraciones/`](api/migraciones/) | SQL | Tabla `lecturas`, vistas y cambios de la base |
| [`docs/js/`](docs/js/) | JavaScript | Página: semáforo, historial, alertas y ajustes |
| [`scripts/`](scripts/) | Bash · PowerShell | Preparar MariaDB, probar conexiones, ver datos y respaldar |

## Empezar

| Si… | Sigue |
|---|---|
| Usas **Fedora** con MariaDB instalada (terminal o DBeaver) | [guias/FEDORA.md](guias/FEDORA.md) |
| Usas **Windows** | [guias/WINDOWS.md](guias/WINDOWS.md) |
| Quieres todo dentro de Docker en cualquier sistema | [guias/GENERAL.md](guias/GENERAL.md) |
| El ESP32 ya está terminado y quieres canal nuevo y base limpia | [guias/PUESTA_EN_MARCHA.md](guias/PUESTA_EN_MARCHA.md) |
| Vas a conectar y programar el ESP32 | [esp32/README.md](esp32/README.md) |

Lo mínimo:

```bash
git clone https://github.com/Marcoflesh/IoT-interface-design-.git
cd IoT-interface-design-
cp .env.example .env                       # llenar contraseñas y llaves; nunca se sube
docker compose --profile thingspeak up -d --build
# Fedora con MariaDB local:
# docker compose -f docker-compose.fedora.yml --profile thingspeak up -d --build
```

Después: página en http://localhost:8080 y estado de la API en http://localhost:8080/api/salud.

> `.env` y `secretos.h` están en `.gitignore`. Nunca pongan la Write API Key ni la `ESP32_API_KEY` en `docs/`: todo lo que está ahí es público.

## Pruebas

```bash
node --test tests/*.test.js            # semáforo
cd api && npm install && npm test      # API (necesita una MariaDB de prueba)
```

## Equipo

**Water Boys**

| Integrante | Matrícula |
|---|---|
| Daniel Cortizo Merelles | A01715091 |
| Isauro Alejandro Garza Elizondo | A01715088 |
| Marco Antonio Hernández Roque | A01709802 |
| Gerardo Silva Esqueda | A01714794 |
