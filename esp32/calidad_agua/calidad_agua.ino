/*
 * Calidad del agua · ESP32 (esp32-1)
 *
 * Firmware del equipo Water Boys:
 *   - PH-4502C (GPIO 35, divisor 10k/20k) → pH con calibración de dos puntos (buffers 6.86 y 4.01).
 *   - TSW-10 a 3.3 V (GPIO 34) → turbidez en % (0 = como el agua de referencia).
 *   - TDS Keyestudio (GPIO 36) → conductividad en µS/cm con compensación por temperatura.
 *   - DS18B20 (GPIO 21) → temperatura en °C.
 *   - HC-SR04T (Trig 16, Echo 17) → detecta si hay agua (≤ 30 cm); sin agua no se envía nada.
 *   - LCD 16x2 en modo 4 bits → muestra las lecturas en cuatro pantallas.
 *
 * Cada 20 s publica primero en ThingSpeak y luego manda la misma lectura a la API
 * con el número de entrada de ThingSpeak (ts_entry_id), para que MariaDB no la guarde dos veces.
 * El WiFi y las llaves van en secretos.h (copien esp32/secretos.example.h; nunca se sube).
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal.h>
#include "secretos.h"

// ---------- CONFIGURACIÓN ----------

const char* DISPOSITIVO = "esp32-1";   // así aparece en MariaDB
const char* FIRMWARE    = "v1.8.1";    // súbanla cuando cambien el código

// Pines
#define TDS_PIN   36    // ADC1 (VP): sigue funcionando con el WiFi encendido
#define TURB_PIN  34    // ADC1, solo entrada. TSW-10 alimentado a 3.3 V
#define PH_PIN    35    // ADC1, solo entrada. Módulo 4502C (5 V) con divisor 10k/20k
#define TEMP_PIN  21
#define TRIG_PIN  16
#define ECHO_PIN  17    // el echo del HC-SR04T sale a 5 V: bájenlo a 3.3 V en la PCB

// Pines del LCD 16x2 (modo 4 bits)
#define LCD_RS  32
#define LCD_E   33
#define LCD_D4  26
#define LCD_D5  27
#define LCD_D6  14
#define LCD_D7  13

#define SCOUNT 30       // muestras (TDS, turbidez y pH) para la mediana

// Calibración de turbidez: voltaje (mV) del sensor en agua CLARA (garrafón).
// REEMPLAZA con tu medición: es el Vclear de la fórmula.
#define TURB_CLARA_MV 1770


// Calibración de pH (dos puntos). Los voltajes son los del MÓDULO (ya sin el divisor).
// REEMPLAZA PH_V_ALTO y PH_V_BAJO con lo que mediste en cada buffer.
#define PH_BUFFER_ALTO   6.86    // pH del buffer 1
#define PH_BUFFER_BAJO   4.01    // pH del buffer 2
#define PH_V_ALTO        2.52    // voltaje (V) del módulo en el buffer de 6.86
#define PH_V_BAJO        3.00    // voltaje (V) del módulo en el buffer de 4.01
#define PH_FACTOR_DIVISOR 1.5    // (10k + 20k) / 20k. Si no usan divisor: 1.0

// Campos de ThingSpeak
#define TS_FIELD_PH            1     // cambien si su canal usa otro campo
#define TS_FIELD_TURBIDEZ      2
#define TS_FIELD_CONDUCTIVIDAD 3
#define TS_FIELD_TEMPERATURA   4

// Intervalos (ms)
#define SAMPLE_INTERVAL      40
#define READ_INTERVAL        1000    // el DS18B20 tarda hasta 750 ms en convertir
#define SEND_INTERVAL        20000
#define LCD_PAGE_INTERVAL    3000    // cada cuánto cambia la pantalla del LCD

// Distancia (cm) del sensor a la superficie. Si la lectura es menor o igual
// a este valor, se considera que hay agua y se envían los datos.
#define DISTANCIA_MAX_AGUA_CM 30.0

// ---------- VARIABLES GLOBALES ----------

OneWire oneWire(TEMP_PIN);
DallasTemperature tempSensor(&oneWire);

// RS, E, D4, D5, D6, D7
LiquidCrystal lcd(LCD_RS, LCD_E, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

int tdsBuffer[SCOUNT];        // milivolts
int turbBuffer[SCOUNT];       // milivolts
int phBuffer[SCOUNT];         // milivolts (en el pin, después del divisor)
int bufferIndex = 0;

float temperatura   = NAN;    // °C
float conductividad = NAN;    // µS/cm
float tds           = NAN;    // ppm (conductividad x 0.5)
float turbidezMV    = NAN;    // mV de la salida del TSW-10 (Vout)
float turbidez      = NAN;    // % de turbidez (0 = clara, 100 = opaca)
float phVoltaje     = NAN;    // V en la salida del módulo de pH
float ph            = NAN;    // pH (0 a 14)
float distancia     = NAN;    // cm del sensor a la superficie

unsigned long lastSample = 0;
unsigned long lastRead = 0;
unsigned long lastSend = 0;

// ---------- DETECCIÓN DE AGUA ----------

// Hay agua si el sensor ultrasónico lee una distancia válida <= 30 cm.
// Sin eco (NAN) se considera "sin agua".
bool hayAgua() {
  if (isnan(distancia)) return false;
  return distancia <= DISTANCIA_MAX_AGUA_CM;
}

// ---------- PANTALLA LCD ----------

// Escribe una línea completa (rellena con espacios, así no quedan restos).
void lcdLinea(int fila, const char* texto) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", texto);
  lcd.setCursor(0, fila);
  lcd.print(buf);
}

void iniciarLCD() {
  lcd.begin(16, 2);
  lcd.clear();
  lcdLinea(0, "Calidad del agua");
  lcdLinea(1, FIRMWARE);
}

// Alterna entre cuatro pantallas cada LCD_PAGE_INTERVAL ms.
void actualizarLCD() {
  char l1[17], l2[17];
  int pagina = (millis() / LCD_PAGE_INTERVAL) % 4;

  if (pagina == 0) {
    if (isnan(temperatura)) snprintf(l1, sizeof(l1), "Temp: --");
    else                    snprintf(l1, sizeof(l1), "Temp: %.1f C", temperatura);

    if (isnan(distancia))   snprintf(l2, sizeof(l2), "Agua: sin eco");
    else                    snprintf(l2, sizeof(l2), "Agua:%s %.0f cm", hayAgua() ? "si" : "no", distancia);
  } else if (pagina == 1) {
    if (isnan(conductividad)) {
      snprintf(l1, sizeof(l1), "Cond: --");
      snprintf(l2, sizeof(l2), "TDS: --");
    } else {
      snprintf(l1, sizeof(l1), "Cond: %.0f uS/cm", conductividad);
      snprintf(l2, sizeof(l2), "TDS: %.0f ppm", tds);
    }
  } else if (pagina == 2) {
    if (isnan(turbidez)) snprintf(l1, sizeof(l1), "Turb: --");
    else                 snprintf(l1, sizeof(l1), "Turb: %.1f %%", turbidez);
    snprintf(l2, sizeof(l2), "WiFi: %s", WiFi.status() == WL_CONNECTED ? "OK" : "sin red");
  } else {
    if (isnan(ph)) {
      snprintf(l1, sizeof(l1), "pH: --");
      snprintf(l2, sizeof(l2), "sin sensor");
    } else {
      snprintf(l1, sizeof(l1), "pH: %.2f", ph);
      snprintf(l2, sizeof(l2), "V pH: %.3f V", phVoltaje);
    }
  }

  lcdLinea(0, l1);
  lcdLinea(1, l2);
}

// ---------- WIFI ----------

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Conectando a ");
  Serial.print(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  if (WIFI_EMPRESARIAL) {
    // Red con usuario + contraseña (PEAP). Tec-IoT solo pide contraseña: déjenlo en false.
    WiFi.begin(WIFI_SSID, WPA2_AUTH_PEAP, WIFI_USUARIO, WIFI_USUARIO, WIFI_PASSWORD);
  } else {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }

  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\nConectado. IP: ");
    Serial.print(WiFi.localIP());
    Serial.print(" · señal ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\nNo se pudo conectar al WiFi");
  }
}

// ---------- ENVÍO ----------

// Número para JSON: null si el sensor falló.
String numeroJSON(float v, int decimales) {
  if (isnan(v)) return "null";
  return String(v, decimales);
}

// API de la laptop → MariaDB. Regresa el código HTTP (201 = guardado).
int enviarAPI(long entradaTS) {
  String json = "{\"dispositivo\":\"" + String(DISPOSITIVO) + "\"";
  json += ",\"ph\":" + numeroJSON(ph, 2);
  json += ",\"turbidez\":" + numeroJSON(turbidez, 1);   // porcentaje
  json += ",\"conductividad\":" + numeroJSON(conductividad, 1);
  json += ",\"temperatura\":" + numeroJSON(temperatura, 2);
  if (entradaTS > 0) json += ",\"ts_entry_id\":" + String(entradaTS);   // evita duplicados con el puente
  json += ",\"rssi\":" + String(WiFi.RSSI());
  json += ",\"firmware\":\"" + String(FIRMWARE) + "\"}";

  HTTPClient http;
  http.begin(API_URL);
  http.setTimeout(5000);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-API-Key", API_KEY);
  int codigo = http.POST(json);

  Serial.print("API -> ");
  Serial.print(codigo);
  if (codigo == 201) {
    Serial.println(" guardado en MariaDB");
  } else if (codigo < 0) {
    Serial.println(" no llega a la laptop: revisen API_URL, Docker, firewall y que estén en la misma red");
  } else {
    Serial.print(" ");
    Serial.println(http.getString());   // la API explica qué estuvo mal
  }
  http.end();
  return codigo;
}

// ThingSpeak → lo que lee la página en GitHub Pages. Se salta si no hay Write Key.
// Regresa el número de entrada que asignó ThingSpeak (0 si no se publicó).
long enviarThingSpeak() {
  if (strlen(TS_WRITE_KEY) < 10 || strncmp(TS_WRITE_KEY, "PEGAR", 5) == 0) return 0;

  String url = "https://api.thingspeak.com/update?api_key=";
  url += TS_WRITE_KEY;
  if (!isnan(ph))            url += "&field" + String(TS_FIELD_PH) + "=" + String(ph, 2);
  if (!isnan(turbidez))      url += "&field" + String(TS_FIELD_TURBIDEZ) + "=" + String(turbidez, 1);
  if (!isnan(conductividad)) url += "&field" + String(TS_FIELD_CONDUCTIVIDAD) + "=" + String(conductividad, 0);
  if (!isnan(temperatura))   url += "&field" + String(TS_FIELD_TEMPERATURA) + "=" + String(temperatura, 1);

  WiFiClientSecure cliente;
  cliente.setInsecure();   // prototipo: HTTPS sin validar certificado
  HTTPClient http;
  http.begin(cliente, url);
  int codigo = http.GET();
  long entrada = 0;
  Serial.print("ThingSpeak -> ");
  if (codigo == 200) {
    entrada = http.getString().toInt();   // 0 = la rechazó por mandar muy seguido
    Serial.print("entrada ");
    Serial.println(entrada);
  } else {
    Serial.println(codigo);
  }
  http.end();
  return entrada;
}

// Solo envía si hay agua presente (distancia <= 30 cm).
void enviarDatos() {
  if (!hayAgua()) {
    Serial.println("Sin agua detectada: no se envian datos");
    return;
  }
  conectarWiFi();
  if (WiFi.status() != WL_CONNECTED) return;
  long entradaTS = enviarThingSpeak();   // primero ThingSpeak para saber su número de entrada
  enviarAPI(entradaTS);
}

// ---------- SENSOR DE TEMPERATURA (DS18B20) ----------

void iniciarTemperatura() {
  tempSensor.begin();
  tempSensor.setWaitForConversion(false);   // no frena el loop mientras convierte
  tempSensor.requestTemperatures();
}

// Lee la conversión anterior y pide la siguiente.
float leerTemperatura() {
  float t = tempSensor.getTempCByIndex(0);
  tempSensor.requestTemperatures();
  if (t == DEVICE_DISCONNECTED_C) {   // -127 = sensor desconectado
    Serial.println("Error: DS18B20 no detectado");
    return NAN;
  }
  return t;
}

// ---------- MUESTREO ANALÓGICO (TDS, TURBIDEZ y pH) ----------

void iniciarAnalogicos() {
  pinMode(TDS_PIN, INPUT);
  pinMode(TURB_PIN, INPUT);
  pinMode(PH_PIN, INPUT);
}

// Llamar seguido desde loop(); toma una muestra de cada sensor cada 40 ms.
// analogReadMilliVolts usa la calibración de fábrica del ESP32.
void muestrearAnalogicos() {
  if (millis() - lastSample >= SAMPLE_INTERVAL) {
    lastSample = millis();
    tdsBuffer[bufferIndex]  = analogReadMilliVolts(TDS_PIN);
    turbBuffer[bufferIndex] = analogReadMilliVolts(TURB_PIN);
    phBuffer[bufferIndex]   = analogReadMilliVolts(PH_PIN);
    bufferIndex = (bufferIndex + 1) % SCOUNT;
  }
}

int getMedianNum(int bArray[], int iFilterLen) {
  int bTab[iFilterLen];
  for (int i = 0; i < iFilterLen; i++) bTab[i] = bArray[i];

  for (int j = 0; j < iFilterLen - 1; j++) {
    for (int i = 0; i < iFilterLen - j - 1; i++) {
      if (bTab[i] > bTab[i + 1]) {
        int tmp = bTab[i];
        bTab[i] = bTab[i + 1];
        bTab[i + 1] = tmp;
      }
    }
  }

  if (iFilterLen & 1) return bTab[(iFilterLen - 1) / 2];
  return (bTab[iFilterLen / 2] + bTab[iFilterLen / 2 - 1]) / 2;
}

// ---------- SENSOR TDS (Keyestudio TDS V1) ----------

// Conductividad en µS/cm (curva del módulo). El TDS en ppm es la mitad.
float leerConductividad(float tempC) {
  float voltaje = getMedianNum(tdsBuffer, SCOUNT) / 1000.0;
  if (isnan(tempC)) tempC = 25.0;               // sin temperatura, se asume 25 °C
  float coef = 1.0 + 0.02 * (tempC - 25.0);     // compensación por temperatura
  float v = voltaje / coef;

  return 133.42 * v * v * v - 255.86 * v * v + 857.39 * v;
}

// ---------- SENSOR DE TURBIDEZ (TSW-10, alimentado a 3.3 V) ----------

// Vout en mV (mediana de las últimas muestras).
float leerTurbidezMV() {
  return (float)getMedianNum(turbBuffer, SCOUNT);
}

// Turbidez (%) = 100 - (Vout / Vclear) * 100
// 0 % = tan clara como tu referencia; 100 % = no pasa luz.
float turbidezPorcentaje(float mv) {
  if (isnan(mv)) return NAN;
  float p = 100.0 - (mv / TURB_CLARA_MV) * 100.0;
  if (p < 0.0)   p = 0.0;     // más clara que la referencia
  if (p > 100.0) p = 100.0;
  return p;
}

// ---------- SENSOR DE pH (módulo 4502C) ----------

// Voltaje en la salida del módulo (mediana, compensando el divisor).
float leerPHVoltaje() {
  return getMedianNum(phBuffer, SCOUNT) / 1000.0 * PH_FACTOR_DIVISOR;
}

// Calibración de dos puntos (recta entre los dos buffers).
// Con el sensor desconectado el voltaje cae casi a 0: se reporta NAN.
float phDesdeVoltaje(float v) {
  if (v < 0.3) return NAN;
  float pendiente = (PH_BUFFER_BAJO - PH_BUFFER_ALTO) / (PH_V_BAJO - PH_V_ALTO);
  float p = PH_BUFFER_ALTO + pendiente * (v - PH_V_ALTO);
  if (p < 0.0)  p = 0.0;
  if (p > 14.0) p = 14.0;
  return p;
}

// ---------- SENSOR ULTRASÓNICO (HC-SR04T) ----------

void iniciarUltrasonico() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
}

float leerDistancia() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);  // timeout 30 ms
  if (duracion == 0) return NAN;                   // sin eco
  return duracion * 0.0343 / 2.0;                  // cm
}

// ---------- SETUP / LOOP ----------

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.printf("\nCalidad del agua · %s · firmware %s\n", DISPOSITIVO, FIRMWARE);

  iniciarLCD();
  iniciarTemperatura();
  iniciarAnalogicos();
  iniciarUltrasonico();
  conectarWiFi();
}

void loop() {
  muestrearAnalogicos();

  if (millis() - lastRead >= READ_INTERVAL) {
    lastRead = millis();

    temperatura   = leerTemperatura();
    conductividad = leerConductividad(temperatura);
    tds           = conductividad * 0.5;
    turbidezMV    = leerTurbidezMV();
    turbidez      = turbidezPorcentaje(turbidezMV);
    phVoltaje     = leerPHVoltaje();
    ph            = phDesdeVoltaje(phVoltaje);
    distancia     = leerDistancia();

    Serial.printf("Temp: %.2f C | Cond: %.0f uS/cm (TDS %.0f ppm) | Turb: %.1f %% (%.0f mV) | pH: %.2f (%.3f V) | Distancia: %.1f cm | Agua: %s\n",
                  temperatura, conductividad, tds, turbidez, turbidezMV, ph, phVoltaje, distancia, hayAgua() ? "si" : "no");

    actualizarLCD();
  }

  if (millis() - lastSend >= SEND_INTERVAL) {
    lastSend = millis();
    enviarDatos();
  }
}