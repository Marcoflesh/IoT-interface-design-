# ESP32 · sensores y conexión a la red

## Pines del firmware actual (v1.8.1)

| Pieza | Pin |
| --- | --- |
| TDS (Keyestudio TDS V1) | GPIO36 (VP, ADC1) |
| PH-4502C (Po) | GPIO35 (ADC1), módulo a 5 V con divisor 10 kΩ / 20 kΩ |
| TSW-10 (turbidez) | GPIO34 (ADC1), sensor alimentado a 3.3 V, sin divisor |
| DS18B20 | GPIO21 (pull-up de 4.7 kΩ a 3.3 V) |
| HC-SR04T trigger | GPIO16 |
| HC-SR04T echo | GPIO17 (bajarlo a 3.3 V) |
| LCD 16x2 (modo 4 bits) | RS 32 · E 33 · D4 26 · D5 27 · D6 14 · D7 13 |

## Qué hace

- Cada 40 ms toma una muestra del TDS, la turbidez y el pH; cada segundo lee todo (mediana de 30 muestras) y actualiza el LCD.
- **Detección de agua:** si el HC-SR04T mide 30 cm o menos (`DISTANCIA_MAX_AGUA_CM`) hay agua. Sin agua (o sin eco) **no envía nada**; la página pasa a gris después de 3 minutos sin lecturas.
- Cada 20 s publica en ThingSpeak (field1 pH, field2 turbidez, field3 conductividad, field4 temperatura) y luego manda la misma lectura a la API con el `ts_entry_id` que regresó ThingSpeak.
- El LCD alterna cada 3 s entre: temperatura y agua sí/no · conductividad y TDS · turbidez y estado del WiFi · pH y su voltaje.

## Qué manda a la API

```json
{"dispositivo":"esp32-1","ph":7.12,"turbidez":2.4,"conductividad":412.3,"temperatura":22.40,"ts_entry_id":57,"rssi":-61,"firmware":"v1.8.1"}
```

Si un sensor falla o está desconectado, ese campo va como `null` (nunca 0 ni un valor viejo). `dispositivo` solo puede ser `esp32-1`: la API rechaza cualquier otro. `ts_entry_id` es la entrada que ThingSpeak le dio a esa misma lectura; con él el puente no la copia otra vez. Va con el header `X-API-Key`. Respuestas: `201` guardado, `400` un dato no tiene sentido (la API dice cuál), `401` falta la llave o no coincide, número negativo = no llegó a la laptop.

## Hardware

| Pieza | Modelo | Variable | Señal | Estado |
| --- | --- | --- | --- | --- |
| Microcontrolador | ESP32-WROOM-32 (DevKit 38 pines) | — | — | En uso |
| Conductividad | Keyestudio TDS V1 | µS/cm | Analógica | En uso |
| Turbidez | TSW-10 | % (0 = agua de referencia, 100 = opaca) | Analógica | En uso |
| Temperatura | DS18B20 | °C | Digital 1-Wire | En uso |
| Nivel | HC-SR04T | cm (distancia a la superficie) | Digital (trigger + echo) | En uso: decide si hay agua; no se guarda |
| Pantalla | LCD 16x2 | — | Paralelo 4 bits | En uso |
| pH | PH-4502C | pH | Analógica | En uso (calibrado con buffers 6.86 y 4.01) |

Para la PCB:

- Con el WiFi encendido, el ESP32 solo lee analógico en el ADC1 (GPIO32 a GPIO39). TDS, turbidez y pH van ahí.
- El echo del HC-SR04T sale a 5 V; el ESP32 aguanta 3.3 V.
- La salida Po del PH-4502C (módulo a 5 V) pasa por un divisor 10 kΩ / 20 kΩ; el firmware multiplica por 1.5 (`PH_FACTOR_DIVISOR`) para recuperar el voltaje del módulo.
- El TSW-10 se alimenta a 3.3 V, así su salida nunca pasa de 3.3 V y va directo al GPIO34. Su hoja de datos lo especifica a 5 V: por eso se calibra con su propia referencia de agua clara.
- Si un sensor falla, el firmware manda `NAN`: ThingSpeak omite el field, la API guarda `null` y el semáforo queda en gris.

## Archivos

| Archivo | Para qué |
| --- | --- |
| `secretos.example.h` | Plantilla de WiFi y llaves. Cópienla como `secretos.h` (no se sube a GitHub). |
| `prueba_red/prueba_red.ino` | Diagnóstico de red, sin sensores. Súbanlo primero. |
| `calidad_agua/calidad_agua.ino` | El firmware del equipo: pH, TDS, turbidez, DS18B20, HC-SR04T y LCD, con envío a ThingSpeak y a la API. |

Librerías: **OneWire**, **DallasTemperature** y **LiquidCrystal** (Arduino IDE → Gestionar librerías). Placa: **ESP32 Dev Module**, core de ESP32 2.0.3 o más nuevo.

## Calibrar la turbidez y el pH

El monitor serie imprime cada segundo:

```
Temp: 23.44 C | Cond: 612 uS/cm (TDS 306 ppm) | Turb: 2.4 % (1728 mV) | pH: 7.12 (2.477 V) | Distancia: 18.2 cm | Agua: si
```

### Turbidez

1. Metan el TSW-10 en agua clara de referencia (garrafón) y anoten los mV que marca `Turb`.
2. Pongan ese número en `TURB_CLARA_MV` (el equipo midió 1770) y suban otra vez el programa.

Fórmula: `turbidez % = 100 − (mV / TURB_CLARA_MV) × 100`, limitada a 0–100. 0 % = tan clara como la referencia; 100 % = no pasa luz.

### pH (dos puntos)

| Constante | Valor del equipo | Cómo sacarla |
| --- | --- | --- |
| `PH_BUFFER_ALTO` / `PH_V_ALTO` | 6.86 / 2.52 V | Sonda en el buffer de 6.86, esperen 1 min y anoten el voltaje de `pH (… V)` |
| `PH_BUFFER_BAJO` / `PH_V_BAJO` | 4.01 / 3.00 V | Enjuaguen, sonda en el buffer de 4.01 y anoten su voltaje |
| `PH_FACTOR_DIVISOR` | 1.5 | (10 k + 20 k) / 20 k; sin divisor, 1.0 |

Fórmula: recta entre los dos buffers, `pH = 6.86 + (4.01 − 6.86) / (V_bajo − V_alto) × (V − V_alto)`, limitada a 0–14. Si el voltaje baja de 0.3 V se toma como sensor desconectado (`null`).

### Detección de agua

`DISTANCIA_MAX_AGUA_CM` (30 cm) es la distancia máxima del sensor a la superficie que cuenta como "hay agua".

## Paso a paso: ESP32 → laptop

Para ThingSpeak basta con internet. Para la laptop, ESP32 y laptop deben estar en la **misma red** y la red debe dejar que se vean. El camino seguro es el **hotspot de un celular** en 2.4 GHz (iPhone: "Maximizar compatibilidad").

1. **Prendan la laptop.** Docker como en [`guias/FEDORA.md`](../guias/FEDORA.md) o [`guias/WINDOWS.md`](../guias/WINDOWS.md). Abran `http://localhost:8080/api/salud`: debe decir `"ok":true`.
2. **Misma red.** Laptop y ESP32 al mismo WiFi de 2.4 GHz.
3. **IP de la laptop.**
   - Fedora: `hostname -I` (la primera)
   - Windows: `ipconfig` → "Dirección IPv4" del adaptador Wi-Fi
   - Hotspot de la propia laptop: Fedora `10.42.0.1`, Windows `192.168.137.1`
4. **Puerto 8080 abierto.**
   - Fedora: `sudo firewall-cmd --permanent --add-port=8080/tcp && sudo firewall-cmd --reload`
     (con el hotspot de la laptop, revisen `sudo firewall-cmd --get-active-zones` y abran el puerto en la zona de esa interfaz con `--zone=`)
   - Windows, PowerShell como administrador: `powershell -ExecutionPolicy Bypass -File scripts\windows\abrir-firewall.ps1`
5. **Prueba con un celular** en la misma red: `http://IP-DE-LA-LAPTOP:8080/api/salud`. Si el celular la ve, el ESP32 también.
6. **`secretos.h`**: `WIFI_SSID`, `WIFI_PASSWORD`, `API_URL = "http://IP-DE-LA-LAPTOP:8080/api/lecturas"` y `API_KEY` igual a `ESP32_API_KEY` del `.env`.
7. **Suban `prueba_red/prueba_red.ino`** con una copia de `secretos.h` en `prueba_red/`. Monitor serie a 115200. Deben salir los cuatro pasos OK; el [4] revisa la llave sin guardar ninguna lectura. Se repite cada 30 s.
8. **Suban `calidad_agua/calidad_agua.ino`** (con su propio `secretos.h`) y revisen las lecturas con `scripts/fedora/ver-mariadb.sh` o `scripts\windows\ver-mariadb.ps1`.

## Red del Tec

Pide usuario y contraseña (WPA2-Enterprise). En `secretos.h`:

```cpp
const char* WIFI_SSID     = "NOMBRE_DE_LA_RED";
const char* WIFI_PASSWORD = "contraseña de la cuenta";
const bool  WIFI_EMPRESARIAL = true;
const char* WIFI_USUARIO     = "el mismo usuario que usan en la laptop";
```

El firmware usa PEAP + MSCHAPv2 sin certificado, lo más común en universidades. No está confirmada la configuración exacta del Tec: copien lo que usa la laptop para entrar a esa red.

- Es la cuenta personal de alguien del equipo y queda en el ESP32. `secretos.h` nunca va a GitHub.
- Si la prueba dice que hay internet pero la laptop no responde, la red aísla dispositivos. Dejen solo ThingSpeak y prendan el puente ([`guias/FEDORA.md`](../guias/FEDORA.md), Paso 11): las lecturas llegan igual a MariaDB.
- Si no entra aunque los datos estén bien, pregunten al profesor si hay una red para dispositivos IoT. La prueba imprime la MAC por si TI la pide.

## Si algo falla

| La prueba dice | Causa probable | Qué hacer |
| --- | --- | --- |
| `[1] WiFi: FALLA`, no encuentra la red | 5 GHz o nombre mal escrito | Hotspot en 2.4 GHz, revisen mayúsculas |
| `[1] WiFi: FALLA` con la red visible | Contraseña, o la red pide usuario | Revisen la clave; si pide usuario, `WIFI_EMPRESARIAL = true` |
| `[2] Internet: FALLA` | Red con página de inicio de sesión, o sin internet | Usen otra red |
| `[3] Laptop: NO RESPONDE` | IP, Docker apagado, firewall o red aislada | Pasos 3 a 5; si el celular tampoco la ve, cambien de red |
| `[4] Llave: MAL` | Llave distinta | `API_KEY` = `ESP32_API_KEY` del `.env`, sin espacios |

La IP de la laptop cambia con cada red. Revísenla antes de cada demo.
