# Hardware

Piezas del monitor, cómo se conectan al ESP32 y dónde está la documentación de cada una.

| Carpeta | Contenido |
|---|---|
| [`manuales/`](manuales/) | Hojas de datos y manuales oficiales de cada sensor y del ESP32 |
| [`pcb/`](pcb/) | Proyecto de KiCad de la PCB (esquemático y placa), vista de la placa y mapa de conectores |

## Lista de materiales

| # | Pieza | Modelo | Estado | Manual |
|---|---|---|---|---|
| 1 | Microcontrolador | ESP32-WROOM-32 DevKit de 38 pines | ✅ En uso | [ver](manuales/README.md#esp32-wroom-32) |
| 2 | Conductividad / TDS | Keyestudio TDS Meter V1.0 (KS0429) | ✅ En uso | [ver](manuales/README.md#keyestudio-tds-meter-v10-ks0429) |
| 3 | Temperatura | DS18B20 a prueba de agua | ✅ En uso | [ver](manuales/README.md#ds18b20) |
| 4 | Nivel (distancia) | HC-SR04T / JSN-SR04T | ✅ En uso (detecta si hay agua) | [ver](manuales/README.md#hc-sr04t--jsn-sr04t) |
| 5 | pH | PH-4502C con electrodo BNC | ✅ En uso | [ver](manuales/README.md#ph-4502c) |
| 6 | Turbidez | Amphenol TSW-10 | ✅ En uso | [ver](manuales/README.md#amphenol-tsw-10) |
| 7 | Pantalla | LCD 16x2 (HD44780, modo 4 bits) | ✅ En uso | — |
| 8 | Pull-up del DS18B20 | Resistencia 4.7 kΩ | ✅ | — |
| 9 | Divisores 5 V → 3.3 V | Resistencias 1 kΩ y 2 kΩ (Echo), 10 kΩ y 20 kΩ (pH) | ✅ | — |
| 10 | Montaje | Protoboard / PCB del equipo, cables Dupont | ✅ | — |
| 11 | Alimentación | Cable USB de datos y cargador de 5 V | ✅ | — |

## Conexiones

| Sensor | Pin del sensor | ESP32 | Alimentación |
|---|---|---|---|
| TDS Keyestudio | A (señal) | **GPIO 36** (VP, ADC1) | 3V3 y GND |
| DS18B20 | DQ (amarillo) | **GPIO 21** + 4.7 kΩ a 3V3 | 3V3 (rojo) y GND (negro) |
| HC-SR04T | Trig | **GPIO 16** | 5V (VIN) y GND |
| HC-SR04T | Echo | **GPIO 17** con divisor 1 kΩ / 2 kΩ | — |
| TSW-10 | Salida | **GPIO 34** (ADC1), directo | **3V3** y GND |
| LCD 16x2 | RS · E | **GPIO 32** · **GPIO 33** | Según el módulo (VDD, VSS, RW a GND, contraste V0) |
| LCD 16x2 | D4 · D5 · D6 · D7 | **GPIO 26** · **27** · **14** · **13** | — |
| PH-4502C | Po | **GPIO 35** (ADC1) con divisor 10 kΩ / 20 kΩ | 5V y GND |

Reglas:

1. **Solo ADC1 (GPIO 32–39) para señales analógicas.** El ADC2 deja de funcionar mientras el WiFi está encendido.
2. **Nada de 5 V directo a un pin.** El Echo pasa por un divisor (1 kΩ arriba, 2 kΩ abajo) y la salida del pH por otro (10 kΩ arriba, 20 kΩ abajo). El TSW-10 se alimenta a 3.3 V para que su salida vaya directo.
3. **Tierra común** entre el ESP32 y todos los sensores.

El firmware ([`esp32/calidad_agua`](../esp32/calidad_agua/)) lee pH, TDS, turbidez, temperatura y distancia, y muestra todo en el LCD. La calibración de turbidez y pH está en [`esp32/README.md`](../esp32/README.md#calibrar-la-turbidez-y-el-ph).

El prototipo está armado en protoboard con estos pines. La PCB diseñada usa otros para el HC-SR04T (Trig 4, Echo 16) y otro divisor para el pH: ver [diferencias](pcb/README.md#diferencias-con-el-prototipo-en-protoboard-firmware-v171).

El diagrama de conexiones completo está en el [booklet](../booklet/Booklet_Water_Boys.pdf), sección 02.
