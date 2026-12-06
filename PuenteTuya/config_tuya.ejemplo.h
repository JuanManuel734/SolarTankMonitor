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
// En la plataforma: Compras > lista de licencias (授权码清单).
// UUID = 20 caracteres, AuthKey = 32 caracteres.
#define TUYA_DEVICE_UUID    "uuidxxxxxxxxxxxxxxxx"
#define TUYA_DEVICE_AUTHKEY "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"

// Números (DP ID) de las funciones del producto (columna "DP ID" de la
// lista de funciones). 0 = no usar esa función.
#define DPID_TEMP_ESTANDAR  1     // Temperature (temp_current), estándar de la categoría
#define ESCALA_TEMP_ESTANDAR 1    // su escala: 1 = décimas de °C (56.3 °C se envía como 563)
#define DPID_NIVEL          101   // nivel: Value 0-100, escala 0 (%)
#define DPID_NIVEL_BAJO     102   // nivel_bajo: Bool
#define DPID_TEMP_AGUA      0     // (no se usa; la temperatura va en la función estándar)

// Dirección del ESP32 del calentador en la red local.
// "calentador.local" funciona en la mayoría de los routers; si no,
// escribe su IP fija, por ejemplo "192.168.0.119".
#define CALENTADOR_HOST     "calentador.local"

// Cada cuántos segundos se consulta al calentador (mínimo 60).
#define CONSULTA_SEGUNDOS   120

// Porcentaje por debajo del cual se reporta "nivel bajo".
#define NIVEL_BAJO_PCT      25
