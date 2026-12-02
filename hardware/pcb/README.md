# PCB

Placa diseñada por el equipo en KiCad 10. **El prototipo que funciona está armado en protoboard** con los pines del firmware; la PCB es el diseño para la siguiente versión.

En la placa, el ESP32 DevKit de 38 pines va montado en dos tiras hembra (J1 y J2) y cada sensor se conecta a su propio conector.

![Vista de la PCB](pcb_vista.svg)

*Vista generada con `dibujar_pcb.py` a partir del archivo de la placa (pistas por la cara de abajo; el plano de tierra no se dibuja).*

| Archivo | Qué es |
|---|---|
| `ESP32-PINOUT.kicad_pro` | Proyecto de KiCad (ábranlo primero) |
| `ESP32-PINOUT.kicad_sch` | Esquemático |
| `ESP32-PINOUT.kicad_pcb` | Diseño de la placa: 76 × 81 mm, pistas por la cara inferior y plano de GND |
| `pcb_vista.svg` / `dibujar_pcb.py` | Vista rápida de la placa sin abrir KiCad |

Los archivos `.kicad_prl` y `.lck` son locales de cada computadora y no se suben.

## Conectores

| Ref. | Para qué | Pines |
|---|---|---|
| J1 | Tira izquierda del ESP32 | 3V3 · EN · **VP 36 → TDS** · VN 39 · **34 → TSW-10** · **35 → pH** · **32 → LCD RS** · **33 → LCD E** · 25 · **26 → LCD D4** · **27 → LCD D5** · **14 → LCD D6** · 12 · GND · **13 → LCD D7** · SD2 · SD3 · CMD · 5V |
| J2 | Tira derecha del ESP32 (solo los usados) | **4 → Trig** · **16 → Echo** · 17 (sin usar) · **21 → DS18B20** · GND |
| J3 | DS18B20 | 3V3 · DQ · GND |
| J4 | TDS Keyestudio | GND · 3V3 · señal |
| J5 | HC-SR04T | GND · Echo · Trig · 5V |
| J6 | PH-4502C | (To, Do sin usar) · Po · — · GND · 5V |
| J7 | TSW-10 | GND · salida · 5V |
| J8 | LCD 16x2 | VSS (GND) · VDD (5V) · V0 (GND) · RS · RW (GND) · E · D4 · D5 · D6 · D7 · A (5V con R8) · K (GND) |

## Resistencias

| Ref. | Valor | Función |
|---|---|---|
| R1 | 4.7 kΩ | Pull-up del DS18B20 (DQ a 3.3 V) |
| R2 / R3 | 1 kΩ / 2 kΩ | Divisor del Echo: 5 V → 3.3 V |
| R4 / R5 | 10 kΩ / 15 kΩ | Divisor del pH: Po × 0.6 hacia GPIO 35 |
| R6 / R7 | por definir | Divisor de la salida del TSW-10 hacia GPIO 34 |
| R8 | por definir | Limitador de la luz de fondo del LCD |

## Diferencias con el prototipo en protoboard (firmware v1.8.1)

| Señal | PCB | Firmware (`calidad_agua.ino`) |
|---|---|---|
| Trig del HC-SR04T | GPIO 4 | `TRIG_PIN 16` |
| Echo del HC-SR04T | GPIO 16 (con divisor) | `ECHO_PIN 17` |
| TSW-10 | Alimentado a 5 V, salida con divisor R6/R7 | Comentario: alimentado a 3.3 V, sin divisor |
| pH | GPIO 35 con divisor 10 k / 15 k (×0.6) | GPIO 35 con divisor 10 k / 20 k (`PH_FACTOR_DIVISOR 1.5`) |

Mientras el prototipo siga en protoboard, el firmware y el booklet usan los pines de la protoboard. Si se pasa a esta placa, hay que cambiar en el firmware `TRIG_PIN` a 4 y `ECHO_PIN` a 16, poner `PH_FACTOR_DIVISOR` en 1.667 (o cambiar R5 a 20 kΩ) y recalibrar `TURB_CLARA_MV` con el divisor puesto.
