# Manuales y hojas de datos

Ligas a la documentación oficial de cada pieza (revisadas en noviembre de 2026). Si tienen los PDF descargados, pueden guardarlos en esta misma carpeta con el nombre del componente (por ejemplo `DS18B20.pdf`).

## ESP32-WROOM-32

- Hoja de datos (Espressif): https://www.espressif.com/sites/default/files/documentation/esp32-wroom-32_datasheet_en.pdf
- Versión web: https://documentation.espressif.com/esp32-wroom-32_datasheet_en.html
- Arduino-ESP32 (instalación y API): https://docs.espressif.com/projects/arduino-esp32/en/latest/
- Datos clave: lógica de 3.3 V; con WiFi encendido solo funciona el ADC1 (GPIO 32–39). Espressif marca este módulo como *NRND* (no recomendado para diseños nuevos), pero sigue disponible en los DevKit.

## Keyestudio TDS Meter V1.0 (KS0429)

- Wiki: https://wiki.keyestudio.com/KS0429_keyestudio_TDS_Meter_V1.0
- Documentación: https://docs.keyestudio.com/projects/KS0429/en/latest/docs/KS0429.html
- Descargas (código y esquemático): https://fs.keyestudio.com/KS0429
- Datos clave: alimentación 3.3–5.5 V, salida analógica 0–2.3 V. En el firmware se compensa a 25 °C con la temperatura del DS18B20.

## DS18B20

- Página y hoja de datos (Analog Devices / Maxim): https://www.analog.com/en/products/ds18b20.html
- Datos clave: −55 a +125 °C, ±0.5 °C entre −10 y +85 °C, conversión de hasta 750 ms a 12 bits, bus 1-Wire con pull-up de 4.7 kΩ.
- Librerías: OneWire y DallasTemperature (Gestor de librerías de Arduino).

## HC-SR04T / JSN-SR04T

- Pinout y funcionamiento: https://components101.com/sensors/jsnsr04t-waterproof-ultrasonic-sensor-pinout-datasheet-working-application-alternative
- Manual V3.0: https://www.roboter-bausatz.de/media/pdf/c2/88/a1/JSN-SR04T-V3-0-file.pdf
- Datos clave: 5 V; rango aprox. 25–450 cm (v2) o 20–600 cm (v3). El Echo sale a 5 V: usar divisor hacia el ESP32.

## PH-4502C

No existe hoja de datos oficial del fabricante. Referencias útiles:

- Cirkit Designer: https://docs.cirkitdesigner.com/component/2a0a9d64-bdaf-4e0d-91e6-1493a82492c0/ph-sensor
- Uso y calibración con Arduino (raw.org): https://raw.org/software/drivers/ph-4502c-ph-sensor-with-arduino/
- Datos clave: módulo a 5 V, salida analógica Po (necesita divisor para el ESP32), calibración con el potenciómetro y soluciones buffer de pH 4, 7 y 10.

## Amphenol TSW-10

- Hoja de datos: https://www.amphenol-sensors.com/hubfs/AAS-920-479D-Thermometrics-TSW-10-022724-web.pdf
- Página del producto: https://amphenol-sensors.com/en/thermometrics/turbidity/934-tsw-10
- Librería de referencia: https://github.com/RobTillaart/TSW10
- Datos clave: 5 V CD, máximo 30 mA, salida por fototransistor. La página muestra la turbidez en porcentaje (0 % = agua limpia).

## Libros de la clase

No se suben al repositorio porque tienen derechos de autor; se citan en el [booklet](../../booklet/Booklet_Water_Boys.pdf):

- Batrinu, C. (2017). *ESP8266 Home Automation Projects*. Packt. ISBN 978-1-78728-262-9.
- Schwartz, M. (2017). *ESP8266 Internet of Things Cookbook*. Packt. ISBN 978-1-78728-810-2.
- Thakur, M. R. *NodeMCU ESP8266 Communication Methods and Protocols: Programming with Arduino IDE*. circuits4you.
