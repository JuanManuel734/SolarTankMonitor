/*
  =====================================================================
   Puente Tuya - Monitor del calentador solar
  =====================================================================
   Segundo ESP32 que publica en la app Tuya Smart / Smart Life las
   lecturas del ESP32 del calentador (firmware 2.3.0 o mayor).

   Cómo funciona:
     - Este ESP32 se vincula con la app Smart Life (TuyaOpen), que le da
       la red Wi-Fi de la casa.
     - Cada CONSULTA_SEGUNDOS pide  http://<IP del calentador>/data?pasivo=1
       (la consulta "pasiva" no impide que el calentador entre en reposo).
       IMPORTANTE: Tuya Open no resuelve nombres .local (mDNS), por eso
       CALENTADOR_HOST debe ser la IP fija del calentador. El puerto
       siempre es 80 (este HTTPClient ignora el puerto escrito en la URL).
     - Publica la temperatura, el nivel y el aviso de nivel bajo como
       funciones (DP) del producto de Tuya. El nivel se publica dos veces:
       en el DP 101 (nivel) y en el DP 2 (humidity_value), que es el que el
       panel de Smart Life muestra como "Humedad actual".

   Placa: paquete "Tuya Open" para el IDE de Arduino, placa "ESP32".
   URL del gestor de tarjetas:
     https://github.com/tuya/arduino-tuyaopen/releases/download/global/package_tuya_open_index.json

   Configuración: copia config_tuya.ejemplo.h como config_tuya.h y
   escribe la licencia (UUID y AuthKey) y la IP del calentador.

   Botón BOOT (GPIO0) presionado 3 s: desvincula el dispositivo de la app
   para volver a emparejarlo. LED azul (GPIO2): parpadea mientras espera
   el emparejamiento y queda encendido cuando está conectado a Tuya.
  =====================================================================
*/

#if __has_include("config_tuya.h")
  #include "config_tuya.h"
#else
  #error "Falta config_tuya.h: copia config_tuya.ejemplo.h como config_tuya.h y llénalo"
#endif

#include "TuyaIoT.h"
#include <Log.h>
#include <HTTPClient.h>
#include <stdarg.h>

// Si config_tuya.h es de una versión anterior y no trae DPID_NIVEL_PANEL,
// no se publica la copia del nivel en el DP 2.
#ifndef DPID_NIVEL_PANEL
#define DPID_NIVEL_PANEL 0
#endif

#define LED_PIN    2      // LED azul de la DevKit v1
#define BOTON_PIN  0      // botón BOOT
#define PULSACION_LARGA_MS 3000UL

volatile bool tuyaConectado = false;
volatile bool emparejando   = false;
unsigned long ultimaConsulta = 0;
int fallasSeguidas = 0;

// Últimos valores publicados (para mandar solo cambios, más un refresco)
int  ultTemp = -10000, ultNivel = -1, ultBajo = -1;
unsigned long ultRefrescoMs = 0;
const unsigned long REFRESCO_MS = 30UL * 60UL * 1000UL;  // reenviar todo cada 30 min

void eventoTuya(tuya_event_msg_t *event);

// Serial.printf no existe en este core: se arma el texto y se imprime
void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.print(buf);
}

// ---------------------------------------------------------------------
// Lectura del calentador
// ---------------------------------------------------------------------

// Busca  "clave":numero  en el JSON. Devuelve false si no está o es null.
bool jsonNumero(const char *json, const char *clave, float &valor) {
  char patron[40];
  snprintf(patron, sizeof(patron), "\"%s\":", clave);
  const char *p = strstr(json, patron);
  if (!p) return false;
  p += strlen(patron);
  while (*p == ' ') p++;
  if (strncmp(p, "null", 4) == 0) return false;
  char *fin;
  valor = strtof(p, &fin);
  return fin != p;
}

void consultarCalentador() {
  // CALENTADOR_HOST debe ser una IP: Tuya Open no resuelve nombres .local.
  String url = "http://" CALENTADOR_HOST "/data?pasivo=1";
  HTTPClient http;
  http.begin(url);
  http_client_response_t resp = {0};
  http_client_header_t enc[] = {{.key = "Accept", .value = "application/json"}};
  http_client_status_t st = http.GET(enc, 1, NULL, 0, &resp);

  if (st != HTTP_CLIENT_SUCCESS || resp.body == NULL) {
    fallasSeguidas++;
    logf("[PUENTE] Sin respuesta de " CALENTADOR_HOST " (error %d, %d seguidas)\r\n",
                  (int)st, fallasSeguidas);
    http.end(&resp);
    return;
  }

  // Copia del cuerpo terminada en '\0'
  String cuerpo;
  cuerpo.reserve(resp.body_length + 1);
  for (size_t i = 0; i < resp.body_length; i++) cuerpo += (char)resp.body[i];
  http.end(&resp);
  fallasSeguidas = 0;

  float temp, nivel;
  bool hayTemp  = jsonNumero(cuerpo.c_str(), "temperatureC", temp);
  bool hayNivel = jsonNumero(cuerpo.c_str(), "level", nivel);
  // (sin String(float): este core no trae dtostrf)
  int t10log = hayTemp ? (int)lroundf(temp * 10.0f) : 0;
  if (hayTemp) logf("[PUENTE] temp=%d.%d C", t10log / 10, abs(t10log % 10));
  else         logf("[PUENTE] temp=--");
  if (hayNivel) logf("  nivel=%d %%\r\n", (int)lroundf(nivel));
  else          logf("  nivel=--\r\n");

  bool refresco = millis() - ultRefrescoMs >= REFRESCO_MS;
  if (refresco) ultRefrescoMs = millis();

  if (hayTemp) {
    int t10 = (int)lroundf(temp * 10.0f);
    if (refresco || abs(t10 - ultTemp) >= 2) {            // cambios de 0.2 °C o más
      if (DPID_TEMP_AGUA) TuyaIoT.write((uint8_t)DPID_TEMP_AGUA, t10);
      if (DPID_TEMP_ESTANDAR) {
        int ts = ESCALA_TEMP_ESTANDAR ? t10 : (int)lroundf(temp);
        TuyaIoT.write((uint8_t)DPID_TEMP_ESTANDAR, ts);
      }
      ultTemp = t10;
    }
  }
  if (hayNivel) {
    int n = (int)lroundf(nivel);
    if (refresco || n != ultNivel) {
      if (DPID_NIVEL) TuyaIoT.write((uint8_t)DPID_NIVEL, n);
      if (DPID_NIVEL_PANEL) TuyaIoT.write((uint8_t)DPID_NIVEL_PANEL, n);   // copia para el panel (humidity_value)
      ultNivel = n;
    }
    int bajo = n < NIVEL_BAJO_PCT ? 1 : 0;
    if (DPID_NIVEL_BAJO && (refresco || bajo != ultBajo)) {
      bool b = bajo;
      TuyaIoT.write((uint8_t)DPID_NIVEL_BAJO, b);
      ultBajo = bajo;
    }
  }
}

// ---------------------------------------------------------------------
// LED y botón
// ---------------------------------------------------------------------
void actualizarLed() {
  if (tuyaConectado) { digitalWrite(LED_PIN, HIGH); return; }
  digitalWrite(LED_PIN, ((millis() / (emparejando ? 250 : 1000)) % 2) ? HIGH : LOW);
}

void revisarBoton() {
  static unsigned long desde = 0;
  static bool presionado = false, atendido = false;
  if (digitalRead(BOTON_PIN) == LOW) {
    if (!presionado) { presionado = true; atendido = false; desde = millis(); }
    if (!atendido && millis() - desde >= PULSACION_LARGA_MS) {
      atendido = true;
      Serial.println("[PUENTE] BOOT 3 s: desvinculando de la app...");
      TuyaIoT.remove();
    }
  } else {
    presionado = false;
  }
}

// ---------------------------------------------------------------------
// SETUP / LOOP
// ---------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Log.begin();
  pinMode(LED_PIN, OUTPUT);
  pinMode(BOTON_PIN, INPUT_PULLUP);

  Serial.println();
  Serial.println("==================================");
  Serial.println(" Puente Tuya - calentador solar");
  Serial.println("==================================");

  TuyaIoT.setEventCallback(eventoTuya);

  // Licencia: primero la grabada en la placa (si se usó la herramienta de
  // Tuya), si no, la de config_tuya.h
  tuya_iot_license_t lic;
  if (TuyaIoT.readBoardLicense(&lic) != OPRT_OK) {
    lic.uuid    = (char *)TUYA_DEVICE_UUID;
    lic.authkey = (char *)TUYA_DEVICE_AUTHKEY;
  }
  if (strncmp(lic.uuid, "uuidxxxx", 8) == 0) {
    Serial.println("[PUENTE] Falta la licencia: llena config_tuya.h");
  }
  if (strchr(CALENTADOR_HOST, 'X') || strstr(CALENTADOR_HOST, ".local")) {
    Serial.println("[PUENTE] Falta la IP del calentador: escribela en CALENTADOR_HOST (config_tuya.h)");
  }
  TuyaIoT.setLicense(lic.uuid, lic.authkey);
  TuyaIoT.begin(TUYA_PRODUCT_ID, PROJECT_VERSION);
}

void loop() {
  actualizarLed();
  revisarBoton();

  unsigned long intervalo = (CONSULTA_SEGUNDOS < 60 ? 60UL : (unsigned long)CONSULTA_SEGUNDOS) * 1000UL;
  if (tuyaConectado && (ultimaConsulta == 0 || millis() - ultimaConsulta >= intervalo)) {
    ultimaConsulta = millis();
    if (ultimaConsulta == 0) ultimaConsulta = 1;
    consultarCalentador();
  }
  delay(20);
}

void eventoTuya(tuya_event_msg_t *event) {
  switch (TuyaIoT.eventGetId(event)) {
    case TUYA_EVENT_BIND_START:
      emparejando = true;
      Serial.println("[PUENTE] Esperando emparejamiento: agrega el dispositivo en Smart Life");
      break;
    case TUYA_EVENT_ACTIVATE_SUCCESSED:
      emparejando = false;
      Serial.println("[PUENTE] Activado en la nube de Tuya");
      break;
    case TUYA_EVENT_MQTT_CONNECTED:
      tuyaConectado = true;
      emparejando = false;
      ultimaConsulta = 0;            // consultar de inmediato
      ultRefrescoMs = 0;             // y publicar todo
      Serial.println("[PUENTE] Conectado a Tuya");
      break;
    case TUYA_EVENT_MQTT_DISCONNECT:
      tuyaConectado = false;
      Serial.println("[PUENTE] Desconectado de Tuya");
      break;
    case TUYA_EVENT_TIMESTAMP_SYNC:
      tal_time_set_posix(event->value.asInteger, 1);
      break;
    default:
      break;
  }
}
