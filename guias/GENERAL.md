# Guía general con Docker (cualquier sistema)

Levanta todo dentro de Docker, **incluida MariaDB**: página, API, base de datos y Adminer. Sirve en Windows, Mac o Linux.

> ¿Fedora con MariaDB ya instalada? Usa [FEDORA.md](FEDORA.md). ¿Windows con PowerShell? [WINDOWS.md](WINDOWS.md). ¿ESP32 terminado, canal nuevo y base limpia? [PUESTA_EN_MARCHA.md](PUESTA_EN_MARCHA.md).

| Servicio | Qué es | Dirección |
|---|---|---|
| `web` | nginx: la página y el acceso a la API (`/api`) | http://localhost:8080 |
| `api` | Node + Express: recibe lecturas del ESP32 y las guarda | (interno, vía `/api`) |
| `db` | MariaDB 11.4 con la tabla `lecturas` | localhost:3306 |
| `adminer` | Ver y consultar la base desde el navegador | http://localhost:8081 |
| `puente` | Copia ThingSpeak → MariaDB (perfil `thingspeak`) | — |

## Paso 0 · Lo que necesitan instalado

1. **Docker Desktop** (Windows/Mac) o Docker Engine (Linux). Verifiquen con `docker --version`.
2. **Git** y una cuenta de **GitHub**.
3. Una cuenta gratuita de **ThingSpeak** (se entra con cuenta de MathWorks).
4. Arduino IDE con la placa ESP32 (ya lo tienen).

## Paso 1 · Configurar contraseñas (`.env`)

```bash
git clone https://github.com/Marcoflesh/IoT-interface-design-.git
cd IoT-interface-design-
cp .env.example .env          # en Windows (PowerShell): copy .env.example .env
```

Abran `.env` y cambien las dos contraseñas y la `ESP32_API_KEY`. Para generar una llave:

```bash
python -c "import secrets; print(secrets.token_hex(16))"
```

`.env` está en `.gitignore`: **nunca se sube a GitHub**.

## Paso 2 · Levantar todo con Docker

```bash
docker compose up -d --build
docker compose ps             # los 4 servicios deben decir "running" (db: "healthy")
```

Revisen:

- http://localhost:8080 → la página (arranca leyendo ThingSpeak; en Ajustes se cambia a MariaDB).
- http://localhost:8080/api/salud → debe responder `{"ok":true,"base":"MariaDB","lecturas":0,...}`.
- http://localhost:8081 → Adminer. Sistema: **MariaDB/MySQL**, servidor: `db`, usuario y contraseña de su `.env`, base: `calidad_agua`.

Comandos útiles:

| Para | Comando |
|---|---|
| Ver logs de la API | `docker compose logs -f api` |
| Apagar (los datos se conservan) | `docker compose down` |
| Borrar también la base de datos | `docker compose down -v` |

Los cambios dentro de `docs/` se ven con solo recargar el navegador. Si cambian algo en `api/`, corran `docker compose up -d --build api`.

## Paso 3 · Crear el canal en ThingSpeak

1. En thingspeak.mathworks.com: **Channels → My Channels → New Channel**.
2. Llenen los campos **en este orden** (la página depende de él): Field 1 `pH`, Field 2 `Turbidez`, Field 3 `Conductividad`, Field 4 `Temperatura`.
3. **Save Channel** y anoten el **Channel ID**.
4. Pestaña **API Keys**: copien la **Write API Key** (para el ESP32) y la **Read API Key** (para la página).
5. En **Sharing** dejen el canal privado y copien la **Read API Key**: la usan el puente y la página.

## Paso 4 · Firmware: ESP32 → ThingSpeak + MariaDB (en lugar de Ubidots)

> Conexión del ESP32 a la laptop o a la red del Tec, sensores reales y diagnóstico de red: [esp32/README.md](../esp32/README.md). Suban primero `esp32/prueba_red/prueba_red.ino`.

1. Saquen la **IP de la laptop** que corre Docker (misma red WiFi que el ESP32):
   Windows `ipconfig` (Adaptador Wi-Fi → IPv4) · Mac `ipconfig getifaddr en0` · Linux `hostname -I`.
2. Copien `esp32/secretos.example.h` como `esp32/calidad_agua/secretos.h` y llenen: WiFi, `TS_WRITE_KEY`, `API_URL` (ej. `http://192.168.1.50:8080/api/lecturas`) y `API_KEY` (la misma `ESP32_API_KEY` del `.env`).
3. Suban `esp32/calidad_agua/calidad_agua.ino` (librerías OneWire, DallasTemperature y LiquidCrystal). Es el programa del equipo con la `X-API-Key` y los campos que pide la API.
4. Monitor serie: cada 20 s debe salir `API -> 201 guardado en MariaDB`.

Qué significa cada respuesta de la API:

| Código | Significado |
|---|---|
| 201 | Guardado en MariaDB |
| 400 | Dato inválido (texto, `nan` o valor físicamente imposible); el mensaje dice cuál |
| 401 | `API_KEY` distinta a la del `.env` |
| -1 / timeout | El ESP32 no llega a la laptop: revisen IP, misma red y firewall (Paso 9) |

Si un sensor falla, asígnenle `NAN`: ThingSpeak omite ese field y la API guarda `null`. **Nunca manden 0 como "sin dato"**.

## Paso 5 · Verificar que llegan los datos

- **ThingSpeak:** pestaña Private View del canal, deben aparecer puntos.
- **MariaDB:** http://localhost:8080/api/salud debe mostrar `lecturas` subiendo, o en Adminer abran la tabla `lecturas`.

## Paso 6 · Elegir de dónde lee la página

En la página → **Ajustes** → Fuente de datos → **Probar conexión** → **Guardar**.

| Fuente | Dónde funciona | Para qué |
|---|---|---|
| ThingSpeak | localhost y GitHub Pages | La versión pública |
| MariaDB | Solo http://localhost:8080 (Docker) | Ver la base propia, con lo directo y lo copiado por el puente |

Los Ajustes se guardan en cada navegador. Para que la versión publicada **ya arranque con su canal**, corran `bash scripts/configurar-pagina.sh` (toma el Channel ID y la Read Key del `.env`) o editen `docs/js/config.js`:

```js
fuente: "thingspeak",
thingspeak: { channelId: "SU_CHANNEL_ID", readApiKey: "SU_READ_KEY" },
```

⚠️ Nunca pongan la Write API Key ni la `ESP32_API_KEY` en `docs/`: todo lo que está ahí es público.

## Paso 7 · Probar el semáforo con muestras reales

| Muestra | Resultado esperado |
|---|---|
| Agua de la llave o purificada | 🟢 Verde |
| Agua con un poco de tierra | 🟡 Amarillo (turbidez alta) |
| Agua con bastante sal | 🟡 Amarillo (conductividad alta) |
| Agua con tierra y vinagre | 🟡 Amarillo (2 de 4 en rango: turbidez alta y pH ácido) |
| Agua con tierra, vinagre y mucha sal | 🔴 Rojo (1 de 4 en rango) |
| Agua caliente (más de 40 °C) | 🟡 Amarillo (temperatura alta) |
| Sonda de conductividad fuera del agua | 🟡 Amarillo (conductividad < 50) |
| Desconectar el ESP32 por 3 min | ⚪ Gris |

## Paso 8 · Publicar en GitHub Pages

En GitHub: **Settings → Pages → Build and deployment → Source: Deploy from a branch → Branch: `main` / carpeta `/docs` → Save**. En 1 o 2 minutos queda en **https://marcoflesh.github.io/IoT-interface-design-/**. Cada `git push` la vuelve a publicar.

La versión de GitHub Pages lee de **ThingSpeak**. MariaDB vive en la laptop, así que solo se ve desde localhost.

## Paso 9 · Consultas SQL útiles (Adminer → "Comando SQL")

```sql
-- Últimas 20 lecturas
SELECT * FROM lecturas ORDER BY id DESC LIMIT 20;

-- Promedios, mínimos y máximos por dispositivo y día (vista ya creada)
SELECT * FROM resumen_diario WHERE dispositivo = 'esp32-1';

-- ¿Quién está mandando datos y hace cuánto?
SELECT * FROM estado_dispositivos;

-- Lecturas fuera de rango del ESP32 real (mismos umbrales del semáforo)
SELECT fecha, ph, turbidez, conductividad, temperatura FROM lecturas
WHERE dispositivo = 'esp32-1'
  AND (ph NOT BETWEEN 6.5 AND 8.5 OR turbidez > 10 OR conductividad NOT BETWEEN 50 AND 1500
       OR temperatura NOT BETWEEN 10 AND 40);

-- Exportar a Excel: en Adminer, botón "Exportar" → formato CSV.
```

Las fechas se guardan en **UTC** (Querétaro = UTC−6). La página las convierte a hora local sola.

---

## Solución de problemas

| Síntoma | Causa probable | Qué hacer |
|---|---|---|
| `Falta DB_PASSWORD en .env` | No existe el `.env` | Paso 1 |
| `port is already allocated` | Otro programa usa 8080, 8081 o 3306 | Cambien el primer número del puerto en `docker-compose.yml` |
| `/api/salud` responde `ok:false` | La base todavía está arrancando | Esperen 20 s; `docker compose logs db` |
| ESP32: `API HTTP: -1` | No alcanza la laptop | Misma red WiFi, IP correcta, y en Windows permitan el puerto 8080 en el Firewall (Windows Defender → Reglas de entrada → Puerto TCP 8080). Las redes de la universidad a veces bloquean conexiones entre dispositivos: usen el hotspot de un celular. |
| ESP32: `API HTTP: 401` | Llaves distintas | `API_KEY` en `secretos.h` = `ESP32_API_KEY` en `.env`, luego `docker compose up -d api` |
| ESP32: `entry_id: 0` | ThingSpeak: envío antes de 15 s | `INTERVALO_ENVIO_MS = 20000` |
| La IP de la laptop cambió | DHCP del router | Actualicen `API_URL` o reserven la IP en el router |
| Cambié la contraseña de la base y ya no conecta | MariaDB solo lee el `.env` la primera vez | `docker compose down -v` (borra los datos) y `docker compose up -d` |
| "El canal es privado" | Falta Read API Key | Agréguenla o hagan público el canal |
