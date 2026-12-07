# Handoff · Web IoT · Monitoreo de calidad del agua (TC1004B)

**Fecha:** 2026-11-30 · **Último prompt:** ya están conectados el sensor de pH y el de turbidez: firmware y documentos completos

## Repositorio
- https://github.com/Marcoflesh/IoT-interface-design- · rama `main`.
- GitHub Pages **activo** desde `main` / raíz. Como la raíz mostraba el README, se agregó `index.html` (redirige a `docs/`) y `.nojekyll`. La app quedó en https://marcoflesh.github.io/IoT-interface-design-/docs/ (verificada) y la raíz redirige ahí.
- Opcional para URL sin `/docs/`: Settings → Pages → Branch `main`, carpeta `/docs`.

## Arquitectura actual
```
ESP32 real (esp32-1) ─┬─HTTPS─► ThingSpeak ─► página (GitHub Pages y localhost)
ESP32 virtual ────────┤
 (esp32-sim)          └─HTTP LAN─► nginx /api ─► API Node ─► MariaDB ─► página (localhost) · DBeaver · terminal
Laboratorio oculto (navegador) ─► fuente "simulador" de la página (y opcionalmente /api)
```

## Base de datos v2 (cómo quedó y por qué)
| Decisión | Motivo |
|---|---|
| Migraciones numeradas `api/migraciones/NNN_*.sql` + tabla `schema_migraciones` | Cambiar la base sin perder datos ni recrearla; cada cambio queda registrado |
| Fedora: migraciones las aplica root (`preparar-mariadb.sh`); la API solo SELECT, INSERT, UPDATE | Si se filtra la contraseña de la API no se pueden borrar datos ni tablas |
| Docker: la API aplica migraciones pendientes al arrancar | En Docker el usuario de la app es dueño de su base |
| Tabla `dispositivos` + FK desde `lecturas` | Separar ESP32 real (`esp32-1`) del simulado (`esp32-sim`); saber cuándo se conectó cada uno |
| Columnas `rssi`, `ph_v`, `turbidez_v`, `conductividad_v` | Depurar WiFi y calibraciones sin tocar el firmware |
| Tabla `calibraciones` | Historial de calibraciones por sensor |
| Vistas `resumen_diario` (por dispositivo) y `estado_dispositivos` | Reporte y "¿quién dejó de mandar datos?" |
| `respaldar.sh` con rotación de 14 | Respaldo antes de demos y de borrar datos |

## Acceso de administrador a MariaDB (error 1045)
- Causa: el root de MariaDB de Marco tiene contraseña (entra con `-p` y DBeaver); el script asumía `sudo mariadb` por socket y pedía la contraseña varias veces.
- `scripts/fedora/lib-mariadb.sh` (usado por `preparar-mariadb.sh` y `respaldar.sh`): usa `DB_ROOT_PASSWORD` del `.env`, si no `sudo mariadb`, si no la pide **una vez**; la pasa por `MYSQL_PWD` (no en la línea de comandos) y explica en español los errores 1045, 1698 y 2002.
- FEDORA.md: las tres contraseñas (Linux, root de MariaDB, usuario `agua`), `USE calidad_agua;` antes de `SHOW TABLES`, y recuperación de la contraseña de root (probada: no borra datos y deja root con socket + contraseña).
- Probado como usuario normal sin sudo con root solo por contraseña: contraseña mala → mensaje 1045 claro; correcta (escrita o en `.env`) → base creada; respaldo OK.

## Windows (WINDOWS.md)
- Decisión: en Windows MariaDB corre **dentro de Docker** (`docker-compose.yml`), porque Docker en Windows es Docker Desktop (VM/WSL2) y la variante Fedora depende de red host.
- `docker-compose.yml`: puertos configurables `DB_PUERTO_LOCAL` (3307 si ya hay MariaDB/MySQL en Windows) y `WEB_PUERTO` (si Hyper-V reserva el 8080). `.gitattributes` fija LF en sh/sql/conf/js/yml/md y CRLF en ps1.
- `scripts/windows/` (UTF-8 con BOM para Windows PowerShell 5.1): `lib.ps1` (lector de .env con reglas de Compose, `docker exec` a MariaDB por stdin), `probar-conexion.ps1`, `abrir-firewall.ps1` (red Privada + regla de entrada), `ver-mariadb.ps1 [-Seguir]`, `probar-thingspeak.ps1 [-Escribir]`, `configurar-pagina.ps1 [-Demo]`, `respaldar.ps1 [-Restaurar]` (volcado comprimido dentro del contenedor y `docker cp`, para no pasar por la redirección de PowerShell 5.1).
- Verificado: todo el SQL de los scripts contra MariaDB real con el usuario de la app; regex de `configurar-pagina`; `docker compose config` con puertos cambiados y perfiles. **No verificado:** ejecución de los .ps1 (no se pudo instalar PowerShell en el entorno) ni Docker Desktop en Windows.

## Ver datos desde la terminal
- `scripts/fedora/ver-mariadb.sh [--seguir]`: con el usuario de la app muestra `estado_dispositivos`, últimas 10 lecturas en hora de México (CONVERT_TZ a -06:00) con el color del semáforo calculado en SQL, y el resumen de la última hora por dispositivo y origen. Probado contra MariaDB real.

## ThingSpeak de cero (guía FEDORA.md 11.1 a 11.6)
- `.env.example` reordenado en 5 secciones, sin comentarios en línea; incluye `THINGSPEAK_WRITE_KEY` y `PUENTE_DISPOSITIVO`.
- `scripts/fedora/probar-thingspeak.sh [--escribir]`: valida Channel ID, escribe una lectura de prueba (Write Key), lee el canal, avisa si es privado sin Read Key y revisa el orden de los 4 campos.
- `scripts/configurar-pagina.sh [--demo]`: pone `fuente: "thingspeak"`, Channel ID y Read Key (si es privado) en `docs/js/config.js`; nunca la Write Key. Probado ida y vuelta (queda idéntico con `--demo`).
- Recomendación: dos canales (pruebas para el simulador con `PUENTE_DISPOSITIVO=esp32-sim-ts`, y real con `esp32-1-ts`) para no mezclar datos.
- No verificado aquí: llamadas reales a api.thingspeak.com (sin salida desde el entorno).

## Puente ThingSpeak → MariaDB
- Dos caminos: (A) el ESP32 manda a ThingSpeak y a la API; (B) el ESP32 solo manda a ThingSpeak y `api/src/puente-thingspeak.js` copia cada `PUENTE_INTERVALO` s (60) las lecturas nuevas a MariaDB. B evita depender de que el ESP32 vea la laptop (red del Tec).
- Migración 003: `lecturas.origen` ('api' | 'thingspeak'), `ts_canal`, `ts_entry_id` + índice único (sin duplicados). Fecha = `created_at` de ThingSpeak (UTC). Dispositivo por defecto `esp32-1-ts`.
- Primera vez o hueco: pide hasta 8000 entradas; luego solo las últimas 100. Valida rangos físicos con `validar.js`. Funciona con el usuario de permisos mínimos.
- Perfil `thingspeak` en los dos compose; variables `THINGSPEAK_CHANNEL_ID`, `THINGSPEAK_READ_KEY`, `PUENTE_DISPOSITIVO`, `PUENTE_INTERVALO`.
- Verificado: 13/13 pruebas de API (historial 150 con una inválida, sin duplicados, 3 nuevas sin pedir historial, recuperación de 300 tras hueco, hora original, usuario mínimo) y corrida real del servicio con `preparar-mariadb.sh` (aplicó 003) contra un ThingSpeak falso: 40 copiadas. No probado contra ThingSpeak real (el entorno no tiene salida a api.thingspeak.com).
- Orden para Marco: `git pull` → `preparar-mariadb.sh` (003 como root) → `up -d --build` → `--profile thingspeak up -d`.

## Diagnóstico de localhost:8080
- `scripts/fedora/diagnosticar.sh` (solo lee): Docker instalado/servicio/grupo, Podman o Docker Desktop (con red host no llega al Fedora), estado y logs de `calidad-agua-web` y `calidad-agua-api`, quién escucha en 8080, código HTTP de la página (403 → SELinux), `/api/salud` y SELinux. Probado en escenario sano y con fallas simuladas.
- `lib-mariadb.sh`: sin terminal ya no se queda esperando la contraseña; explica el error y sale.
- Salida de Marco: `web` corriendo pero nada escucha en 8080; la API repite `ER_GET_CONNECTION_TIMEOUT` hacia 127.0.0.1:3306; SELinux Enforcing. Hipótesis principal: Docker rootless (o Desktop/Podman), donde la red host queda dentro de RootlessKit. Se descartó recomendar un booleano de SELinux (RHEL 8 quitó `container_can_connect_any`).
- `diagnosticar.sh` ahora detecta rootless y contexto, red de cada contenedor (compose equivocado), si MariaDB escucha en 3306 y prueba TCP desde dentro de la API (OK / ECONNREFUSED / EACCES / ETIMEDOUT) con el arreglo de cada caso.
- Resultado de Marco (21 nov 21:34): **Docker Desktop**. MariaDB escucha en 0.0.0.0:3306 y [::]:3306; desde el contenedor 127.0.0.1:3306 da ECONNREFUSED (la VM de Desktop); nginx arranca pero no en el 8080 de Fedora.
- Arreglo indicado: instalar Docker Engine junto a Desktop, `docker context use default`, levantar de nuevo con el compose de Fedora. FEDORA.md y el mensaje del diagnóstico ya traen los pasos en orden.

## Contraseña de `agua` (DBeaver 1045)
- Causa: `leer_env` tomaba el comentario al final de la línea (`DB_PASSWORD=clave   # nota`) como parte del valor; el ejemplo de FEDORA.md tenía uno. El usuario `agua` quedaba con otra contraseña.
- Arreglo: `leer_env` (bash) y el lector del simulador (Node) siguen las reglas de Docker Compose (comillas, comentario con espacio antes de `#`); verificado contra `docker compose config` con 7 formatos. `preparar-mariadb.sh` ahora también comprueba el acceso como DBeaver (`-h localhost`). Ejemplo de la guía sin comentarios en línea.
- Remedio para Marco: `git pull` + volver a correr `preparar-mariadb.sh` (corrige la contraseña con `ALTER USER`).

## ESP32 virtual
- `docs/js/esp32-virtual.js`: modelo físico compartido. Curvas PH-4502C (Nernst, ganancia x3), SEN0189 (polinomio DFRobot), Gravity TDS (cúbica DFRobot, saturación 2.3 V), DS18B20; divisores de PCB supuestos; ADC del ESP32 a 11 dB con ruido, no linealidad y 12 bits; sobremuestreo; mediana de 5 en turbidez; compensación por temperatura; calibraciones; fallas.
- `simulador/simular-esp32.js`: proceso que manda a la API real (y a ThingSpeak si hay `THINGSPEAK_WRITE_KEY`), con comandos en vivo. Perfil `simulador` en los dos compose.
- Laboratorio oculto en la página: Konami (↑↑↓↓←→←→BA), 5 toques en la gota o `#laboratorio`. Vaso SVG, cadena de la señal, fallas, calibración, monitor serie, x1/x10/x60, envío real a `/api/lecturas`, y "usar en toda la página" con aviso visible de **Simulación**.

## Hallazgos de la simulación (llevar a la presentación)
- **Turbidez:** cerca de agua limpia el SEN0189 cambia ~0.3 mV por NTU; un error de 0.4 % del ADC equivale a ~80 NTU. Sin calibrar con agua purificada no distingue agua turbia. Con calibración el ruido queda en ±1 NTU y puede haber un falso amarillo cerca de 4 NTU.
- **Conductividad baja:** el ADC del ESP32 casi no lee debajo de 150 mV, así que el agua muy pura se subestima.
- **Conductividad alta:** el módulo TDS se satura en 2.3 V (≈ 2240 µS/cm).

## Banco de preguntas para el encargado del ESP32
Doc compartible: https://claude.ai/artifact/CAQy86zZnp1ce2QgCnBRjt (hardware, conversión, calibración, firmware, errores, montaje y qué entregar). Las preguntas ★ bloquean la conexión real.

## Llaves y secretos
| Llave | Dónde va | Quién la crea |
|---|---|---|
| ThingSpeak Channel ID + Read API Key | `docs/js/config.js` (público) o Ajustes | Equipo, al crear el canal |
| ThingSpeak Write API Key | `esp32/secretos.h` y, opcional, `.env` (`THINGSPEAK_WRITE_KEY`) | Equipo |
| `ESP32_API_KEY` | `.env` y `secretos.h` | `python3 -c "import secrets; print(secrets.token_hex(16))"` |
| `DB_PASSWORD` (y `DB_ROOT_PASSWORD` solo en la variante Docker) | `.env` | Equipo |
| Token de Ubidots | Se retira | - |

Ninguna se manda por chat ni se sube a GitHub (`.env` y `secretos.h` están en `.gitignore`).

## Verificado
- Semáforo + ESP32 virtual: 17/17 pruebas (colores por muestra, error antes/después de calibrar, ruido en agua limpia, fallas, precarga, semilla, compatibilidad con la API).
- API: 9/9 contra MariaDB real, incluido un usuario con solo SELECT/INSERT/UPDATE (no puede crear ni borrar; error claro si falta una migración).
- Migraciones aplicadas dos veces sin error y sobre una base vieja. `preparar-mariadb.sh` y `respaldar.sh` (incluida la restauración) contra MariaDB real; `shellcheck` sin advertencias.
- Simulador de terminal → nginx (`nginx.fedora.conf`) → API → MariaDB: 201 y `estado_dispositivos` correcto.
- Navegador: Konami y 5 toques desbloquean; fallas → `null`; fuente simulador → semáforo "No apta" con aviso; envío desde el laboratorio → 201 en MariaDB; sin errores de consola.
- Los tres `docker compose config` válidos.

## No verificado (limitación del entorno)
- `docker compose up` real (sin acceso a Docker Hub), SELinux, firewalld y `sudo mariadb` en Fedora real.
- ThingSpeak real y el ESP32 físico.

## Sensores reales y conexión del ESP32 (2026-11-23)
- Sensores confirmados: ESP32-WROOM-32 DevKit 38 pines, PH-4502C (pH), Keyestudio TDS V1 (conductividad), DS18B20 (temperatura), HC-SR04T (nivel), TSW-10 (turbidez, **falta comprarlo**).
- Nuevo `esp32/README.md`: tabla de hardware, avisos de PCB (ADC1 con WiFi, echo de 5 V), paso a paso ESP32 → laptop, red del Tec y tabla de fallas.
- Nuevo `esp32/prueba_red/prueba_red.ino`: prueba WiFi, internet, `/api/salud` y un POST (`esp32-prueba-red`), cada 30 s.
- `envio_datos.ino` (reemplazado después por `calidad_agua/calidad_agua.ino`): `conectarWiFi()` con red normal o WPA2-Enterprise (PEAP, `WIFI_EMPRESARIAL` + `WIFI_USUARIO` en `secretos.h`).
- `.gitignore` cubre `esp32/**/secretos.h`.
- Red elegida para laptop y ESP32: **Tec-IoT** (2026-11-24). Verificar enlace con `probar-conexion.sh` (IP + API_URL) y `prueba_red.ino` ([3] OK y [4] 201). Si [2] OK pero [3] falla con firewall abierto, la red aísla clientes → ThingSpeak + puente.
- Documento de contexto (Claude Doc): https://claude.ai/artifact/PWt5AtjHv4iLadoLSZRJDB
- **No compilado**: los sketches no se pudieron compilar en el entorno (instalar arduino-cli fue denegado). La firma `WiFi.begin(ssid, WPA2_AUTH_PEAP, identidad, usuario, clave)` es la del core 2.0.3+; confirmar al compilar.
- Abierto: sin TSW-10 el semáforo queda gris (falta una variable); el nivel no está en página, API ni base; el laboratorio sigue modelando SEN0189 y Gravity TDS, no TSW-10 ni Keyestudio.

## ESP32 virtual retirado (2026-11-24)
- Pedido de Marco: eliminar el simulador y usar solo el ESP32 real.
- Borrados: `docs/js/esp32-virtual.js`, `docs/js/laboratorio.js`, `simulador/`, `tests/esp32-virtual.test.js`, la pantalla Laboratorio, el aviso de simulación, el toast, sus estilos, el servicio `simulador` de los dos compose y `SIM_*` del `.env.example`. Las secciones "ESP32 virtual" y "Hallazgos de la simulación" de este handoff quedan como historia.
- Página: la fuente "simulador" ya no existe; un navegador que la tenía guardada vuelve a la fuente por defecto (ThingSpeak) y limpia el filtro `esp32-sim`. Verificado en Chrome headless.
- Migración `004_retirar_simulador.sql`: borra lecturas, calibraciones y dispositivos `esp32-sim*` o `simulado = 1`. En Fedora la aplica `preparar-mariadb.sh` (como root); en Docker la API al arrancar. Probada con el migrador (Node) y con el cliente `mariadb`.
- API: `validar.js` rechaza `simulado: true` y dispositivos `esp32-sim*` (400). El puente no arranca con `PUENTE_DISPOSITIVO=esp32-sim*`.
- FEDORA.md Paso 10 y WINDOWS.md Paso 9 ahora son "Quitar el ESP32 virtual": respaldo, `docker rm -f calidad-agua-simulador`, migración, Clear Channel en ThingSpeak si el simulador publicó ahí.
- Pruebas: API 15/15 con MariaDB real (incluida la nueva de la 004), semáforo 8/8, compose válidos.
- **Abierto:** el ESP32 real no aparece en la terminal de Marco. No se sabe qué firmware tiene; falta su salida del monitor serie (no llegó adjunta).

## Firmware real del equipo (2026-11-24)
- Marco pasó el programa que tiene el ESP32: TDS en GPIO36, DS18B20 en GPIO4, HC-SR04T en 16/17, red Tec-IoT, POST cada 10 s a `http://10.25.14.131:8080/api/lecturas`.
- **Por qué no aparecía:** no mandaba `X-API-Key` (la API responde 401 antes de leer el cuerpo) y usaba campos que la API no conoce (`tds`, `distancia`). Tampoco mandaba a ThingSpeak.
- Nuevo `esp32/calidad_agua/calidad_agua.ino` (su mismo programa): `secretos.h` (sin la contraseña de Tec-IoT en el repo), `X-API-Key`, `dispositivo`/`firmware`/`rssi`, `conductividad` en µS/cm (su fórmula sin el x0.5; TDS = mitad), `null` si un sensor falla (antes repetía el último valor o mandaba -1), `analogReadMilliVolts`, DS18B20 sin bloquear, envío cada 20 s, imprime la respuesta de la API, ThingSpeak field3/4/5 si hay Write Key. Se borró `envio_datos.ino`.
- Migración 005: `lecturas.distancia` DECIMAL(6,1) cm. API valida 0 a 600 (cuenta como lectura), GET la devuelve, puente lee field5, `ver-mariadb` la muestra.
- Pruebas: API 16/16 con MariaDB real. Firmware sin compilar (sin arduino-cli en el entorno).
- El ESP32 está conectado por USB a la laptop de otro compañero (solo para subir código y ver el monitor serie). `API_URL` debe llevar la IP de la laptop que corre Docker (la de Marco), no la de la laptop del USB; la `ESP32_API_KEY` se le pasa al compañero en privado.
- Marco tenía un `secretos.h` suelto en la raíz del repo, fuera de `.gitignore` → ahora se ignora `secretos.h` en cualquier carpeta. Su clon está en `~/IoT-interface-design-/IoT-interface-design-` (carpeta anidada).
- Consecuencia: sin pH ni turbidez el semáforo queda gris. Pendiente decidir si evalúa solo lo disponible.

## Un solo dispositivo: esp32-1 (2026-11-24)
- Pedido de Marco: borrar `esp32-sim`, `prueba-terminal`, `esp-32-sim`; dejar solo `esp32-1`; que lo de ThingSpeak llegue al mismo `esp32-1`; quitar `distancia` y tener `temperatura`.
- Migración `006_solo_esp32_1.sql`: `esp32-1-ts` → `esp32-1`, borra todo lo demás (lecturas, calibraciones, dispositivos) y `DROP COLUMN IF EXISTS distancia`. La 005 (distancia) se borró del repo; si alguien ya la aplicó, la 006 quita la columna. Se usó 006 y no 005 para no chocar con quien ya tenía registrada la 005.
- `temperatura` ya existía desde la 001 (`DECIMAL(5,2)`); se dejó, y la prueba de la 006 verifica que siga.
- API: `validar.js` solo acepta `dispositivo` ausente o `esp32-1`; acepta `ts_entry_id`. `app.js` recibe el Channel ID (`THINGSPEAK_CHANNEL_ID`, ahora también en el servicio `api` de los dos compose) y guarda `(ts_canal, ts_entry_id)`; si el puente ya copió esa entrada, `ON DUPLICATE KEY UPDATE` completa la misma fila.
- Puente: siempre `esp32-1` (se quitó `PUENTE_DISPOSITIVO`); `ultimo` cuenta solo filas con origen `thingspeak` y salta las que ya existen por entry_id → si una lectura no llegó a la API, el puente la copia; si sí llegó, no la duplica.
- Firmware `calidad_agua.ino` v1.2.0: ThingSpeak primero, luego API con `ts_entry_id`; sin distancia (el HC-SR04T solo se imprime). `prueba_red.ino` ya no guarda lecturas: POST `{}` → 400 = llave OK.
- `probar-conexion.sh`/`.ps1` eran los que creaban `prueba-terminal`: ahora prueban la llave con POST `{}` y no guardan nada.
- Página: sin campo "Dispositivo en MariaDB"; ignora filtros guardados (`esp32-1-ts`); la fuente dice "MariaDB (API local) · esp32-1". El laboratorio ya no existía desde el commit anterior.
- Verificado: API 19/19 con MariaDB real (incluye API + puente sin duplicados en ambos órdenes y migración 006 dos veces), migraciones 003→004→006 con el cliente `mariadb` sobre una base con `prueba-terminal`, `probar-conexion.sh` contra la API real (no escribe), página en Chrome headless, compose válidos.

## Semáforo de 4 parámetros, sin demo, canal nuevo y base limpia (2026-11-24)
- Regla nueva (Marco): verde 4/4 en rango, amarillo 3 o 2/4, rojo 1 o 0/4, gris si falta alguna. `semaforo.js` cuenta `enRango`; `criticoRojo` sigue opcional.
- Temperatura entra al semáforo, tarjetas, Historial (botón y columna) y Ajustes. Rango por defecto **10 a 30 °C** (crítico < 5 o > 35): propuesta del equipo, la NOM-127 no fija temperatura; se cambia en Ajustes.
- Se quitó el **modo demo** ("Modo demo · simular muestra", fuente demo, `crearDemo`, `--demo`/`-Demo` de configurar-pagina): era la "simulación" que Marco seguía viendo. Un navegador con `fuente: demo` guardada vuelve a ThingSpeak. El laboratorio ya no existía.
- Tarjetas: 4 por fila (2 por debajo de 1180 px), insignia bajo el nombre y el rango en su propia línea (se encimaban). Revisado con capturas.
- Canal nuevo **privado**: `configurar-pagina.sh/.ps1` exigen `THINGSPEAK_READ_KEY`; guías y `.env.example` dicen que es obligatoria; `probar-thingspeak` sin `--escribir` para no ensuciar el canal. La Read Key queda pública en `docs/js/config.js` (solo lectura; no hay otra forma en una página estática).
- `scripts/fedora/base-nueva.sh`: muestra lo que hay, pide escribir el nombre de la base, detiene api y puente, respalda, `DROP DATABASE` y llama a `preparar-mariadb.sh`. `lib-mariadb.sh` comparte la contraseña de root con los scripts hijos (`MARIADB_ROOT_CLAVE`) para no pedirla tres veces. Probado con MariaDB real: crear, cancelar (no borra), confirmar (respaldo + base vacía con esp32-1).
- `ver-mariadb.sh/.ps1`: semáforo de 4 parámetros en SQL con columna `en_rango`, `ts_entrada`, temperatura promedio y sección "¿Alguna lectura repetida?". Antes fallaba porque pedía `distancia`.
- "Sin interpolar": cada lectura queda una vez (índice único canal + entry_id), `origen` dice si llegó directo o por el puente y nada rellena huecos. Prueba completa sobre la base nueva: 5 entradas → 5 filas (3 api, 2 thingspeak), 0 repetidas, colores correctos.
- Nuevo `PUESTA_EN_MARCHA.md` (qué va en `.env`, `secretos.h`, `config.js`; pasos 0 a 9; DBeaver; checklist; problemas) y FEDORA.md Paso 12 con los mismos comandos.

## probar-thingspeak.sh con diagnóstico (2026-11-24)
- Marco: el script decía que faltaba la Read Key aunque estaba puesta. El mensaje viejo no distinguía "vacía" de "rechazada" ni decía qué leyó.
- Ahora dice qué `.env` lee (ruta completa: su repo está en una carpeta anidada), avisa si `THINGSPEAK_READ_KEY` o el Channel ID aparecen más de una vez (gana la última línea, típico con la línea vacía de la plantilla), si no existe la variable, si la llave no tiene 16 letras/números (y qué carácter sobra, p. ej. espacio no separable al copiar), si es igual a la Write Key, y si ThingSpeak la rechaza: canal viejo, Write/User API Key o llave regenerada. También avisa si el canal resulta público.
- Probado con un ThingSpeak falso en 6 casos. No probado contra ThingSpeak real (sin salida desde el entorno). La versión .ps1 sigue con el mensaje viejo.

## Canal nuevo publicado (2026-11-24)
- Canal privado nuevo **3596028** en `docs/js/config.js` (commit de Marco `2ab4796`), ya servido por GitHub Pages. En su `.env` la variable estaba como `THINGSPEAK_READ_ID` (ya corregida a `THINGSPEAK_READ_KEY`).
- DBeaver: `Access denied` era la contraseña vieja guardada; `agua` usa la de `DB_PASSWORD`. Marco configuró autenticación con GitHub (antes fallaba con contraseña) y su repo de trabajo es `~/IoT-interface-design-`.
- Falta: subir el firmware con la Write Key del canal nuevo y ver `API -> 201` y `ThingSpeak -> entrada N`.

## Front end nuevo de un colaborador (2026-11-25)
- Llegó por zip (el colaborador no podía hacer push). Solo 5 archivos de `docs/`: `index.html`, `css/styles.css`, `assets/favicon.svg`, `js/app.js`, `js/datos.js`. No toca `config.js` (sigue el canal 3596028), `semaforo.js`, la API, el puente, scripts ni Docker.
- Diseño: barra superior en lugar de lateral (barra inferior en móvil), íconos por parámetro, indicador "Conectado / Sin conexión", tarjeta del semáforo oscura con barra de 4 tramos, Read Key oculta con botón Mostrar, campos de ThingSpeak ocultos si la fuente es MariaDB, prueba de conexión junto a la fuente, mensaje de gráfica vacía, aviso de lectura vencida en cada tarjeta.
- `datos.js`: mismas URLs; solo agrega límite de 12 s por consulta (`AbortController`). `app.js`: misma lógica de semáforo y fuentes; `actualizar()` ignora respuestas de una fuente vieja; texto de Alertas corregido ("Los 4 parámetros…").
- **Paleta:** pasó de azul a verde azulado (teal #0B6666, oscuro #123E46). La instrucción del proyecto pedía azul de neutro a oscuro: pendiente que el equipo decida si se queda o se regresa a azul.
- Revisado: sin recursos externos nuevos (Google Fonts ya estaba), sin `eval`, sin llamadas nuevas; Chrome escritorio y móvil sin errores de JS; semáforo 11/11.

## Ajustes del front end: "Water Boys" (2026-11-25)
- Segundo zip del colaborador. Cambia `docs/index.html`, `css/styles.css`, `assets/favicon.svg`, `js/app.js` y el título de `index.html` (raíz). La redirección a `docs/` sigue igual; `datos.js` sin cambios.
- Marca: "Water Boys" (título, barra y pestaña) con el favicon como logo (gota azul sobre fondo azul marino). Semáforo con 3 luces grandes; título y conteo más chicos. Textos: "sensores"/"dispositivo" en lugar de "ESP32".
- Se quitó de la barra el texto de la fuente ("Fuente: ThingSpeak · canal …"); solo queda "Conectado/Sin conexión". El pie ya no menciona la NOM-127 ni que el rango de temperatura es propuesta del equipo (sigue en README y PUESTA_EN_MARCHA.md).
- Sin cambios en lógica, fuentes, API ni Docker. Chrome escritorio y móvil sin errores de JS. Paleta: sigue teal en la página (el favicon es azul).

## Turbidez en % y temperatura hasta 40 °C (2026-11-27)
- Turbidez: unidad **%** (0 % = agua limpia). En rango 0 a 10 %, sin crítico mínimo, crítico arriba de 15 %. Escala de la tarjeta 0 a 30 %.
- Temperatura: en rango 10 a 40 °C, crítico arriba de 45 °C (mínimo y crítico mínimo sin cambio: 10 y 5). Escala 0 a 50 °C.
- Base: migración `007_turbidez_porcentaje.sql` → `turbidez DECIMAL(5,2)` con comentario en %; pone NULL a valores viejos > 100 (NTU, no convertibles). Temperatura no necesitó cambio (`DECIMAL(5,2)`).
- API: `validar.js` acepta turbidez 0 a 100. Puente sin cambios (usa la misma validación).
- Página: `semaforo.js` (umbrales y unidades), encabezado "Turbidez (%)". `app.js`: `VERSION_UMBRALES = 2`; navegadores con Ajustes guardados antes toman los nuevos límites de turbidez y temperatura y conservan los demás.
- `ver-mariadb.sh/.ps1` (semáforo en SQL: turbidez ≤ 10, temperatura 10 a 40), `probar-thingspeak` en %, firmware (comentarios), esp32/README, README, PUESTA_EN_MARCHA y documento de contexto.
- Verificado: semáforo 12/12, API 21/21 con MariaDB real (incluye migración 007 dos veces), migración con el cliente `mariadb`, `ver-mariadb.sh`, Chrome con Ajustes viejos.
- En ThingSpeak conviene renombrar Field 2 a "Turbidez (%)" (solo es la etiqueta).

## Booklet y repo organizado (2026-11-30)
- **Booklet:** `booklet/Booklet_Water_Boys.pdf` (23 hojas de 436.5 × 612 pt, mismo formato que el *NodeMCU Project Booklet*: portada oscura, descargas con QR, separadores de color con números de pixel, barra negra por sección, materiales, conexiones, código y resultado). Secciones: Descargas · 01 Kit · 02 Conexiones (tabla y diagrama propio) · 03 Programa del ESP32 · 04 Nube y base de datos · 05 Página web · Referencias · contraportada con QR al repo.
- Fuentes en `booklet/fuente/`: `booklet.html`, `capturas.py` (capturas de la página con una API falsa y datos de ejemplo), `construir.py` (QR con segno + PDF con Chrome). Ilustraciones y diagramas hechos a mano en SVG (sin fotos de internet).
- Equipo en el booklet: solo Marco; faltan los nombres del resto (editar `booklet.html` y correr `construir.py`).
- Pines de pH (GPIO 34) y TSW-10 (GPIO 39), ambos con divisor, quedaron como **propuesta** hasta tener la PCB.
- **Repo:** guías a `guias/` (FEDORA, WINDOWS, PUESTA_EN_MARCHA y la nueva GENERAL con los pasos que antes estaban en el README); `Dockerfile`, `nginx.conf` y `nginx.fedora.conf` a `docker/` (compose usa `context: .` + `dockerfile: docker/Dockerfile`; volúmenes a `./docker/...`); nuevas `hardware/` (materiales y pines), `hardware/manuales/` (ligas oficiales), `hardware/pcb/` y `presentacion/` (pendientes); README nuevo con badges, diagrama mermaid, estructura y tabla de programas.
- **GitHub Pages intacto:** `index.html`, `.nojekyll` y `docs/` sin cambios.
- Los manuales no se pudieron descargar desde el entorno (proxy 403): quedan como ligas. Los libros de la clase no se suben (derechos de autor); se citan.
- Tras el `git pull`, el contenedor web debe recrearse porque cambió la ruta de la configuración de nginx: `docker compose -f docker-compose.fedora.yml --profile thingspeak up -d`.
- Verificado: `docker compose config` de los dos compose, semáforo 12/12, `bash -n` de los scripts, 0 ligas rotas en los .md.

## pH y turbidez conectados · firmware v1.3.0 (2026-11-30)
- Marco: el PH-4502C y el TSW-10 ya están. No dijo los pines: se usaron los propuestos, **pH en GPIO 34** y **TSW-10 en GPIO 39**, ambos con divisor 1 kΩ / 2 kΩ (`DIVISOR_PH`/`DIVISOR_TURB` = 1.5). Falta que confirme pines y divisor.
- `calidad_agua.ino` v1.3.0: muestrea los tres analógicos cada 40 ms (mediana de 30), `leerPH()` = 7 + (PH_V7 − V)/PH_PENDIENTE (NAN si V < 0.05 o fuera de 0–14), `leerTurbidez()` = (V_LIMPIA − V)/(V_LIMPIA − V_OPACA) × 100 limitada a 0–100 (NAN si V < 0.02). Constantes de calibración al inicio (2.50 V, 0.18 V/pH, 4.10 V, 0.20 V: valores típicos, hay que medirlos). Manda field1 y field2 a ThingSpeak y `ph`/`turbidez` a la API. El monitor serie imprime el voltaje de cada sensor para calibrar.
- Revisado con g++ y encabezados de Arduino simulados (sintaxis); no compilado con el core real del ESP32.
- Docs: `esp32/README.md` (pines, JSON, sección "Calibrar pH y turbidez"), `hardware/README.md` (todo en uso), README, booklet (tarjetas "En uso", tabla de pines y diagrama sin "propuesta", código y monitor serie nuevos, página nueva de calibración; 24 hojas).
- Sin cambios en API, base, puente ni página: ya aceptaban pH y turbidez en %.

## Ajustes del booklet (2026-11-30)
- Portada: título solo "Monitoreo de calidad del agua con ESP32" (sin "Proyecto IoT" ni subtítulo), centrado en su recuadro; se quitó el texto del curso abajo a la izquierda.
- Página 4 (Descargas): se quitó la nota de librerías OneWire y DallasTemperature (siguen en la sección 03).

## Equipo (2026-11-30)
- Daniel Cortizo Merelles (A01715091), Isauro Alejandro Garza Elizondo (A01715088), Marco Antonio Hernández Roque (A01709802), Gerardo Silva Esqueda (A01714794). En el README (sección Equipo) y en la página 2 del booklet.

## README sin emojis (2026-11-30)
- Se quitaron todos los emojis del README; el árbol de carpetas se realineó y la tabla del semáforo quedó con los nombres de color en texto.

## Firmware del equipo v1.7.x (2026-12-01)
- Marco mandó `Calidad_Agua.ino` v1.7.0 del equipo. Cambios respecto a v1.3.0: **turbidez en GPIO 34** con el TSW-10 a 3.3 V (sin divisor) y fórmula `100 − mV / TURB_CLARA_MV × 100` (referencia 3000 mV, garrafón); **DS18B20 en GPIO 21**; **LCD 16x2** en modo 4 bits (RS 32, E 33, D4 26, D5 27, D6 14, D7 13; librería LiquidCrystal; 3 pantallas cada 3 s); **detección de agua** con el HC-SR04T (≤ 30 cm; sin agua no envía); **pH ya no se lee** (`"ph": null`); ThingSpeak por campos configurables (2, 3, 4).
- Se subió tal cual como `esp32/calidad_agua/calidad_agua.ino` con un solo cambio de lógica (v1.7.1): ThingSpeak primero y su número de entrada como `ts_entry_id` en la API. En v1.7.0 la API iba primero y sin `ts_entry_id`, así que el puente habría copiado cada lectura otra vez (filas duplicadas en MariaDB). Se agregó un encabezado de comentario. Sintaxis revisada con g++ y encabezados simulados.
- Docs: `esp32/README.md` (pines, qué hace, JSON, librerías, calibración de turbidez), `hardware/README.md` (LCD, pines, pH sin leer), guías (librería LiquidCrystal), README (árbol), booklet (tarjetas con LCD y pH "Sin leer aún", tabla de pines, diagrama nuevo con LCD y sin pH, código, monitor serie, página de calibración de turbidez + detección de agua + LCD).
- **Problema abierto:** con pH en `null` el semáforo de la página queda siempre gris ("falta alguna variable"). Opciones: leer el pH en el firmware o cambiar la regla para evaluar solo los parámetros disponibles. Decisión del equipo.

## PCB y presentación final (2026-12-01)
- PCB de KiCad 10 (de Isauro) en `hardware/pcb/`: `.kicad_pro`, `.kicad_sch`, `.kicad_pcb`. No se suben `.kicad_prl` ni `.lck` (agregados a `.gitignore`). `dibujar_pcb.py` genera `pcb_vista.svg` sin KiCad (contorno, pistas B.Cu, pads, referencias).
- Mapa sacado del archivo: J1/J2 tiras del ESP32; TDS GPIO 36 (J4), TSW-10 GPIO 34 (J7, 5 V, divisor R6/R7 sin valor), pH GPIO 35 (J6, divisor R4 10 k / R5 15 k → ×0.6), DS18B20 GPIO 21 (J3, R1 4.7 k), HC-SR04T **Trig GPIO 4 / Echo GPIO 16** (J5, divisor R2 1 k / R3 2 k; GPIO 17 etiquetado "nada"), LCD J8 (RS 32, E 33, D4 26, D5 27, D6 14, D7 13, V0 a GND, luz con R8 sin valor). Placa 76 × 81 mm, plano de GND abajo.
- **Diferencias con el firmware v1.7.1:** Trig/Echo (PCB 4/16 vs firmware 16/17), TSW-10 a 5 V con divisor (firmware dice 3.3 V sin divisor), pH en GPIO 35 (firmware no lo lee). Documentado en `hardware/pcb/README.md`, `hardware/README.md` y una página nueva del booklet (sección 02, 25 hojas). **Respuesta de Marco (2026-12-01): el prototipo está en protoboard** → firmware y booklet siguen los pines de la protoboard; la PCB queda como diseño de la siguiente versión. Valores de R6, R7, R8: el equipo no los sabe ("por definir"). El pH ya está calibrado; Marco mandará el firmware con pH.
- Presentación final (12 diapositivas, teal) en `presentacion/` como .pptx y .pdf (convertido con LibreOffice).
- README: ligas a PCB y presentación.

## Firmware con pH · v1.8.1 (2026-12-02)
- Marco mandó `Calidad_Agua.ino` v1.8.0 con el pH: PH-4502C en **GPIO 35**, divisor **10 k / 20 k** (`PH_FACTOR_DIVISOR 1.5`), calibración de dos puntos (buffers 6.86 → 2.52 V y 4.01 → 3.00 V), NAN si V < 0.3, limitado 0–14; `TURB_CLARA_MV 1770`; LCD con 4 pantallas (la 4ª pH y voltaje); ThingSpeak field1 pH.
- Se subió tal cual con el mismo único cambio que en v1.7.1 (v1.8.1): ThingSpeak primero y `ts_entry_id` a la API (v1.8.0 volvía a mandar a la API primero sin entrada → duplicados con el puente). Sintaxis revisada con g++ y encabezados simulados.
- Con pH ya hay 4 parámetros: el semáforo deja de estar en gris.
- Docs: `esp32/README.md` (pines, JSON, calibración de turbidez y pH), `hardware/README.md`, `hardware/pcb/README.md` (pH: PCB 10 k/15 k vs protoboard 10 k/20 k), README, booklet (tarjeta pH "En uso", tabla, diagrama con pH, código, monitor serie, página nueva "Calibrar el pH" + detección de agua + LCD; 26 hojas).

## Código sin comentarios (2026-12-07)
- Pedido de Marco: quitar los comentarios de todos los archivos de código excepto `.env.example` y `esp32/secretos.example.h`.
- 48 archivos: firmware (.ino), API y pruebas (.js), página (.js, .css, .html), migraciones (.sql), scripts (.sh, .ps1), Docker (Dockerfile, nginx .conf, compose .yml), Python (comentarios y docstrings) e `index.html`/`booklet.html`. Se hizo con analizadores por lenguaje (acorn para JS; léxicos propios con comillas, heredocs y here-strings para C, SQL, bash y PowerShell) para no tocar `#` ni `//` dentro de cadenas o URLs.
- Sin tocar: `docs/js/vendor/chart.umd.min.js` (librería de terceros con su licencia), `.gitignore`, `.dockerignore`, `.gitattributes`, Markdown y KiCad. Los extractos de código dentro del booklet siguen con sus comentarios explicativos (son texto del documento).
- Verificado: `node --check` de todos los .js, semáforo 12/12, API 21/21 con MariaDB real, migraciones 001–007 con el cliente `mariadb`, `bash -n` de los .sh, `py_compile`, `docker compose config` de los dos compose, firmware con g++ y encabezados simulados (mismos resultados que antes), página en Chrome sin errores de JS, regex de `configurar-pagina` sobre `config.js` (1, 1, 1), booklet se sigue generando. Los .ps1 se revisaron a mano (sin PowerShell en el entorno).

## Pendiente del equipo
- Responder el banco de preguntas (divisores, fórmulas, pines) para el firmware real.
- FEDORA.md Paso 10 (quitar el simulador) y luego conectar el ESP32 real con `esp32/README.md`.
- Activar GitHub Pages.
- Wireframes y presentación (entregable de la actividad): la presentación va en `presentacion/`.
- Subir al ESP32 el `calidad_agua.ino` v1.8.1 del repo (no el v1.8.0) para que MariaDB no duplique lecturas.
- Video del proyecto (y su liga en el README).
- Valores de R6, R7 y R8 de la PCB (por definir).
- (Opcional) Exportar desde KiCad el esquemático en PDF y los Gerbers a `hardware/pcb/`.
- Ajustar `DISTANCIA_MAX_AGUA_CM` al recipiente si hace falta.
