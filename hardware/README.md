# Hardware

Piezas del monitor, cómo se conectan al ESP32 y dónde está la documentación de cada una.

| Carpeta | Contenido |
|---|---|
| [`manuales/`](manuales/) | Hojas de datos y manuales oficiales de cada sensor y del ESP32 |
| [`pcb/`](pcb/) | Esquemático y archivos de la PCB del equipo |

## Lista de materiales

| # | Pieza | Modelo | Estado | Manual |
|---|---|---|---|---|
| 1 | Microcontrolador | ESP32-WROOM-32 DevKit de 38 pines | ✅ En uso | [ver](manuales/README.md#esp32-wroom-32) |
| 2 | Conductividad / TDS | Keyestudio TDS Meter V1.0 (KS0429) | ✅ En uso | [ver](manuales/README.md#keyestudio-tds-meter-v10-ks0429) |
| 3 | Temperatura | DS18B20 a prueba de agua | ✅ En uso | [ver](manuales/README.md#ds18b20) |
| 4 | Nivel (distancia) | HC-SR04T / JSN-SR04T | ✅ En uso (solo monitor serie) | [ver](manuales/README.md#hc-sr04t--jsn-sr04t) |
| 5 | pH | PH-4502C con electrodo BNC | ✅ En uso | [ver](manuales/README.md#ph-4502c) |
| 6 | Turbidez | Amphenol TSW-10 | ✅ En uso | [ver](manuales/README.md#amphenol-tsw-10) |
| 7 | Pull-up del DS18B20 | Resistencia 4.7 kΩ | ✅ | — |
| 8 | Divisores 5 V → 3.3 V | Resistencias 1 kΩ y 2 kΩ | ✅ | — |
| 9 | Montaje | Protoboard / PCB del equipo, cables Dupont | ✅ | — |
| 10 | Calibración de pH | Soluciones buffer pH 4, 7 y 10 | ✅ | — |
| 11 | Alimentación | Cable USB de datos y cargador de 5 V | ✅ | — |

## Conexiones

| Sensor | Pin del sensor | ESP32 | Alimentación |
|---|---|---|---|
| TDS Keyestudio | A (señal) | **GPIO 36** (VP, ADC1) | 3V3 y GND |
| DS18B20 | DQ (amarillo) | **GPIO 4** + 4.7 kΩ a 3V3 | 3V3 (rojo) y GND (negro) |
| HC-SR04T | Trig | **GPIO 16** | 5V (VIN) y GND |
| HC-SR04T | Echo | **GPIO 17** con divisor 1 kΩ / 2 kΩ | — |
| PH-4502C | Po | **GPIO 34** (ADC1) con divisor 1 kΩ / 2 kΩ | 5V y GND |
| TSW-10 | Salida | **GPIO 39** (VN, ADC1) con divisor 1 kΩ / 2 kΩ | 5V y GND |

Reglas:

1. **Solo ADC1 (GPIO 32–39) para señales analógicas.** El ADC2 deja de funcionar mientras el WiFi está encendido.
2. **Nada de 5 V directo a un pin.** El Echo y las salidas de pH y turbidez pasan por un divisor (1 kΩ arriba, 2 kΩ abajo).
3. **Tierra común** entre el ESP32 y todos los sensores.

El firmware ([`esp32/calidad_agua`](../esp32/calidad_agua/)) lee los cinco sensores. La calibración de pH y turbidez está en [`esp32/README.md`](../esp32/README.md#calibrar-ph-y-turbidez).

El diagrama de conexiones completo está en el [booklet](../booklet/Booklet_Water_Boys.pdf), sección 02.
