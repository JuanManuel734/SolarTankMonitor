// =====================================================================
//  Configuración del Puente Tuya  (PLANTILLA)
//
//  1. Copia este archivo y renombra la copia a  config_tuya.h
//     (en la misma carpeta que PuenteTuya.ino).
//  2. Llena los datos de TU producto de la Tuya Developer Platform.
//  3. NO subas config_tuya.h a GitHub: contiene la licencia del
//     dispositivo (el repositorio ignora ese archivo con .gitignore).
// =====================================================================
#pragma once

// ID del producto (PID) "Calentador solar ESP32" en la Tuya Developer
// Platform. No es secreto: identifica el tipo de producto, no al equipo.
#define TUYA_PRODUCT_ID     "mb6pwuaddwdklhcz"

// Licencia del dispositivo (UNA POR ESP32; esta sí es secreta).
// En platform.tuya.com: Purchase > Order List > la orden de licencias > License List.
// UUID = 20 caracteres, AuthKey = 32 caracteres.
#define TUYA_DEVICE_UUID    "uuidxxxxxxxxxxxxxxxx"
#define TUYA_DEVICE_AUTHKEY "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"

// Números (DP ID) de las funciones del producto (columna "DP ID" de la
// lista de funciones). 0 = no usar esa función.
#define DPID_TEMP_ESTANDAR  1     // Temperature (temp_current), estándar de la categoría
#define ESCALA_TEMP_ESTANDAR 1    // su escala: 1 = décimas de °C (56.3 °C se envía como 563)
#define DPID_NIVEL          101   // nivel: Value 0-100, escala 0 (%)
#define DPID_NIVEL_BAJO     102   // nivel_bajo: Bool
#define DPID_NIVEL_PANEL    2     // copia del nivel en humidity_value (DP 2): el panel de Smart Life la muestra como "Humedad actual"
#define DPID_TEMP_AGUA      0     // (no se usa; la temperatura va en la función estándar)

// Dirección IP del ESP32 del calentador en la red de la casa.
// OBLIGATORIO cambiarla. Tuya Open NO entiende "calentador.local":
// tiene que ser la IP (sin "http://", sin puerto y sin "/").
// Cómo saberla: abre http://calentador.local/status desde una computadora
// de la misma red (campo "ip"), o búscala en el router en la lista de
// dispositivos conectados. Reserva esa IP en el router para que no cambie.
#define CALENTADOR_HOST     "192.168.X.X"

// Cada cuántos segundos se consulta al calentador (mínimo 60).
#define CONSULTA_SEGUNDOS   120

// Porcentaje por debajo del cual se reporta "nivel bajo".
#define NIVEL_BAJO_PCT      25
