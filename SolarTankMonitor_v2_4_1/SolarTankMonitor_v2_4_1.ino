/*
  =====================================================================
   Monitor del calentador solar - Firmware v2 (ESP32 DevKit v1)
  =====================================================================
   - Calibración del nivel guardada en memoria no volátil (NVS).
   - Filtro de mediana para eliminar picos de ruido del ADC.
   - Histéresis de "tanque vacío" para compensar la sonda mojada.
   - Wi-Fi con credenciales guardadas (portal cautivo sólo si falla o
     si se mantiene presionado BOOT al encender).
   - Páginas web para revisar el sistema desde el navegador, con el mismo
     diseño visual que el portal de los compañeros (archivo paginas_web.h).
   - API JSON para la app Delphi (Windows / Android).
   - MODO REPOSO SEGURO: la CPU trabaja fija a 80 MHz desde el arranque
     y en reposo sólo deja de leer los sensores; el Wi-Fi sigue
     completamente activo para que HTTP siempre pueda despertarlo.
   - No utiliza Light Sleep ni Modem Sleep, evitando perder accesibilidad
     desde el navegador o la app Delphi.
   - ALEXA a través de Sinric Pro (v2.4.0): un dispositivo "Calentador"
     (plantilla personalizada, ver Calentador.h) con temperatura, nivel en
     % y tiempo despierto (despertar/dormir), más un sensor de contacto
     opcional "Nivel bajo" para las rutinas de Alexa.
     Las claves NO van en el código: se capturan en la página /alexa y se
     guardan en la memoria del ESP32 (NVS).
   - Ajuste de temperatura de un punto (v2.3.0): en /calibracion se
     escribe lo que marca un termómetro de referencia y se guarda la
     corrección (offset) en la NVS.

   Páginas web (todas despiertan al ESP32):
     GET /             -> Inicio: información del ESP32 y menú
     GET /monitor      -> Temperatura, nivel, gráfica, log y CSV
     GET /calibracion  -> Calibración de vacío y lleno
     GET /energia      -> Estado de reposo, despertar y dormir
     GET /wifi         -> Estado de la red y cambio de red
     GET /alexa        -> Conexión con Alexa (claves de Sinric Pro)

   Endpoints JSON:
     GET /data                    -> lecturas de sensores en JSON (despierta)
     GET /data?pasivo=1           -> igual, pero NO despierta (puente de Tuya)
     GET /status                  -> estado del equipo en JSON (despierta)
     GET /wake?min=5              -> mantenerlo despierto N minutos
     GET /sleep                   -> dormir inmediatamente
     GET /calibrate?point=empty   -> guarda ADC actual como "vacío"
     GET /calibrate?point=full    -> guarda ADC actual como "lleno"
     GET /calibrate?point=default -> restaura calibración por defecto
     GET /calibrate?point=temp&ref=55.0 -> ajusta la temperatura a 55.0 °C
     GET /calibrate?point=tempreset     -> quita el ajuste de temperatura
     GET  /alexa/status           -> estado de la conexión con Alexa
     POST /alexa/save             -> guarda las claves de Sinric Pro y reinicia
     POST /alexa/clear            -> borra las claves de Sinric Pro y reinicia
     GET /resetwifi               -> borra la red guardada y reinicia
     GET /simular?on=1            -> activa el modo simulación (on=0 lo apaga;
                                     sin "on" solo dice si está activo)

   Librerías (Gestor de bibliotecas del IDE de Arduino):
     - WiFiManager (tzapu) 2.0.x
     - SinricPro (Sinric Pro) 5.x
     - ArduinoJson (Benoit Blanchon) 7.x   <- la pide SinricPro
     - WebSockets (Markus Sattler) 2.4 o mayor  <- la pide SinricPro
   Placa: "ESP32 Dev Module" con el core esp32 de Espressif 3.x.
   Esquema de particiones: "Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)"
   (con Alexa el programa ya no cabe en el esquema por defecto de 1.2 MB).
   Cambiar el esquema NO borra la calibración ni la red guardada.

   Cambios de la v2.4.1 respecto a la v2.4.0:
     - MODO SIMULACIÓN para probar sin sensores (por ejemplo, con un ESP32
       que no tiene la sonda conectada). Se activa con /simular?on=1 y se
       apaga con /simular?on=0; queda guardado en la NVS. Mientras está
       activo, el nivel va de 20 a 80 % y la temperatura de 40 a 50 °C,
       cambiando solos. Todo lo demás (web, app, widget, puente de Tuya y
       Alexa) los trata como lecturas reales. /data y /status agregan
       "simulacion":true|false.

   Cambios de la v2.4.0 respecto a la v2.3.0:
     - Alexa ampliada con un solo dispositivo de Sinric Pro "Calentador":
         * "¿cuál es la temperatura del calentador?" (cada 5 min o si cambia
           1 °C o más)
         * "¿cuál es el nivel del calentador?" (se manda al cambiar 2 % o más)
         * "pon el tiempo despierto del calentador en N" -> despierto N min
           (1 a 60); en 0 -> reposo inmediato. Las rutinas "despierta el
           calentador" (15 min) y "duerme el calentador" usan esta orden.
         * "¿cuál es el tiempo despierto del calentador?" -> minutos que
           le quedan despierto (0 = en reposo).
       La plantilla usa solo 3 capacidades (límite del plan gratuito).
     - Los sensores se revisan cada minuto para Alexa aunque el ESP32 esté
       en reposo (no cuenta como actividad).
     - Alexa ve el estado real: los minutos que le quedan despierto se
       avisan a Sinric Pro cada vez que cambian (también si el ESP32 se
       duerme o despierta por la app o la web).
     - La página /alexa pide el ID del dispositivo "Calentador" en lugar
       del ID del sensor de temperatura.

   Cambios de la v2.3.0 respecto a la v2.2.1:
     - Integración con Alexa por medio de Sinric Pro (temperatura y aviso
       de nivel bajo). Las lecturas para Alexa se toman cada 5 minutos y
       NO cuentan como actividad: el ESP32 sigue entrando en reposo.
     - Ajuste de temperatura de un punto contra un termómetro de referencia.
     - /data agrega temperatureRaw (sin ajuste) y /status agrega tempOffset
       y el estado de Alexa.
     - /data?pasivo=1: lectura que no cuenta como actividad, para que el
       puente de Tuya (segundo ESP32) pueda consultar sin impedir el reposo.

   Cambios de la v2.2.1 respecto a la v2.2.0:
     - Reposo: el ESP32 dejaba de responder a la app y a la web al entrar
       en reposo. La causa era cambiar la CPU de 240 a 80 MHz con
       setCpuFrequencyMhz() con el Wi-Fi encendido. Ahora la CPU se fija a
       80 MHz en setup() antes del Wi-Fi y no se vuelve a cambiar.
     - Sensor de temperatura desconectado: el ADC con atenuación de 11 dB
       se satura cerca de 3.1 V, así que el límite de 3.29 V nunca se
       alcanzaba y se mostraba una temperatura falsa (~ -26 °C). Ahora se
       descarta a partir de 3.0 V o si la temperatura es menor a -10 °C.
     - Reposo automático: después de ~24.8 días encendido (millis() > 2^31)
       el ESP32 dejaba de dormirse solo. La ventana de /wake ahora usa una
       bandera y comparaciones seguras ante el desbordamiento de millis().
     - El SSID se escapa al armar el JSON de /status (comillas o "\" en el
       nombre de la red ya no rompen el JSON).
  =====================================================================
*/

#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_wifi.h>
#include <math.h>
#include "paginas_web.h"

// Alexa (Sinric Pro). Las claves se capturan en la página /alexa.
#include <SinricPro.h>
#include <SinricProContactsensor.h>
#include "Calentador.h"   // dispositivo personalizado de Sinric Pro

#define FW_VERSION "2.4.1"

// =====================================================
// PINES
// =====================================================

const int waterLevelPin  = 34;
const int temperaturePin = 35;
const int bootButtonPin  = 0;     // Botón BOOT de la DevKit

// =====================================================
// CALIBRACION DEL NIVEL (valores por defecto)
// =====================================================

const int DEFAULT_EMPTY_ADC = 3400;
const int DEFAULT_FULL_ADC  = 2449;

int emptyAdc = DEFAULT_EMPTY_ADC;
int fullAdc  = DEFAULT_FULL_ADC;

// Histéresis para la sonda mojada
const float EMPTY_ENTER_PCT = 8.0;
const float EMPTY_EXIT_PCT  = 10.0;

const int LEVEL_SAMPLES = 15;     // muestras para la mediana

// =====================================================
// MODO SIMULACIÓN (v2.4.1): lecturas de prueba sin sensores
// =====================================================

bool simulacion = false;                    // se guarda en la NVS ("simular")
const float SIM_NIVEL_MIN = 20.0, SIM_NIVEL_MAX = 80.0;   // %
const float SIM_TEMP_MIN  = 40.0, SIM_TEMP_MAX  = 50.0;   // °C
const float SIM_PERIODO_NIVEL_S = 600.0;    // un ciclo completo cada 10 min
const float SIM_PERIODO_TEMP_S  = 360.0;    // y cada 6 min

// Valor que oscila suavemente entre minimo y maximo
float valorSimulado(float minimo, float maximo, float periodoS) {
  float t = millis() / 1000.0;
  float onda = (sinf(2.0 * PI * t / periodoS) + 1.0) / 2.0;   // 0..1
  return minimo + (maximo - minimo) * onda;
}

// =====================================================
// ADC
// =====================================================

const int   ADC_MAX_VALUE   = 4095;
const float ADC_MAX_VOLTAGE = 3.3;

// =====================================================
// TERMISTOR NTC
// =====================================================

const float TEMP_FIXED_RESISTOR     = 10000.0;
const float TEMP_NOMINAL_RESISTANCE = 10000.0;
const float TEMP_NOMINAL_KELVIN     = 298.15;
const float TEMP_BETA               = 3950.0;
const int   TEMP_SAMPLES            = 15;

// Detección de sensor desconectado o en corto.
// Con ADC_11db el ESP32 se satura alrededor de 3.1 V, por eso el límite
// superior es 3.0 V (NTC abierta) y no 3.3 V.
const float TEMP_SHORT_VOLTAGE = 0.05;   // NTC en corto
const float TEMP_OPEN_VOLTAGE  = 3.00;   // NTC desconectada
const float TEMP_MIN_VALID_C   = -10.0;  // el agua del calentador no baja de aquí
const float TEMP_MAX_VALID_C   = 120.0;

// Ajuste de un punto contra un termómetro de referencia (se guarda en NVS).
// Se limita a +/-15 °C: una diferencia mayor indica una falla de la sonda o
// del cableado, no algo que deba "corregirse" con software.
const float TEMP_OFFSET_MAX_C = 15.0;
float tempOffset = 0.0;

// =====================================================
// ALEXA (SINRIC PRO)
// =====================================================

// Cada cuánto se revisan los sensores para Alexa (aunque esté en reposo)
// y cada cuánto se manda la temperatura. Sinric Pro acepta como máximo un
// evento de sensor por minuto.
const unsigned long ALEXA_CHECK_MS       = 60UL * 1000UL;        // revisar sensores
const unsigned long ALEXA_TEMP_MS        = 5UL * 60UL * 1000UL;  // temperatura
const unsigned long ALEXA_REFRESH_MS     = 30UL * 60UL * 1000UL; // reenvío completo
const unsigned long ALEXA_FIRST_EVENT_MS = 15UL * 1000UL;        // tras conectarse
const float ALEXA_TEMP_DELTA  = 1.0;   // °C: cambio que se manda antes de los 5 min
const int   ALEXA_LEVEL_DELTA = 2;     // %: cambio de nivel que se manda
const int DEFAULT_LOW_LEVEL_PCT = 25;  // por debajo de esto: "nivel bajo"

String spAppKey;        // APP KEY de la cuenta de Sinric Pro (36 caracteres)
String spAppSecret;     // APP SECRET (73 caracteres)
String spTankId;        // ID del dispositivo "Calentador" (plantilla personalizada)
String spLevelId;       // ID del dispositivo "Contact Sensor" (opcional)
int    spLowLevel = DEFAULT_LOW_LEVEL_PCT;

bool alexaEnabled = false;          // hay claves y SinricPro.begin() se llamó
unsigned long alexaConnectedAt = 0; // millis() de la última conexión
unsigned long alexaLastCheckMs = 0; // última revisión de sensores
unsigned long alexaLastTempMs  = 0; // último envío de temperatura
unsigned long alexaLastFullMs  = 0; // último reenvío completo
unsigned long alexaLastEventMs = 0; // último envío de cualquier dato
bool alexaFirstEventPending = false;
float alexaLastTemp = NAN;          // última temperatura enviada
int   alexaLastLevel = -1;          // último nivel enviado (%), -1 = ninguno
int   alexaLastLevelLow = -1;       // -1 = aún no enviado, 0 = normal, 1 = bajo
int   alexaMinutesReported = -1;    // últimos minutos despierto avisados a Alexa
unsigned long restartAtMs = 0;      // reinicio programado (0 = ninguno)

// =====================================================
// REPOSO
// =====================================================

const unsigned long IDLE_TIMEOUT_MS   = 60UL * 1000UL;  // 1 min sin peticiones
const unsigned long MAX_WAKE_MINUTES  = 60;

enum PowerState { STATE_ACTIVE, STATE_SLEEP };

PowerState powerState = STATE_ACTIVE;
unsigned long lastActivityMs = 0;
unsigned long awakeUntilMs   = 0;     // fin de la ventana forzada por /wake
bool wakeWindowActive = false;        // true mientras la ventana de /wake está vigente
bool sleepRequested = false;          // /sleep pendiente de aplicar
// El Wi-Fi permanece activo incluso durante el reposo.


// =====================================================
// WIFI, SERVIDOR Y MEMORIA
// =====================================================

WebServer server(80);
WiFiManager wm;
Preferences prefs;

const char* AP_NAME     = "SolarTank-Config";
const char* AP_PASSWORD = "12345678";
const char* MDNS_NAME   = "Calentador";

bool tankEmpty = true;   // estado de la histéresis

// =====================================================
// UTILIDADES
// =====================================================

void sortInts(int* a, int n) {
  for (int i = 1; i < n; i++) {
    int key = a[i];
    int j = i - 1;
    while (j >= 0 && a[j] > key) {
      a[j + 1] = a[j];
      j--;
    }
    a[j + 1] = key;
  }
}

// =====================================================
// LECTURA DEL NIVEL DE AGUA (mediana)
// =====================================================

int readWaterLevelADC() {
  if (simulacion) {
    // ADC que corresponde al nivel simulado con la calibración actual
    float pct = valorSimulado(SIM_NIVEL_MIN, SIM_NIVEL_MAX, SIM_PERIODO_NIVEL_S);
    return (int)lroundf(emptyAdc - (emptyAdc - fullAdc) * pct / 100.0);
  }
  int s[LEVEL_SAMPLES];
  for (int i = 0; i < LEVEL_SAMPLES; i++) {
    s[i] = analogRead(waterLevelPin);
    delay(3);
  }
  sortInts(s, LEVEL_SAMPLES);
  return s[LEVEL_SAMPLES / 2];
}

float adcToVoltage(int adcValue) {
  return adcValue * (ADC_MAX_VOLTAGE / ADC_MAX_VALUE);
}

// Porcentaje sin filtrar (0-100)
float rawLevelPercent(int adcValue) {
  float den = (float)(emptyAdc - fullAdc);
  if (den == 0) return NAN;

  float level = ((float)(emptyAdc - adcValue) / den) * 100.0;
  if (level < 0)   level = 0;
  if (level > 100) level = 100;
  return level;
}

// Porcentaje con histéresis de vacío (compensa sonda mojada)
float filteredLevelPercent(float raw) {
  if (isnan(raw)) return NAN;

  if (tankEmpty) {
    if (raw > EMPTY_EXIT_PCT) tankEmpty = false;
  } else {
    if (raw < EMPTY_ENTER_PCT) tankEmpty = true;
  }
  return tankEmpty ? 0.0 : raw;
}

// =====================================================
// LECTURA DE TEMPERATURA NTC (mediana)
// Circuito: 3V3 -- 10k -- GPIO35 -- NTC -- GND
// =====================================================

// Temperatura tal como la mide la sonda (sin ajuste)
float readWaterTemperatureRaw() {
  if (simulacion) return valorSimulado(SIM_TEMP_MIN, SIM_TEMP_MAX, SIM_PERIODO_TEMP_S);
  int mv[TEMP_SAMPLES];
  for (int i = 0; i < TEMP_SAMPLES; i++) {
    mv[i] = analogReadMilliVolts(temperaturePin);
    delay(3);
  }
  sortInts(mv, TEMP_SAMPLES);

  float voltage = mv[TEMP_SAMPLES / 2] / 1000.0;

  if (voltage <= TEMP_SHORT_VOLTAGE || voltage >= TEMP_OPEN_VOLTAGE) return NAN;

  float resistance = TEMP_FIXED_RESISTOR * voltage / (ADC_MAX_VOLTAGE - voltage);
  if (resistance <= 0) return NAN;

  float inverseKelvin =
      (1.0 / TEMP_NOMINAL_KELVIN) +
      log(resistance / TEMP_NOMINAL_RESISTANCE) / TEMP_BETA;

  if (inverseKelvin <= 0) return NAN;

  float celsius = (1.0 / inverseKelvin) - 273.15;
  if (celsius < TEMP_MIN_VALID_C || celsius > TEMP_MAX_VALID_C) return NAN;
  return celsius;
}

// Temperatura con el ajuste de un punto aplicado
float applyTempOffset(float raw) {
  return isnan(raw) ? NAN : raw + tempOffset;
}

float readWaterTemperature() {
  return applyTempOffset(readWaterTemperatureRaw());
}

// =====================================================
// GESTIÓN DE ENERGÍA
// =====================================================

// IMPORTANTE:
// No usamos Light Sleep ni Modem Sleep, y tampoco cambiamos la frecuencia
// de la CPU con el Wi-Fi encendido: setCpuFrequencyMhz() cambia el reloj
// "a mano" (este core no tiene activado el administrador de energía de
// ESP-IDF, CONFIG_PM_ENABLE) y el Wi-Fi no se entera del cambio. En la
// v2.2.0 eso dejaba al ESP32 sin responder después de entrar en reposo.
//
// Por eso la CPU se fija UNA sola vez en setup(), antes de iniciar el
// Wi-Fi, y el reposo sólo deja de leer los sensores.

const uint32_t CPU_FREQ_MHZ = 80;   // 80, 160 o 240 (80 = menor consumo)

void enterActive() {
  // Mantener la radio Wi-Fi siempre disponible.
  esp_wifi_set_ps(WIFI_PS_NONE);

  powerState = STATE_ACTIVE;
  Serial.println("[ENERGIA] ACTIVO (lee sensores, Wi-Fi siempre activo)");
}

void enterSleep() {
  // No apagar ni poner en ahorro la radio Wi-Fi.
  esp_wifi_set_ps(WIFI_PS_NONE);

  // Reposo: el loop y el servidor HTTP siguen funcionando igual;
  // simplemente no se leen los sensores hasta la siguiente petición.
  powerState = STATE_SLEEP;
  Serial.println("[ENERGIA] REPOSO (sin lecturas, Wi-Fi activo)");
}

// Se llama en cada petición recibida (excepto /sleep).
void registerActivity() {
  lastActivityMs = millis();

  if (powerState == STATE_SLEEP) {
    Serial.println("[ENERGIA] Peticion HTTP recibida -> despertando");
    enterActive();
  }
}

// ¿Sigue vigente la ventana de /wake? Las restas de unsigned long son
// seguras aunque millis() se desborde (cada ~49.7 días).
bool wakeWindowOpen(unsigned long now) {
  if (!wakeWindowActive) return false;
  if ((long)(awakeUntilMs - now) <= 0) {
    wakeWindowActive = false;
    return false;
  }
  return true;
}

unsigned long awakeRemainingSeconds() {
  if (powerState == STATE_SLEEP) return 0;

  unsigned long now = millis();
  unsigned long idleElapsed = now - lastActivityMs;
  unsigned long remaining =
      (idleElapsed < IDLE_TIMEOUT_MS) ? IDLE_TIMEOUT_MS - idleElapsed : 0;

  if (wakeWindowOpen(now)) {
    unsigned long wakeRemaining = awakeUntilMs - now;
    if (wakeRemaining > remaining) remaining = wakeRemaining;
  }
  return remaining / 1000UL;
}

const char* stateName() {
  return powerState == STATE_ACTIVE ? "activo" : "reposo";
}

// =====================================================
// RESPUESTAS HTTP (JSON)
// =====================================================

void sendJson(int code, const String& json) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(code, "application/json", json);
}

String jsonFloat(float v, int decimals) {
  return isnan(v) ? String("null") : String(v, decimals);
}

// Escapa un texto para meterlo entre comillas en un JSON
String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if ((unsigned char)c < 0x20) {
      char buf[7];
      snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
      out += buf;
    }
    else out += c;
  }
  return out;
}

// Nombre mDNS en minúsculas, por ejemplo "calentador.local"
String mdnsHost() {
  String h = String(MDNS_NAME);
  h.toLowerCase();
  return h + ".local";
}

void handleData() {
  // /data?pasivo=1 lee los sensores SIN contar como actividad: lo usa el
  // puente de Tuya para consultar periódicamente sin impedir el reposo.
  if (!server.hasArg("pasivo")) registerActivity();

  int adc = readWaterLevelADC();
  float voltage = adcToVoltage(adc);
  float raw = rawLevelPercent(adc);
  float level = filteredLevelPercent(raw);
  float tempRaw = readWaterTemperatureRaw();
  float temp = applyTempOffset(tempRaw);

  String json = "{";
  json += "\"adc\":" + String(adc) + ",";
  json += "\"voltage\":" + String(voltage, 4) + ",";
  json += "\"level\":" + jsonFloat(level, 2) + ",";
  json += "\"levelRaw\":" + jsonFloat(raw, 2) + ",";
  json += "\"temperatureC\":" + jsonFloat(temp, 2) + ",";
  json += "\"temperatureRaw\":" + jsonFloat(tempRaw, 2) + ",";
  json += "\"state\":\"" + String(stateName()) + "\",";
  json += "\"awakeRemaining\":" + String(awakeRemainingSeconds()) + ",";
  json += "\"simulacion\":" + String(simulacion ? "true" : "false") + ",";
  json += "\"uptime\":" + String(millis() / 1000UL);
  json += "}";

  sendJson(200, json);
}

void handleStatus() {
  registerActivity();

  String json = "{";
  json += "\"fw\":\"" FW_VERSION "\",";
  json += "\"state\":\"" + String(stateName()) + "\",";
  json += "\"sleepMode\":\"cpu_fija_wifi_on\",";
  json += "\"cpuMhz\":" + String(getCpuFrequencyMhz()) + ",";
  json += "\"awakeRemaining\":" + String(awakeRemainingSeconds()) + ",";
  json += "\"idleTimeout\":" + String(IDLE_TIMEOUT_MS / 1000UL) + ",";
  json += "\"ssid\":\"" + jsonEscape(WiFi.SSID()) + "\",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"mac\":\"" + WiFi.macAddress() + "\",";
  json += "\"gateway\":\"" + WiFi.gatewayIP().toString() + "\",";
  json += "\"subnet\":\"" + WiFi.subnetMask().toString() + "\",";
  json += "\"mdns\":\"" + mdnsHost() + "\",";
  json += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"emptyAdc\":" + String(emptyAdc) + ",";
  json += "\"fullAdc\":" + String(fullAdc) + ",";
  json += "\"tempOffset\":" + String(tempOffset, 2) + ",";
  json += "\"alexaConfigured\":" + String(alexaEnabled ? "true" : "false") + ",";
  json += "\"alexaConnected\":" + String(alexaEnabled && SinricPro.isConnected() ? "true" : "false") + ",";
  json += "\"simulacion\":" + String(simulacion ? "true" : "false") + ",";
  json += "\"uptime\":" + String(millis() / 1000UL);
  json += "}";

  sendJson(200, json);
}

// GET /simular?on=1 | ?on=0 | (sin argumento: solo consulta)
void handleSimular() {
  registerActivity();
  if (server.hasArg("on")) {
    simulacion = server.arg("on") == "1";
    prefs.putBool("simular", simulacion);
    tankEmpty = !simulacion;   // que el nivel simulado se vea de inmediato
    Serial.printf("Modo simulacion: %s\n", simulacion ? "ACTIVO" : "apagado");
  }
  sendJson(200, String("{\"ok\":true,\"simulacion\":") +
                (simulacion ? "true" : "false") + "}");
}

void handleWake() {
  registerActivity();

  long minutes = 5;
  if (server.hasArg("min")) minutes = server.arg("min").toInt();
  if (minutes < 1) minutes = 1;
  if (minutes > (long)MAX_WAKE_MINUTES) minutes = MAX_WAKE_MINUTES;

  wakeForMinutes(minutes);

  sendJson(200, "{\"ok\":true,\"state\":\"activo\",\"awakeMinutes\":" +
                String(minutes) + "}");
}

void handleSleep() {
  requestSleep();          // se aplica en loop(), después de responder
  sendJson(200, "{\"ok\":true,\"state\":\"reposo\"}");
}

void handleCalibrate() {
  registerActivity();

  String point = server.arg("point");

  // ----- Ajuste de temperatura (no toca la calibración del nivel) -----
  if (point == "temp" || point == "tempreset") {
    float raw = readWaterTemperatureRaw();
    if (point == "tempreset") {
      tempOffset = 0.0;
    } else {
      if (isnan(raw)) {
        sendJson(400, "{\"ok\":false,\"error\":\"La sonda de temperatura no da una lectura valida\"}");
        return;
      }
      float ref = server.arg("ref").toFloat();
      if (!server.hasArg("ref") || ref < 0.0 || ref > 100.0) {
        sendJson(400, "{\"ok\":false,\"error\":\"Escribe la temperatura del termometro (0 a 100 C)\"}");
        return;
      }
      float off = ref - raw;
      if (fabsf(off) > TEMP_OFFSET_MAX_C) {
        sendJson(400, "{\"ok\":false,\"error\":\"La diferencia es mayor a 15 C: revisa la sonda y el cableado antes de ajustar\"}");
        return;
      }
      tempOffset = off;
    }
    prefs.putFloat("tempOffset", tempOffset);
    sendJson(200, "{\"ok\":true,\"tempOffset\":" + String(tempOffset, 2) +
                  ",\"temperatureRaw\":" + jsonFloat(raw, 2) +
                  ",\"temperatureC\":" + jsonFloat(applyTempOffset(raw), 2) + "}");
    return;
  }

  int adc = readWaterLevelADC();

  if (point == "empty") {
    if (adc <= fullAdc + 200) {
      sendJson(400, "{\"ok\":false,\"error\":\"El valor de vacio debe ser mayor que el de lleno\"}");
      return;
    }
    emptyAdc = adc;
    prefs.putInt("emptyAdc", emptyAdc);
    tankEmpty = true;
  } else if (point == "full") {
    if (adc >= emptyAdc - 200) {
      sendJson(400, "{\"ok\":false,\"error\":\"El valor de lleno debe ser menor que el de vacio\"}");
      return;
    }
    fullAdc = adc;
    prefs.putInt("fullAdc", fullAdc);
  } else if (point == "default") {
    emptyAdc = DEFAULT_EMPTY_ADC;
    fullAdc = DEFAULT_FULL_ADC;
    prefs.putInt("emptyAdc", emptyAdc);
    prefs.putInt("fullAdc", fullAdc);
  } else {
    sendJson(400, "{\"ok\":false,\"error\":\"Use point=empty, full, default, temp o tempreset\"}");
    return;
  }

  sendJson(200, "{\"ok\":true,\"emptyAdc\":" + String(emptyAdc) +
                ",\"fullAdc\":" + String(fullAdc) + "}");
}

void handleResetWifi() {
  sendJson(200, "{\"ok\":true,\"msg\":\"Red borrada. Reiniciando en modo configuracion.\"}");
  delay(500);
  wm.resetSettings();
  ESP.restart();
}

// =====================================================
// ALEXA (SINRIC PRO)
// =====================================================
//
// Sinric Pro es el puente entre Alexa y el ESP32: el ESP32 abre una
// conexión segura (WebSocket) hacia ws.sinric.pro y por ahí manda las
// lecturas y recibe las órdenes. No hay que abrir puertos en el router.
//
//  - Dispositivo "Calentador" (plantilla personalizada, ver Calentador.h):
//    temperatura, nivel en % y tiempo despierto (despertar/dormir).
//  - Dispositivo "Nivel bajo" (opcional, Contact Sensor):
//    Cerrado = nivel normal; Abierto = nivel bajo (menor a spLowLevel %).
//    Sirve para la rutina de Alexa que anuncia el nivel bajo.
//
// Alexa contesta con el último dato que recibió Sinric Pro, por eso los
// sensores se revisan cada minuto aunque el ESP32 esté en reposo. Esas
// lecturas NO llaman a registerActivity(): el ESP32 sigue en reposo.

// Despierta el ESP32 durante N minutos (Alexa o /wake).
void wakeForMinutes(long minutes) {
  if (minutes < 1) minutes = 1;
  if (minutes > (long)MAX_WAKE_MINUTES) minutes = MAX_WAKE_MINUTES;
  lastActivityMs = millis();
  awakeUntilMs = millis() + (unsigned long)minutes * 60000UL;
  wakeWindowActive = true;
  sleepRequested = false;
  if (powerState == STATE_SLEEP) enterActive();
  Serial.printf("[ENERGIA] Despierto %ld minutos\n", minutes);
}

// Pide dormir; se aplica en loop().
void requestSleep() {
  wakeWindowActive = false;
  sleepRequested = true;
}

// Minutos que le quedan despierto (0 = en reposo), redondeados hacia arriba.
int minutosDespierto() {
  if (powerState != STATE_ACTIVE) return 0;
  return (int)((awakeRemainingSeconds() + 59UL) / 60UL);
}

// "Alexa, pon el tiempo despierto del calentador en 30" (0 = dormir)
bool alexaOnRangeValue(const String &deviceId, const String &instance, int &value) {
  if (instance != RANGO_TIEMPO) return false;   // el nivel solo se consulta
  if (value <= 0) {
    requestSleep();
    value = 0;
    Serial.println("[ALEXA] Tiempo despierto 0 -> reposo");
  } else {
    if (value > (int)MAX_WAKE_MINUTES) value = MAX_WAKE_MINUTES;
    wakeForMinutes(value);
    Serial.printf("[ALEXA] Tiempo despierto -> %d minutos\n", value);
  }
  alexaMinutesReported = value;   // Alexa ya conoce este valor
  return true;
}

// "Alexa, sube / baja el tiempo despierto del calentador"
bool alexaOnAdjustRangeValue(const String &deviceId, const String &instance, int &delta) {
  if (instance != RANGO_TIEMPO) return false;
  long nuevo = (long)minutosDespierto() + delta;
  if (nuevo <= 0) { requestSleep(); nuevo = 0; }
  else {
    if (nuevo > (long)MAX_WAKE_MINUTES) nuevo = MAX_WAKE_MINUTES;
    wakeForMinutes(nuevo);
  }
  delta = (int)nuevo;   // se devuelve el valor absoluto
  alexaMinutesReported = (int)nuevo;
  return true;
}

// Avisa a Alexa los minutos que le quedan despierto cada vez que cambian
// (cuenta regresiva, reposo, o despertar por la app o la web).
void alexaSyncAwakeTime() {
  if (!spTankId.length() || !SinricPro.isConnected()) return;
  if (sleepRequested) return;                 // se avisará ya dormido
  int minutos = minutosDespierto();
  if (minutos == alexaMinutesReported) return;
  Calentador &cal = SinricPro[spTankId];
  if (cal.sendRangeValueEvent(RANGO_TIEMPO, minutos)) {
    alexaMinutesReported = minutos;
    Serial.printf("[ALEXA] Tiempo despierto avisado: %d min\n", minutos);
  }
}

void alexaSendReadings(bool force) {
  if (!alexaEnabled || !SinricPro.isConnected()) return;
  unsigned long now = millis();
  alexaLastCheckMs = now;
  if (now - alexaLastFullMs >= ALEXA_REFRESH_MS) force = true;
  if (force) alexaLastFullMs = now;

  int adc = readWaterLevelADC();
  float level = filteredLevelPercent(rawLevelPercent(adc));
  int lvl = isnan(level) ? -1 : (int)lroundf(level);

  if (spTankId.length()) {
    Calentador &cal = SinricPro[spTankId];

    // Temperatura: cada 5 minutos, o antes si cambió 1 °C o más
    float t = readWaterTemperature();
    if (!isnan(t)) {
      bool cambio = isnan(alexaLastTemp) || fabsf(t - alexaLastTemp) >= ALEXA_TEMP_DELTA;
      if (force || cambio || now - alexaLastTempMs >= ALEXA_TEMP_MS) {
        if (cal.sendTemperatureEvent(t)) {   // sin humedad
          alexaLastTemp = t;
          alexaLastTempMs = now;
          alexaLastEventMs = now;
          Serial.printf("[ALEXA] Temperatura enviada: %.1f C\n", t);
        }
      }
    }

    // Nivel (%): cuando cambia 2 % o más
    if (lvl >= 0 && (force || alexaLastLevel < 0 || abs(lvl - alexaLastLevel) >= ALEXA_LEVEL_DELTA)) {
      if (cal.sendRangeValueEvent(RANGO_NIVEL, lvl)) {
        alexaLastLevel = lvl;
        alexaLastEventMs = now;
        Serial.printf("[ALEXA] Nivel enviado: %d %%\n", lvl);
      }
    }
  }

  // Nivel bajo: sensor de contacto (rutina de Alexa) + notificación
  if (lvl >= 0) {
    int low = lvl < spLowLevel ? 1 : 0;
    if (force || low != alexaLastLevelLow) {
      bool ok = true;
      if (spLevelId.length()) {
        SinricProContactsensor &contact = SinricPro[spLevelId];
        // detected = true -> "cerrado" (nivel normal)
        ok = contact.sendContactEvent(low == 0);
      }
      if (ok) {
        alexaLastLevelLow = low;
        alexaLastEventMs = now;
        Serial.printf("[ALEXA] Nivel %d %% -> %s\n", lvl, low ? "BAJO" : "normal");
      }
    }
  }
}

void alexaHandle() {
  if (!alexaEnabled) return;
  SinricPro.handle();
  if (!SinricPro.isConnected()) return;

  unsigned long now = millis();
  if (alexaFirstEventPending) {
    if (now - alexaConnectedAt >= ALEXA_FIRST_EVENT_MS) {
      alexaFirstEventPending = false;
      alexaSendReadings(true);
    }
  } else if (now - alexaLastCheckMs >= ALEXA_CHECK_MS) {
    alexaSendReadings(false);
  }
  alexaSyncAwakeTime();
}

// Lee un texto de la NVS sin llenar el Monitor serie de avisos si la
// clave todavía no existe (primer arranque o sin Alexa).
String prefString(const char* key) {
  return prefs.isKey(key) ? prefs.getString(key, "") : String("");
}

void setupAlexa() {
  spAppKey    = prefString("spAppKey");
  spAppSecret = prefString("spSecret");
  spTankId    = prefString("spTankId");
  spLevelId   = prefString("spLevelId");
  spLowLevel  = prefs.isKey("spLowLevel") ? prefs.getInt("spLowLevel", DEFAULT_LOW_LEVEL_PCT)
                                          : DEFAULT_LOW_LEVEL_PCT;

  if (spAppKey.length() != 36 || spAppSecret.length() != 73 ||
      (spTankId.length() == 0 && spLevelId.length() == 0)) {
    Serial.println("[ALEXA] Sin claves de Sinric Pro: configuralas en /alexa");
    return;
  }

  // Crear los dispositivos en la librería antes de begin()
  if (spTankId.length()) {
    Calentador &cal = SinricPro[spTankId];
    cal.onRangeValue(RANGO_TIEMPO, alexaOnRangeValue);
    cal.onAdjustRangeValue(RANGO_TIEMPO, alexaOnAdjustRangeValue);
  }
  if (spLevelId.length()) { SinricProContactsensor &c = SinricPro[spLevelId]; (void)c; }

  SinricPro.onConnected([]() {
    Serial.println("[ALEXA] Conectado a Sinric Pro (Alexa lista)");
    alexaConnectedAt = millis();
    alexaFirstEventPending = true;
    alexaMinutesReported = -1;   // volver a avisar el tiempo despierto
  });
  SinricPro.onDisconnected([]() {
    Serial.println("[ALEXA] Desconectado de Sinric Pro");
  });

  SinricPro.begin(spAppKey, spAppSecret);
  alexaEnabled = true;
  Serial.println("[ALEXA] Conectando con Sinric Pro...");
}

// Muestra solo el inicio de una clave, nunca completa
String maskKey(const String& k) {
  if (k.length() < 8) return "";
  return k.substring(0, 8) + "...";
}

void handleAlexaStatus() {
  registerActivity();
  String json = "{";
  json += "\"configured\":" + String(alexaEnabled ? "true" : "false") + ",";
  json += "\"connected\":" + String(alexaEnabled && SinricPro.isConnected() ? "true" : "false") + ",";
  json += "\"appKey\":\"" + jsonEscape(maskKey(spAppKey)) + "\",";
  json += "\"hasSecret\":" + String(spAppSecret.length() == 73 ? "true" : "false") + ",";
  json += "\"tankId\":\"" + jsonEscape(spTankId) + "\",";
  json += "\"levelId\":\"" + jsonEscape(spLevelId) + "\",";
  json += "\"lowLevel\":" + String(spLowLevel) + ",";
  json += "\"lastTemp\":" + jsonFloat(alexaLastTemp, 1) + ",";
  json += "\"levelLow\":" + String(alexaLastLevelLow) + ",";
  json += "\"lastLevel\":" + String(alexaLastLevel) + ",";
  json += "\"lastEventAgo\":" + String(alexaLastEventMs ? (millis() - alexaLastEventMs) / 1000UL : 0);
  json += "}";
  sendJson(200, json);
}

bool soloHexadecimal(const String& s) {
  for (size_t i = 0; i < s.length(); i++) if (!isxdigit((unsigned char)s[i])) return false;
  return true;
}

void handleAlexaSave() {
  registerActivity();
  String key    = server.arg("appKey");    key.trim();
  String secret = server.arg("appSecret"); secret.trim();
  String tankId = server.arg("tankId");    tankId.trim();
  String lvlId  = server.arg("levelId");   lvlId.trim();
  int low = server.hasArg("lowLevel") ? server.arg("lowLevel").toInt() : spLowLevel;

  // Campos vacíos = conservar lo que ya estaba guardado
  if (key.length() == 0)    key = spAppKey;
  if (secret.length() == 0) secret = spAppSecret;

  String error;
  if (key.length() != 36 || key.charAt(8) != '-' || key.charAt(23) != '-')
    error = "El APP KEY debe tener 36 caracteres (formato xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx)";
  else if (secret.length() != 73 || secret.charAt(36) != '-')
    error = "El APP SECRET debe tener 73 caracteres";
  else if (tankId.length() == 0 && lvlId.length() == 0)
    error = "Escribe al menos el ID del dispositivo Calentador";
  else if ((tankId.length() && (tankId.length() != 24 || !soloHexadecimal(tankId))) ||
           (lvlId.length()  && (lvlId.length()  != 24 || !soloHexadecimal(lvlId))))
    error = "Los ID de dispositivo tienen 24 caracteres (0-9, a-f)";
  else if (low < 5 || low > 95)
    error = "El nivel bajo debe estar entre 5 y 95 %";

  if (error.length()) {
    sendJson(400, "{\"ok\":false,\"error\":\"" + jsonEscape(error) + "\"}");
    return;
  }

  prefs.putString("spAppKey", key);
  prefs.putString("spSecret", secret);
  prefs.putString("spTankId", tankId);
  if (prefs.isKey("spTempId")) prefs.remove("spTempId");   // clave de la v2.3.0
  prefs.putString("spLevelId", lvlId);
  prefs.putInt("spLowLevel", low);

  sendJson(200, "{\"ok\":true,\"msg\":\"Claves guardadas. El ESP32 se reinicia para conectarse con Alexa.\"}");
  restartAtMs = millis() + 1500;   // reiniciar después de responder
}

void handleAlexaClear() {
  registerActivity();
  prefs.remove("spAppKey");
  prefs.remove("spSecret");
  prefs.remove("spTankId");
  if (prefs.isKey("spTempId")) prefs.remove("spTempId");
  prefs.remove("spLevelId");
  prefs.remove("spLowLevel");
  sendJson(200, "{\"ok\":true,\"msg\":\"Claves borradas. El ESP32 se reinicia sin Alexa.\"}");
  restartAtMs = millis() + 1500;
}

// =====================================================
// PÁGINAS WEB (el HTML está en paginas_web.h)
// =====================================================

// Arma la página: encabezado + estilos + JS común + título + menú + contenido
void enviarPagina(const char* titulo, const char* encabezado, const char* cuerpo) {
  registerActivity();

  String html;
  html.reserve(strlen(WEB_CSS) + strlen(WEB_MENU) + strlen(WEB_JS_COMUN) +
               strlen(cuerpo) + 400);

  html += F("<!DOCTYPE html><html lang='es'><head><meta charset='UTF-8'>"
            "<meta name='viewport' content='width=device-width,initial-scale=1'><title>");
  html += titulo;
  html += F("</title>");
  html += WEB_CSS;
  html += WEB_JS_COMUN;
  html += F("</head><body><h1>");
  html += encabezado;
  html += F("</h1>");
  html += WEB_MENU;
  html += cuerpo;
  html += F("</body></html>");

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", html);
}

void handlePaginaInicio() {
  enviarPagina("Calentador solar", "ESP32 - Monitor del Calentador Solar", WEB_INICIO);
}

void handlePaginaMonitor() {
  enviarPagina("Monitor", "Temperatura y Nivel de Agua", WEB_MONITOR);
}

void handlePaginaCalibracion() {
  enviarPagina("Calibración", "Calibración de la Sonda", WEB_CALIBRACION);
}

void handlePaginaEnergia() {
  enviarPagina("Energía", "Energía y Modo de Reposo", WEB_ENERGIA);
}

void handlePaginaWifi() {
  enviarPagina("Configuración WiFi", "Configuración WiFi", WEB_WIFI);
}

void handlePaginaAlexa() {
  enviarPagina("Alexa", "Conexión con Alexa", WEB_ALEXA);
}

void handleNotFound() {
  registerActivity();
  sendJson(404, "{\"ok\":false,\"error\":\"Ruta no encontrada\"}");
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  // La frecuencia de la CPU se fija aquí, ANTES de iniciar el Wi-Fi,
  // y ya no se cambia (ver GESTIÓN DE ENERGÍA).
  setCpuFrequencyMhz(CPU_FREQ_MHZ);

  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("==================================");
  Serial.println(" Monitor del calentador solar v" FW_VERSION);
  Serial.println("==================================");

  // ADC
  analogReadResolution(12);
  analogSetPinAttenuation(waterLevelPin, ADC_11db);
  analogSetPinAttenuation(temperaturePin, ADC_11db);
  pinMode(waterLevelPin, INPUT);
  pinMode(temperaturePin, INPUT);
  pinMode(bootButtonPin, INPUT_PULLUP);

  // Calibración guardada
  prefs.begin("calentador", false);
  emptyAdc = prefs.getInt("emptyAdc", DEFAULT_EMPTY_ADC);
  fullAdc  = prefs.getInt("fullAdc", DEFAULT_FULL_ADC);
  tempOffset = prefs.isKey("tempOffset") ? prefs.getFloat("tempOffset", 0.0) : 0.0;
  if (isnan(tempOffset) || fabsf(tempOffset) > TEMP_OFFSET_MAX_C) tempOffset = 0.0;
  Serial.printf("Calibracion: vacio=%d lleno=%d ajusteTemp=%.2f C\n", emptyAdc, fullAdc, tempOffset);
  simulacion = prefs.getBool("simular", false);
  if (simulacion) Serial.println("*** MODO SIMULACION ACTIVO: lecturas de prueba (apagar con /simular?on=0) ***");

  // ---------------- Wi-Fi ----------------
  WiFi.mode(WIFI_STA);
  wm.setConfigPortalTimeout(180);   // 3 min para configurar
  wm.setConnectTimeout(20);

  bool connected;

  if (digitalRead(bootButtonPin) == LOW) {
    Serial.println("BOOT presionado: abriendo portal de configuracion.");
    connected = wm.startConfigPortal(AP_NAME, AP_PASSWORD);
  } else {
    Serial.println("Conectando a la red guardada...");
    Serial.printf("Si no hay red guardada, conectate a %s (pass %s) y abre http://192.168.4.1\n",
                  AP_NAME, AP_PASSWORD);
    connected = wm.autoConnect(AP_NAME, AP_PASSWORD);
  }

  if (!connected) {
    Serial.println("No se pudo conectar. Reiniciando...");
    delay(1000);
    ESP.restart();
  }

  WiFi.setAutoReconnect(true);

  Serial.print("Red: ");
  Serial.println(WiFi.SSID());
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin(MDNS_NAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS: http://" + mdnsHost());
  }

  // ---------------- Rutas ----------------
  // Páginas web
  server.on("/", handlePaginaInicio);
  server.on("/monitor", handlePaginaMonitor);
  server.on("/calibracion", handlePaginaCalibracion);
  server.on("/energia", handlePaginaEnergia);
  server.on("/wifi", handlePaginaWifi);
  server.on("/alexa", HTTP_GET, handlePaginaAlexa);
  // API JSON (app Delphi y páginas web)
  server.on("/data", handleData);
  server.on("/status", handleStatus);
  server.on("/wake", handleWake);
  server.on("/sleep", handleSleep);
  server.on("/calibrate", handleCalibrate);
  server.on("/resetwifi", handleResetWifi);
  server.on("/simular", handleSimular);
  server.on("/alexa/status", HTTP_GET, handleAlexaStatus);
  server.on("/alexa/save", HTTP_POST, handleAlexaSave);
  server.on("/alexa/clear", HTTP_POST, handleAlexaClear);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Servidor iniciado: abre http://" + WiFi.localIP().toString() + " o http://" + mdnsHost());

  // Estrategia estable: Wi-Fi siempre activo; solo baja la CPU en reposo.
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  Serial.printf("Ahorro seguro: CPU fija a %u MHz, Wi-Fi siempre activo.\n",
                (unsigned)getCpuFrequencyMhz());

  // Alexa (solo si ya hay claves guardadas en /alexa)
  setupAlexa();

  lastActivityMs = millis();
  enterActive();
}

// =====================================================
// LOOP
// =====================================================

void loop() {
  // Debe ejecutarse continuamente para aceptar conexiones HTTP incluso
  // cuando el equipo está en reposo.
  server.handleClient();

  // Alexa: mantiene la conexión con Sinric Pro y manda las lecturas.
  // No cuenta como actividad, así que no impide el reposo.
  alexaHandle();

  unsigned long now = millis();

  // Reinicio pedido desde /alexa (se deja tiempo para enviar la respuesta)
  if (restartAtMs && (long)(now - restartAtMs) >= 0) {
    Serial.println("Reiniciando para aplicar la configuracion de Alexa...");
    delay(100);
    ESP.restart();
  }

  if (powerState == STATE_ACTIVE) {
    bool idle = (now - lastActivityMs) > IDLE_TIMEOUT_MS;
    bool windowOver = !wakeWindowOpen(now);

    if (sleepRequested || (idle && windowOver)) {
      sleepRequested = false;
      enterSleep();
    }
  } else {
    // Si llega una petición, server.handleClient() la atenderá y
    // registerActivity() cambiará el estado a ACTIVO.
    sleepRequested = false;
  }

  // Pausa corta para no bloquear la atención de solicitudes HTTP.
  delay(2);
}