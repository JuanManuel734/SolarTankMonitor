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

// ID del producto (PID). En la Tuya Developer Platform: página del
// producto, "Basic Information". Ejemplo: "kh0hig0fdtlzndvg"
#define TUYA_PRODUCT_ID     "xxxxxxxxxxxxxxxx"

// Licencia del dispositivo (una por ESP32). En el producto:
// "License list". UUID = 20 caracteres, AuthKey = 32 caracteres.
#define TUYA_DEVICE_UUID    "uuidxxxxxxxxxxxxxxxx"
#define TUYA_DEVICE_AUTHKEY "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"

// Números (DP ID) de las funciones del producto. Están en la lista de
// funciones del producto, columna "DP ID". 0 = no usar esa función.
#define DPID_TEMP_AGUA      101   // Value, escala 1 (décimas de °C)
#define DPID_NIVEL          102   // Value, escala 0 (%)
#define DPID_NIVEL_BAJO     103   // Bool
#define DPID_TEMP_ESTANDAR  0     // "Temperatura actual" de la categoría (si existe)
#define ESCALA_TEMP_ESTANDAR 1    // escala de esa función: 1 = décimas, 0 = enteros

// Dirección del ESP32 del calentador en la red local.
// "calentador.local" funciona en la mayoría de los routers; si no,
// escribe su IP fija, por ejemplo "192.168.0.119".
#define CALENTADOR_HOST     "calentador.local"

// Cada cuántos segundos se consulta al calentador (mínimo 60).
#define CONSULTA_SEGUNDOS   120

// Porcentaje por debajo del cual se reporta "nivel bajo".
#define NIVEL_BAJO_PCT      25
