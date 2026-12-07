#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal.h>
#include "secretos.h"

const char* DISPOSITIVO = "esp32-1";
const char* FIRMWARE    = "v1.8.1";

#define TDS_PIN   36
#define TURB_PIN  34
#define PH_PIN    35
#define TEMP_PIN  21
#define TRIG_PIN  16
#define ECHO_PIN  17

#define LCD_RS  32
#define LCD_E   33
#define LCD_D4  26
#define LCD_D5  27
#define LCD_D6  14
#define LCD_D7  13

#define SCOUNT 30

#define TURB_CLARA_MV 1770

#define PH_BUFFER_ALTO   6.86
#define PH_BUFFER_BAJO   4.01
#define PH_V_ALTO        2.52
#define PH_V_BAJO        3.00
#define PH_FACTOR_DIVISOR 1.5

#define TS_FIELD_PH            1
#define TS_FIELD_TURBIDEZ      2
#define TS_FIELD_CONDUCTIVIDAD 3
#define TS_FIELD_TEMPERATURA   4

#define SAMPLE_INTERVAL      40
#define READ_INTERVAL        1000
#define SEND_INTERVAL        20000
#define LCD_PAGE_INTERVAL    3000

#define DISTANCIA_MAX_AGUA_CM 30.0

OneWire oneWire(TEMP_PIN);
DallasTemperature tempSensor(&oneWire);

LiquidCrystal lcd(LCD_RS, LCD_E, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

int tdsBuffer[SCOUNT];
int turbBuffer[SCOUNT];
int phBuffer[SCOUNT];
int bufferIndex = 0;

float temperatura   = NAN;
float conductividad = NAN;
float tds           = NAN;
float turbidezMV    = NAN;
float turbidez      = NAN;
float phVoltaje     = NAN;
float ph            = NAN;
float distancia     = NAN;

unsigned long lastSample = 0;
unsigned long lastRead = 0;
unsigned long lastSend = 0;

bool hayAgua() {
  if (isnan(distancia)) return false;
  return distancia <= DISTANCIA_MAX_AGUA_CM;
}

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

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Conectando a ");
  Serial.print(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  if (WIFI_EMPRESARIAL) {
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

String numeroJSON(float v, int decimales) {
  if (isnan(v)) return "null";
  return String(v, decimales);
}

int enviarAPI(long entradaTS) {
  String json = "{\"dispositivo\":\"" + String(DISPOSITIVO) + "\"";
  json += ",\"ph\":" + numeroJSON(ph, 2);
  json += ",\"turbidez\":" + numeroJSON(turbidez, 1);
  json += ",\"conductividad\":" + numeroJSON(conductividad, 1);
  json += ",\"temperatura\":" + numeroJSON(temperatura, 2);
  if (entradaTS > 0) json += ",\"ts_entry_id\":" + String(entradaTS);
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
    Serial.println(http.getString());
  }
  http.end();
  return codigo;
}

long enviarThingSpeak() {
  if (strlen(TS_WRITE_KEY) < 10 || strncmp(TS_WRITE_KEY, "PEGAR", 5) == 0) return 0;

  String url = "https://api.thingspeak.com/update?api_key=";
  url += TS_WRITE_KEY;
  if (!isnan(ph))            url += "&field" + String(TS_FIELD_PH) + "=" + String(ph, 2);
  if (!isnan(turbidez))      url += "&field" + String(TS_FIELD_TURBIDEZ) + "=" + String(turbidez, 1);
  if (!isnan(conductividad)) url += "&field" + String(TS_FIELD_CONDUCTIVIDAD) + "=" + String(conductividad, 0);
  if (!isnan(temperatura))   url += "&field" + String(TS_FIELD_TEMPERATURA) + "=" + String(temperatura, 1);

  WiFiClientSecure cliente;
  cliente.setInsecure();
  HTTPClient http;
  http.begin(cliente, url);
  int codigo = http.GET();
  long entrada = 0;
  Serial.print("ThingSpeak -> ");
  if (codigo == 200) {
    entrada = http.getString().toInt();
    Serial.print("entrada ");
    Serial.println(entrada);
  } else {
    Serial.println(codigo);
  }
  http.end();
  return entrada;
}

void enviarDatos() {
  if (!hayAgua()) {
    Serial.println("Sin agua detectada: no se envian datos");
    return;
  }
  conectarWiFi();
  if (WiFi.status() != WL_CONNECTED) return;
  long entradaTS = enviarThingSpeak();
  enviarAPI(entradaTS);
}

void iniciarTemperatura() {
  tempSensor.begin();
  tempSensor.setWaitForConversion(false);
  tempSensor.requestTemperatures();
}

float leerTemperatura() {
  float t = tempSensor.getTempCByIndex(0);
  tempSensor.requestTemperatures();
  if (t == DEVICE_DISCONNECTED_C) {
    Serial.println("Error: DS18B20 no detectado");
    return NAN;
  }
  return t;
}

void iniciarAnalogicos() {
  pinMode(TDS_PIN, INPUT);
  pinMode(TURB_PIN, INPUT);
  pinMode(PH_PIN, INPUT);
}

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

float leerConductividad(float tempC) {
  float voltaje = getMedianNum(tdsBuffer, SCOUNT) / 1000.0;
  if (isnan(tempC)) tempC = 25.0;
  float coef = 1.0 + 0.02 * (tempC - 25.0);
  float v = voltaje / coef;

  return 133.42 * v * v * v - 255.86 * v * v + 857.39 * v;
}

float leerTurbidezMV() {
  return (float)getMedianNum(turbBuffer, SCOUNT);
}

float turbidezPorcentaje(float mv) {
  if (isnan(mv)) return NAN;
  float p = 100.0 - (mv / TURB_CLARA_MV) * 100.0;
  if (p < 0.0)   p = 0.0;
  if (p > 100.0) p = 100.0;
  return p;
}

float leerPHVoltaje() {
  return getMedianNum(phBuffer, SCOUNT) / 1000.0 * PH_FACTOR_DIVISOR;
}

float phDesdeVoltaje(float v) {
  if (v < 0.3) return NAN;
  float pendiente = (PH_BUFFER_BAJO - PH_BUFFER_ALTO) / (PH_V_BAJO - PH_V_ALTO);
  float p = PH_BUFFER_ALTO + pendiente * (v - PH_V_ALTO);
  if (p < 0.0)  p = 0.0;
  if (p > 14.0) p = 14.0;
  return p;
}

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

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duracion == 0) return NAN;
  return duracion * 0.0343 / 2.0;
}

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