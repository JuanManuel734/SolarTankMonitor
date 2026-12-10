# SolarTankMonitor · Monitor del calentador solar

Sistema de monitoreo de **temperatura y nivel de agua** para un calentador solar doméstico. Usa una sonda SHNGki de 4 hilos (montaje lateral), un ESP32 DevKit v1, una **app multiplataforma** (Windows y Android) hecha en Delphi/FireMonkey, **páginas web** servidas por el propio ESP32, un **widget de escritorio para Windows** con ícono en la bandeja, y **Alexa** (por medio de Sinric Pro), todo con **un solo ESP32**. El *puente Tuya* (un segundo ESP32 para la app Smart Life) está **en pausa**: su código se conserva en `PuenteTuya/` para retomarlo después.

Equipo: Rodríguez Martínez Alan Mitchel · Segura Ortiz Juan Manuel · Castañón Haro Jesús Isaac
Instituto Tecnológico de Tlajomulco, Ingeniería en Sistemas Computacionales.

## Guía rápida para revisar el proyecto

**Novedades de la versión 2.4.1**
- **Modo simulación** para probar sin sensores (por ejemplo, con un ESP32 sin la sonda): se activa con `http://<IP>/simular?on=1` y se apaga con `?on=0`. El nivel va de 20 a 80 % y la temperatura de 40 a 50 °C, cambiando solos; la web, la app, los widgets y Alexa los ven como lecturas reales (ver [6.1 Modo simulación](#61-modo-simulación)).
- Firmware en `SolarTankMonitor_v2_4_1/`. La 2.4.0 se queda en `SolarTankMonitor_v2_4_0/` como versión anterior.
- **Widget de escritorio para Windows** (`WidgetCalentador.exe`): app aparte de la app Delphi, con una ventanita siempre visible (nivel, temperatura y hora) e ícono en la bandeja del sistema. Ver [Widget de escritorio para Windows](#widget-de-escritorio-para-windows).
- Widget para el **panel de Widgets de Windows 11** (Win+W): en proceso, en `widget-windows/CalentadorWidget/`.
- **Guía de instalación** para instalar el sistema en otra casa: `docs/Guia_Instalacion_Calentador.pdf` (usa el firmware 2.4.0, sin modo simulación).

**Novedades de la versión 2.4.0**
- **Alexa ampliada** con un solo dispositivo de Sinric Pro, *Calentador*: Alexa dice la temperatura y el **nivel en %**, y despierta o duerme al ESP32 por voz (15 minutos por defecto, o los minutos que se le digan). La plantilla usa 3 capacidades, el máximo del plan gratuito de Sinric Pro. Más de 20 frases con rutinas, incluidas "¿qué tan lleno está el tanque?" y "en 5 minutos avísame la temperatura" (ver [8. Alexa](#8-alexa-sinric-pro)).
- Aviso de **nivel bajo**: Alexa lo anuncia en el Echo.
- Los sensores se revisan cada minuto para Alexa aunque el ESP32 esté en reposo, y Alexa sabe cuántos minutos le quedan despierto (0 = en reposo).
- La página `/alexa` pide el ID del dispositivo *Calentador* (plantilla personalizada) en lugar del sensor de temperatura.
- Tres archivos de firmware: `.ino`, `paginas_web.h` y `Calentador.h`.
- **Un solo ESP32**: el puente Tuya queda en pausa ([9. Puente Tuya](#9-puente-tuya-smart-life-en-pausa)).

**Novedades de la versión 2.3.0**
- **Alexa** por medio de Sinric Pro: el calentador aparece como sensor de temperatura y, opcionalmente, como sensor de "nivel bajo". Las claves se escriben en la página nueva `/alexa` y se guardan en el ESP32; **no van en el código** (ver [8. Alexa](#8-alexa-sinric-pro)).
- **Ajuste de temperatura** de un punto en la página Calibración: se escribe lo que marca el termómetro de referencia y el ESP32 guarda la corrección.
- **Puente Tuya**: firmware para un segundo ESP32 que publica la temperatura y el nivel en la app Smart Life (ver [9. Puente Tuya](#9-puente-tuya-smart-life-en-pausa)). Probado en Smart Life: la temperatura aparece como "Temperatura" y el nivel como "Humedad actual". El puente necesita la **IP** del calentador (no entiende `calentador.local`).
- `/data?pasivo=1`: lectura que no cuenta como actividad, para que el puente pueda consultar sin impedir el reposo.
- El menú de las páginas se acomoda en dos renglones en el celular y las tablas ya no se salen de la pantalla.
- **Cambia la preparación del IDE**: core esp32 3.x, librerías SinricPro, ArduinoJson 7 y WebSockets, y esquema de particiones **Minimal SPIFFS** (ver [5. Cargar el firmware](#5-cargar-el-firmware)).
- Sonda nueva SHNGki de montaje lateral, instalada en la T del termómetro de carátula: hay que **volver a calibrar** vacío y lleno.
- Manual técnico y manual de usuario en `docs/`.

**Novedades de la versión 2.2.1**
- Se corrigió que el ESP32 dejara de responder al entrar en reposo. Ahora el CPU trabaja fijo a 80 MHz desde el arranque y en reposo solo deja de leer los sensores (ver [2. Modo de reposo](#2-modo-de-reposo)).
- Mejor detección del sensor de temperatura desconectado o en corto: en vez de mostrar una temperatura falsa (≈ -26 °C), la lectura queda como "sin dato".
- El reposo automático sigue funcionando después de ~25 días encendido (desbordamiento de `millis()`).
- El JSON de `/status` ya no se rompe si el nombre de la red Wi-Fi tiene comillas o `\`.
- Guía de uso de la app y de las páginas web: `Guia_Uso_App_y_Web.pdf`.

**Novedades de la versión 2.2.0**
- Páginas web servidas por el ESP32, con el mismo diseño visual que el portal de los compañeros: Inicio, Monitor, Calibración, Energía y WiFi (ver [4. Páginas web](#4-páginas-web)).
- Modo de reposo seguro: en reposo el CPU baja a 80 MHz y el Wi-Fi sigue encendido, así que el ESP32 siempre responde (ver [2. Modo de reposo](#2-modo-de-reposo)).
- `/status` ahora incluye gateway, máscara de red y el nombre mDNS (`calentador.local`).
- Logotipo de la app (una gota con sol y nivel de agua) como ícono de Android y Windows y como pantalla de carga; los archivos están en `app/iconos/`.
- Widget de Android para la pantalla de inicio: muestra el nivel, la temperatura y la hora de la última lectura sin abrir la app (ver [Widget de Android](#widget-de-android)).
- Se agregó `app/AndroidManifest.template.xml`, necesario para que la app de Android se conecte al ESP32 por HTTP.

**1. Descargar**
1. En esta página, presiona el botón verde **Code → Download ZIP** y descomprime el archivo.
2. Usa la carpeta `SolarTankMonitor_v2_4_1/` **completa**: contiene `SolarTankMonitor_v2_4_1.ino`, `paginas_web.h` y `Calentador.h`, y los tres deben quedar juntos en la misma carpeta. Si solo se descarga el `.ino`, no compila.

**2. Cargar el firmware al ESP32**
1. En Arduino IDE 2, instala el soporte para **esp32 (Espressif Systems) versión 3.x** y las librerías **WiFiManager (tzapu)**, **SinricPro**, **ArduinoJson 7** y **WebSockets (Markus Sattler)**.
2. Abre `SolarTankMonitor_v2_4_1/SolarTankMonitor_v2_4_1.ino`. Deben aparecer tres pestañas: el `.ino`, `Calentador.h` y `paginas_web.h`.
3. Elige la placa **ESP32 Dev Module**, en *Herramientas > Partition Scheme* elige **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**, elige el puerto **COMx** y presiona **Subir**.
4. Conéctate a la red **SolarTank-Config** (contraseña `12345678`), abre `http://192.168.4.1` y elige la red Wi-Fi.

Los pasos detallados están en [5. Cargar el firmware](#5-cargar-el-firmware).

**3. Revisar las páginas web**
1. Abre el Monitor serie a 115200 baudios y copia la IP que muestra.
2. Desde un navegador **en la misma red**, abre esa IP o `http://calentador.local`.
3. Recorre el menú: **Inicio, Monitor, Calibración, Energía, WiFi y Alexa**. Qué revisar en cada una está en [6. Prueba rápida](#6-prueba-rápida).

**4. Revisar la app**
- **Android:** instala `Calentador solar.apk` (está en la raíz del repositorio), escribe la IP del ESP32 y presiona **Monitorear**. Después agrega el widget **Calentador solar** desde la pantalla de inicio.
  - Si Android no deja instalarlo porque ya hay una versión anterior de la app, desinstálala primero: cada computadora firma el APK con una clave distinta.
- **Windows:** abre `app/MonitorCalentador.dproj` en RAD Studio 13 (Community) y ejecútalo con la plataforma *Windows 32-bit*.
- **Widget de escritorio (Windows):** abre `widget-windows/CalentadorWidget.slnx` en Visual Studio y ejecuta **CalentadorEscritorio**, o usa el `WidgetCalentador.exe` ya publicado.

Más detalles en [7. App](#7-app-rad-studio-multi-device-application).

**5. Alexa**
- Crea la plantilla y los dispositivos en sinric.pro, escribe sus claves en la página `/alexa` del ESP32, activa la skill Sinric Pro en la app Alexa y crea las rutinas ([8. Alexa](#8-alexa-sinric-pro)).
- Tuya / Smart Life está en pausa ([9](#9-puente-tuya-smart-life-en-pausa)).

## Estructura del repositorio

```
SolarTankMonitor_v2_4_1/
├── SolarTankMonitor_v2_4_1.ino Firmware del ESP32 v2.4.1 (lectura, API JSON, reposo, servidor web, Alexa, modo simulación)
├── Calentador.h                Dispositivo "Calentador" de Sinric Pro (temperatura, nivel, despertar/dormir)
└── paginas_web.h               HTML/CSS/JS de las páginas web (se compila junto con el .ino)
SolarTankMonitor_v2_4_0/        Versión anterior (sin modo simulación)
SolarTankMonitor_v2_3_0/        Versión anterior (Alexa solo con temperatura y nivel bajo)
PuenteTuya/                     En pausa: segundo ESP32 para Tuya / Smart Life (no se usa en la versión actual)
├── PuenteTuya.ino              Firmware del segundo ESP32 (publica los datos en Tuya / Smart Life)
├── config_tuya.ejemplo.h       Plantilla de configuración (PID, licencia, IP del calentador). Copiar como config_tuya.h
├── simulador_calentador.ps1    Simula al calentador en una PC con Windows, para probar el puente (9.10)
├── appConfig.json              Versión del firmware (la pide el paquete Tuya Open)
└── .gitignore                  Evita subir config_tuya.h (tiene la licencia)
app/
├── MonitorCalentador.dpr/.dproj  Proyecto Delphi (Multi-Device Application)
├── uPrincipal.pas / .fmx         Lógica e interfaz de la app
├── iconos/                       Logotipo (logo.svg), iconos de Android, pantallas de carga y .ico de Windows
├── widget/                       Widget de Android: código Java, .jar compilado y recursos (res/)
└── AndroidManifest.template.xml  Plantilla del manifiesto (permite HTTP en red local)
widget-windows/                  Widgets de Windows (C#, .NET 10), aparte de la app Delphi
├── CalentadorWidget.slnx          Solución de Visual Studio
├── CalentadorEscritorio/          Widget de escritorio con ícono en la bandeja (WidgetCalentador.exe)
├── CalentadorWidget/              Widget del panel de Widgets de Windows 11 (en proceso) y DatosWidget.cs, compartido
├── VistaPrevia/                   Vista previa de la tarjeta del panel de Windows 11, sin instalarlo
├── registrar.ps1                  Registra el widget del panel de Windows 11 (requiere Modo de programador)
└── README.md                      Detalle de los widgets de Windows
Calentador solar.apk             App compilada para Android (incluye el widget)
Guia_Uso_App_y_Web.pdf           Guía de uso de la app y de las páginas web
Guia_Cambio_IP_ESP32.pdf         Guía para cambiar la IP del ESP32
docs/
├── Manual_Tecnico_CalentadorSolar.docx  Diagramas, circuito, construcción y software
├── Manual_Usuario_CalentadorSolar.docx  Instalación paso a paso y uso
└── Guia_Instalacion_Calentador.pdf/.docx  Guía corta para instalarlo en otra casa (firmware 2.4.0)
```

## Conexiones

| Sonda / componente | ESP32 |
|---|---|
| Rojo (nivel) + resistencia de 10 kΩ a 3V3 | GPIO34 |
| Verde (NTC) + resistencia de 10 kΩ a 3V3 | GPIO35 |
| Azul (nivel) y blanco (NTC) | GND |

- Usa solo 3.3 V.
- GPIO34 y GPIO35 pertenecen al ADC1, que funciona con el Wi-Fi activo.
- Si el nivel marca valores raros, intercambia rojo y azul.
- La sonda SHNGki se instala en la salida libre de la T del termómetro de carátula; su tramo flexible cuelga dentro del tanque. Entre la sonda y el ESP32 hay una extensión de 4 hilos con los empalmes en una caja estanca (respetar los colores).

## 1. Diagnóstico de la práctica (calentador_solar.csv)

| Momento | ADC | Nivel que mostraba la v1 |
|---|---|---|
| Vacío seco (09:27-09:30) | ~3399 | 4 % |
| Lleno (09:31:40) | ~2376 | 100 % |
| Vaciado, pausa (09:32:53) | ~3310 | 13 % |
| Vacío tras vaciar (09:33:20 →) | ~3380 | 6 % (se quedaba ahí) |

- **Calibración:** `EMPTY_ADC = 3440`, pero el vacío real es ~3400. Por eso nunca bajaba de ~4 %.
- **Sonda mojada:** después de vaciar, la sonda queda ~20 cuentas por debajo del vacío seco por la película de agua. Es un efecto físico, no un error de código.
- **Ruido:** había picos aislados (por ejemplo, 3270 con el tanque vacío) que el promedio no eliminaba.

**Correcciones en la v2**

- Vacío recalibrado a 3400.
- Filtro de mediana de 15 muestras para eliminar los picos.
- Histéresis: el tanque se considera vacío por debajo de 8 % y deja de considerarse vacío por encima de 10 %.

Con los datos del CSV, la v2 marca 0 % al final del vaciado; la v1 marcaba 6 %.

## 2. Modo de reposo

En *deep sleep* el radio Wi-Fi se apaga, así que el ESP32 ya no podría recibir peticiones. Por eso el firmware usa un **reposo seguro**:

| Estado | CPU | Wi-Fi | Lectura de sensores |
|---|---|---|---|
| ACTIVO | 80 MHz (fijo) | Siempre encendido (`WIFI_PS_NONE`) | Al recibir peticiones |
| REPOSO | 80 MHz (fijo) | Siempre encendido (`WIFI_PS_NONE`) | Solo una lectura por minuto para Alexa (si está configurada) |

- **Cuándo entra en reposo:** tras 60 s sin peticiones (`IDLE_TIMEOUT_MS`), con `/sleep`, o con "Alexa, pon el tiempo despierto del calentador en 0".
- **Cómo se despierta:** con **cualquier petición HTTP**. Se atiende de inmediato porque el Wi-Fi nunca se apaga. Con `/wake?min=N` además se mantiene activo N minutos. Con Alexa: "pon el tiempo despierto del calentador en N" (N minutos, de 1 a 60), o la rutina "despierta el calentador" (15 minutos).
- **Por qué no se usa modem sleep ni light sleep:** se probó apagar el radio entre beacons y el ESP32 dejaba de responder bien a las páginas web. Por eso el Wi-Fi se queda siempre encendido.
- **Por qué el CPU ya no cambia de frecuencia (v2.2.1):** en la v2.2.0 el CPU bajaba de 240 a 80 MHz con `setCpuFrequencyMhz()` con el Wi-Fi encendido, y el ESP32 dejaba de responder después de entrar en reposo. Ahora se fija a 80 MHz una sola vez en `setup()`, antes de iniciar el Wi-Fi (`CPU_FREQ_MHZ`), y el reposo solo deja de leer los sensores.

## 3. API JSON del ESP32

| Ruta | Función |
|---|---|
| `/data` | Lecturas: `adc`, `voltage`, `level`, `levelRaw`, `temperatureC`, `temperatureRaw` (sin ajuste), `state`, `awakeRemaining`, `simulacion`, `uptime` |
| `/data?pasivo=1` | Igual, pero **no cuenta como actividad** (no despierta al ESP32). La usa el puente Tuya |
| `/status` | Firmware, estado, modo de reposo (`sleepMode`), SSID, IP, MAC, gateway, máscara, nombre mDNS (`mdns`), RSSI, calibración, `tempOffset`, `alexaConfigured`, `alexaConnected`, `simulacion`, `uptime` |
| `/wake?min=5` | Despierta y mantiene activo N minutos (máximo 60) |
| `/sleep` | Reposo inmediato |
| `/calibrate?point=empty\|full\|default` | Guarda el ADC actual como vacío o lleno, o restaura los valores por defecto (3400 / 2449). Se guarda en NVS. |
| `/calibrate?point=temp&ref=55` | Ajusta la temperatura para que marque 55 °C (máximo ±15 °C de corrección). Se guarda en NVS |
| `/calibrate?point=tempreset` | Quita el ajuste de temperatura |
| `/resetwifi` | Borra la red guardada y reinicia en modo configuración |
| `/simular?on=1\|0` | Activa o apaga el modo simulación (lecturas de prueba sin sensores). Se guarda en NVS. Sin `on`, solo responde si está activo |
| `/alexa/status` | Estado de Alexa (las claves se muestran recortadas) |
| `/alexa/save` (POST) | Guarda las claves de Sinric Pro y reinicia |
| `/alexa/clear` (POST) | Borra las claves de Sinric Pro y reinicia |

La app de Delphi y las páginas web usan **la misma API**.

## 4. Páginas web

Se abren desde un navegador **en la misma red** que el ESP32, en `http://<IP del ESP32>` o `http://calentador.local`. Tienen el mismo diseño visual que el portal de los compañeros del docente: fondo gris, tarjetas blancas, botones azules `#1976D2`, verdes para calibrar, rojos para acciones peligrosas y barra de menú.

| Página | Contenido |
|---|---|
| `/` Inicio | Información del ESP32 (firmware, MAC, red, IP, RSSI, mDNS), menú y estado de energía y de Alexa |
| `/monitor` | Temperatura con su estado y termómetro; nivel con valor sin filtro, ADC y voltaje; gráfica; log en vivo cada 2 s con pausa; descarga en CSV |
| `/calibracion` | Lectura actual, valores guardados, botones para guardar VACÍO/LLENO y restaurar valores por defecto; ajuste de temperatura contra un termómetro |
| `/energia` | Estado de reposo, tiempo restante, despertar N minutos y dormir ahora |
| `/wifi` | Datos de la red y botón para borrar la red guardada |
| `/alexa` | Instrucciones, estado y captura de las claves de Sinric Pro |

### Cómo se hizo

1. **Servidor web.** El ESP32 usa la librería `WebServer` en el puerto 80. Cada ruta tiene su función (`handlePaginaInicio`, `handlePaginaMonitor`, etc.) registrada en `setup()` con `server.on(...)`.
2. **HTML separado del código.** Las páginas están en `paginas_web.h` como texto guardado en flash (`PROGMEM`), para no gastar RAM:
   - `WEB_CSS`: estilos.
   - `WEB_MENU`: barra de menú.
   - `WEB_JS_COMUN`: funciones JavaScript comunes.
   - `WEB_INICIO`, `WEB_MONITOR`, `WEB_CALIBRACION`, `WEB_ENERGIA`, `WEB_WIFI`, `WEB_ALEXA`: contenido de cada página.
3. **Armado de la página.** `enviarPagina()` une encabezado, estilos, JavaScript común, título, menú y contenido, y lo envía al navegador.
4. **Datos con JavaScript.** Las páginas llegan sin datos. En el navegador, `fetch()` consulta la API: Inicio, Energía y WiFi leen `/status`, Monitor lee `/data` cada 2 s, y Calibración usa `/calibrate`. Así la web y la app muestran exactamente lo mismo.
5. **Historial y CSV en el navegador.** Las lecturas del Monitor se guardan en `sessionStorage` (máximo 2000) y el CSV se genera en el navegador. El ESP32 no guarda historial, para no tener que leer la sonda todo el tiempo.
6. **Relación con el reposo.** Cada página o consulta cuenta como actividad. Mientras el Monitor está abierto, el ESP32 se mantiene activo. Si se cierra la página o se pausan las lecturas, al minuto entra en reposo. Las lecturas que se envían a Alexa y las consultas del puente Tuya (`/data?pasivo=1`) no cuentan como actividad.

## 5. Cargar el firmware

**Preparar Arduino IDE 2 (una sola vez):**
1. Ve a *Archivo > Preferencias* y, en "URLs adicionales de gestor de placas", agrega:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. En *Herramientas > Placa > Gestor de placas*, instala **esp32** (Espressif Systems) **versión 3.x** (probado con 3.3.7 y 3.3.13). Si tienes una 2.x, actualízala: SinricPro no compila con la 2.x.
3. En *Herramientas > Administrar bibliotecas*, instala:
   - **WiFiManager** (tzapu)
   - **SinricPro** (Sinric Pro), 5.x (probado con 5.1.1)
   - **ArduinoJson** (Benoit Blanchon), **7.x**. La 6.x no sirve con SinricPro 5.x
   - **WebSockets** (Markus Sattler), 2.4 o mayor

**Cargar:**
1. Abre `SolarTankMonitor_v2_4_1/SolarTankMonitor_v2_4_1.ino`. Deben aparecer tres pestañas: el `.ino`, `Calentador.h` y `paginas_web.h`. La carpeta y el `.ino` deben llamarse igual.
2. Elige la placa **ESP32 Dev Module**.
3. En *Herramientas > Partition Scheme* elige **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**. Con el esquema por defecto aparece "text section exceeds available space": con Alexa el programa ocupa ~1.35 MB (68 % con Minimal SPIFFS). Cambiar el esquema no borra la calibración ni la red guardada.
4. Elige el puerto **COMx** y presiona **Subir**. Si se queda en "Connecting…", mantén presionado **BOOT**.
5. Con la sonda nueva, repite la calibración de vacío y lleno en `/calibracion`.
6. Si vienes de la 2.3.0, vuelve a capturar las claves en `/alexa` con el ID del dispositivo *Calentador* (sección 8.4). La calibración y la red guardada se conservan.

**Primer arranque:**
1. Abre el Monitor serie a **115200 baudios**.
2. Conéctate a la red **SolarTank-Config** (contraseña `12345678`).
3. Abre `http://192.168.4.1` y elige tu red.
4. El Monitor serie muestra `Servidor iniciado: abre http://<IP> o http://calentador.local`. Conviene reservar esa IP en el router.

**Cambiar de red:** mantén presionado **BOOT** al encender, o usa el botón de la página `/wifi`.

## 6. Prueba rápida

- **Monitor:** la temperatura y el nivel se actualizan cada 2 s y la tabla crece.
- **Energía:** "Dormir ahora" muestra en el Monitor serie `[ENERGIA] REPOSO SEGURO`. Al abrir cualquier página aparece `Peticion HTTP recibida -> despertando`.
- **Calibración:** con el tanque vacío presiona "Guardar VACÍO"; con el tanque lleno, "Guardar LLENO".
- **CSV:** "Descargar CSV" genera un archivo que abre en Excel.

### 6.1 Modo simulación

Sirve para probar la web, la app, los widgets y Alexa con un ESP32 que no tiene los sensores conectados.

1. Carga el firmware 2.4.1 y abre `http://<IP del ESP32>/simular?on=1`. Responde `{"ok":true,"simulacion":true}`.
2. Desde ese momento el nivel va de 20 a 80 % (un ciclo cada 10 min) y la temperatura de 40 a 50 °C (un ciclo cada 6 min). El nivel usa la calibración guardada, así que el ADC y el voltaje de `/data` también cambian.
3. `/data` y `/status` dicen `"simulacion":true`, y el Monitor serie lo avisa al encender. **Queda guardado aunque se reinicie**.
4. Para regresar a los sensores reales: `http://<IP del ESP32>/simular?on=0`.

## 7. App (RAD Studio, Multi-Device Application)

- Abre `app/MonitorCalentador.dproj`.
- Plataformas: **Windows 32/64 bits** y **Android 64 bits**.
- Escribe la IP del ESP32 y pulsa **Monitorear**. La app consulta `/data` cada 2 s, y mientras lo hace el ESP32 permanece activo.

| Control | Qué hace |
|---|---|
| **Despertar (5 min)** | Envía `/wake` |
| **Dormir ahora** | Detiene el sondeo y envía `/sleep` |
| **Calibración** | Con el tanque realmente vacío o lleno, guarda ese punto en el ESP32 |
| **Exportar CSV** | En Windows abre el cuadro "Guardar como". En Android guarda en `Android/data/<paquete>/files`. |

- En Android, al mandar la app a segundo plano se pausa el sondeo para que el ESP32 pueda dormir.

### Android (configurado y probado en un Redmi 2201117TL)

- **Java:** RAD Studio usa el JDK 22 de `C:\Program Files\Java\jdk-22`. Está configurado en *Tools > Options > Deployment > SDK Manager > Java* y en la variable `JAVA_HOME` (*Tools > Options > IDE > Environment Variables*).
- **Proyecto:** el `.dproj` tiene la configuración de Android 64-bit:
  - minSdk 23, targetSdk 35
  - Permisos: Internet y estado de la red
  - Paquete: `com.ittj.MonitorCalentador`
- **Manifiesto:** `app/AndroidManifest.template.xml` incluye `android:usesCleartextTraffic="true"`. Android bloquea HTTP sin cifrar por defecto, así que sin esto la app no se conecta al ESP32. Si se borra el template, hay que volver a agregarlo.
- **Instalar en el celular:** selecciona *Android 64-bit* y el dispositivo, y presiona **Ctrl+Shift+F9**.
  - En Xiaomi/Redmi hay que activar "Instalar vía USB" y aceptar el aviso a tiempo.
  - También se puede instalar a mano el APK de `app\MonitorCalentador\bin\MonitorCalentador.apk` (o el `Calentador solar.apk` de la raíz del repositorio).
- `calentador.local` (mDNS) no funciona en todos los teléfonos. Usa la IP.

### Widget de Android

Además de la app, hay un widget para la pantalla de inicio (**Calentador solar**, tamaño 4×1). Muestra el nivel del tanque, la temperatura y la hora de la última lectura sin abrir la app.

- **Agregarlo:** mantén presionado un espacio vacío de la pantalla de inicio, entra a **Widgets** y arrastra **Calentador solar**.
- **Primer uso:** abre la app, escribe la IP del ESP32 y presiona **Monitorear**. La app le pasa la IP al widget. Mientras no la tenga, el widget dice "Abre la app y escribe la IP del ESP32".
- **Cuándo se actualiza:**
  - Cada vez que la app recibe una lectura.
  - Al tocar el botón **↻** del widget. El widget consulta `/data` directamente al ESP32, sin abrir la app.
  - Solo, cada 30 minutos (es el mínimo que permite Android).
- Si el ESP32 no responde, el widget muestra "Sin conexión con el ESP32" junto con la hora de la última lectura. Al tocar el widget se abre la app.

**Cómo está hecho.** Delphi FMX no puede crear widgets por sí solo, porque Android exige una clase Java (`AppWidgetProvider`). Por eso el widget está en Java y se enlaza a la app de Delphi:

- `app/widget/src/com/ittj/monitorcalentador/widget/NivelWidget.java`: código del widget. Consulta `/data` en un hilo aparte y dibuja el diseño con `RemoteViews`.
- `app/widget/monitorcalentador-widget.jar`: ese código ya compilado. Está agregado al proyecto en *Project Manager > Target Platforms > Android 64-bit > Libraries*.
- `app/widget/res/`: diseño (`layout/widget_nivel.xml`), fondo (`drawable/widget_fondo.xml`) y configuración (`xml/widget_nivel_info.xml`). Se despliegan en *Project > Deployment* con clase **File** hacia `res\layout\`, `res\drawable\` y `res\xml\`.
- `app/AndroidManifest.template.xml` registra el widget como `<receiver>`.
- En `uPrincipal.pas`, el método `ActualizarWidget` guarda la IP y la última lectura en `SharedPreferences` (`monitor_calentador_widget`) y avisa al widget para que se redibuje. En Windows no hace nada.

Para recompilar el `.jar` después de cambiar el `.java` (desde `app/widget`, con el `android.jar` de la API 35 del SDK de Android):

```
javac --release 8 -cp "<SDK>\platforms\android-35\android.jar" -d build src\com\ittj\monitorcalentador\widget\NivelWidget.java
jar cf monitorcalentador-widget.jar -C build .
```

### Widget de escritorio para Windows

Es una **app aparte** de la app Delphi (`widget-windows/CalentadorEscritorio/`, C# con WPF). La app Delphi ya no trae widget.

- **Ventanita** sin bordes, siempre encima de las demás: nivel (con los mismos colores que el widget de Android), temperatura, barra de nivel y hora de la última lectura. Se mueve arrastrándola; **↻** lee en ese momento y **×** la oculta.
- **Ícono en la bandeja** (puede quedar dentro de la flechita **^**): clic para mostrar u ocultar la ventanita; al pasar el mouse muestra el nivel y la temperatura. Con clic derecho: *Actualizar ahora*, *ESP32: … (cambiar)*, *Regresar a la esquina*, *Iniciar con Windows* y *Salir*.
- **Consultas:** `/data` cada 15 s, **solo mientras la ventanita está visible**, para que el ESP32 pueda entrar en reposo.
- **Dirección del ESP32:** la primera vez toma la IP guardada por la app Delphi (`Documentos\monitor_calentador.ini`); después se cambia desde el menú de la bandeja. Sus ajustes quedan en `%APPDATA%\CalentadorSolar\widget.json`.
- **Compartirlo:** `dotnet publish` genera un solo `WidgetCalentador.exe` (unos 75 MB) que funciona en otra computadora sin instalar nada. El comando está en `widget-windows/README.md`.

## 8. Alexa (Sinric Pro)

Con un **solo ESP32** el calentador se maneja por voz con Alexa. Sinric Pro es el puente: el ESP32 abre una conexión segura hacia `ws.sinric.pro` (no hay que abrir puertos en el router) y Sinric Pro se conecta con Alexa por medio de su skill. El plan gratuito permite 3 dispositivos; este proyecto usa 2.

### 8.1 Qué se le puede decir a Alexa

El dispositivo se llama **Calentador** en Alexa. Las frases de "Directos" funcionan en cuanto Alexa descubre el dispositivo; las de "Rutinas" hay que crearlas una vez en la app Alexa (sección 8.5).

**Directos**

| Frase | Qué hace |
|---|---|
| "Alexa, ¿cuál es la temperatura del calentador?" | Dice la temperatura del agua |
| "Alexa, ¿cuál es el nivel del calentador?" | Dice el nivel del tanque en % |
| "Alexa, pon el tiempo despierto del calentador en 30" | Lo despierta los minutos que digas (1 a 60) |
| "Alexa, pon el tiempo despierto del calentador en 0" | Lo pone en reposo de inmediato |
| "Alexa, ¿cuál es el tiempo despierto del calentador?" | Dice cuántos minutos le quedan despierto (0 = en reposo) |

**Rutinas**

| Frase | Qué hace |
|---|---|
| "Alexa, ¿qué temperatura tiene el agua?" | Dice la temperatura |
| "Alexa, ¿qué tan lleno está el tanque?" | Dice el nivel |
| "Alexa, ¿cómo está el calentador?" | Dice la temperatura y el nivel |
| "Alexa, despierta el calentador" | Despierta 15 minutos |
| "Alexa, despierta el calentador 5 / 10 / 30 / 60 minutos" | Despierta ese tiempo |
| "Alexa, duerme el calentador" | Reposo |
| "Alexa, en 1 / 2 / 5 / 10 / 15 / 30 minutos avísame la temperatura" | Espera y dice la temperatura |
| "Alexa, en 1 / 2 / 5 / 10 / 15 / 30 minutos avísame el nivel" | Espera y dice el nivel |

**Automático:** cuando el nivel baja de 25 %, Alexa anuncia "El nivel del calentador está bajo".

> Alexa contesta con **el último dato que mandó el ESP32**. El ESP32 revisa los sensores cada minuto (también en reposo) y manda la temperatura cada 5 minutos o en cuanto cambia 1 °C, y el nivel en cuanto cambia 2 %. Las rutinas de "en N minutos" solo existen para los tiempos de la tabla.

### 8.2 Crear la plantilla "Calentador" en Sinric Pro (una vez)

El plan gratuito permite **3 capacidades por plantilla**, justo las que usa el calentador. El portal puede salir traducido al español: ahí *Range* aparece como **"Abarcar"**.

1. Entra a [portal.sinric.pro](https://portal.sinric.pro) con tu cuenta (si no tienes, créala gratis).
2. En el menú de la izquierda entra a **Plantillas de dispositivos** (*Device Templates*) y agrega una plantilla nueva.
3. **Basic Info:** **Template Name** `Calentador`, **Description** `Calentador solar`, **Device Type** **Otro** (no hay tipo "calentador"; el aviso de Google Home no importa).
4. **Capabilities:** agrega estas tres **en este orden** (el orden importa: Sinric numera los Range como `rangeInstance1` y `rangeInstance2`):

   | # | Capacidad (en español sale como) | Configuración |
   |---|---|---|
   | 1 | **Range** ("Abarcar") | Idioma **Español**, nombre **`Nivel`**, mínimo `0`, máximo `100`, precisión `1`, unidad **Porcentaje**, marca **No controlable** (*Non Controllable*) |
   | 2 | **Range** ("Abarcar") | Idioma **Español**, nombre **`Tiempo despierto`**, mínimo `0`, máximo `60`, precisión `1`, unidad **Minutos** (si no hay, sin unidad). **No** marques No controlable |
   | 3 | **Temperature Sensor** ("Sensor de temperatura") | Sin configuración |

5. Guarda la plantilla. El portal pregunta si quieres crear un dispositivo con ella: puedes decir que sí y seguir con el paso 8.3.1.

### 8.3 Crear los dispositivos (una vez)

1. **Devices > Add Device**:
   - **Name:** `Calentador` (es el nombre que usa Alexa; escríbelo así).
   - **Device Type:** en *Dispositivos personalizados* (*Custom Devices*) elige la plantilla **Calentador**.
   - **Room:** la que quieras. Guarda.
2. (Recomendado) Otro dispositivo para el aviso de nivel bajo:
   - **Name:** `Nivel bajo`. **Device Type:** **Contact Sensor**. Guarda.
   - Queda *cerrado* con el nivel normal y se *abre* cuando el nivel baja de 25 %.
3. Si tenías el **Temperature Sensor** "Calentador" de la versión 2.3.0, **bórralo**: ya no se usa y ocupa uno de los 3 lugares gratis. Si ya tenías el **Contact Sensor** de la 2.3.0 (por ejemplo "Nivel del calentador"), **no lo borres**: sirve igual y conserva su Device ID.
4. Anota (sin compartirlos):
   - En **Credentials**: el **APP KEY** y el **APP SECRET**.
   - En cada dispositivo: su **Device ID** (24 caracteres).

### 8.4 Conectar el ESP32

1. Carga el firmware 2.4.1 (sección 5).
2. Desde una computadora o celular en la misma red, abre `http://calentador.local/alexa` (o `http://<IP>/alexa`).
3. Escribe el **APP KEY**, el **APP SECRET**, el **Device ID del dispositivo Calentador** y el **Device ID del sensor de nivel bajo**. Presiona **Guardar y reiniciar**.
4. Espera unos 20 segundos y vuelve a abrir la página: el estado debe decir **CONECTADA**, y en "Última temperatura" y "Último nivel" deben aparecer valores.
5. En el Monitor serie (115200) aparecen:
   `[ALEXA] Conectado a Sinric Pro (Alexa lista)`, `[ALEXA] Temperatura enviada: ...` y `[ALEXA] Nivel enviado: ... %`.

> **Las claves no se suben al repositorio ni se mandan por chat.** Se guardan solo en la memoria NVS del ESP32, y las páginas muestran solo el inicio del APP KEY.

### 8.5 Configurar la app Alexa (en el celular del dueño del Echo)

**Vincular Sinric Pro (una vez):**
1. Si en la app Alexa ya existía el **Calentador** de la versión 2.3.0, bórralo primero (**Dispositivos** > Calentador > engrane > **Eliminar**).
2. Abre la app **Amazon Alexa** > **Más** > **Skills y juegos**.
3. Busca **Sinric Pro** y toca **Activar para usar** (si ya estaba activada, no hace falta). Inicia sesión con la cuenta de sinric.pro y autoriza.
4. Di **"Alexa, descubre mis dispositivos"**. Deben aparecer **Calentador** y el sensor de nivel bajo.
5. Prueba: **"Alexa, ¿cuál es la temperatura del calentador?"** y **"Alexa, ¿cuál es el nivel del calentador?"**.

**Crear una rutina** (se repite para cada frase de la tabla de rutinas):
1. App Alexa > **Más** > **Rutinas** > **+**.
2. **Nombre de la rutina:** por ejemplo `Temperatura del agua`.
3. **Cuando esto ocurra** > **Voz** > escribe la frase **sin** "Alexa", por ejemplo `qué temperatura tiene el agua`. Guarda.
4. **Agregar acción** > **Personalizado** > escribe el comando que Alexa debe ejecutar (ver la tabla). Guarda.
5. Elige en qué Echo responde (o "El dispositivo con el que hablas") y **Guardar**.

| Rutina (frase de voz) | Acciones, en orden |
|---|---|
| `qué temperatura tiene el agua` | Personalizado: `cuál es la temperatura del calentador` |
| `qué tan lleno está el tanque` | Personalizado: `cuál es el nivel del calentador` |
| `cómo está el calentador` | Personalizado: `cuál es la temperatura del calentador`; Personalizado: `cuál es el nivel del calentador` |
| `despierta el calentador` | Personalizado: `pon el tiempo despierto del calentador en 15` |
| `despierta el calentador 5 minutos` (y 10, 30, 60) | Personalizado: `pon el tiempo despierto del calentador en 5` (10, 30, 60) |
| `duerme el calentador` | Personalizado: `pon el tiempo despierto del calentador en 0` |
| `en 2 minutos avísame la temperatura` (y 1, 5, 10, 15, 30) | Esperar: 2 minutos; Personalizado: `cuál es la temperatura del calentador` |
| `en 2 minutos avísame el nivel` (y 1, 5, 10, 15, 30) | Esperar: 2 minutos; Personalizado: `cuál es el nivel del calentador` |

**Aviso de nivel bajo (automático):**
1. **Rutinas** > **+** > **Cuando esto ocurra** > **Hogar digital** > **Nivel bajo** (o el nombre que tenga tu Contact Sensor) > **Abierto**.
2. **Agregar acción** > **Alexa dirá** > **Personalizado** > `El nivel del calentador está bajo`.
3. Elige el Echo donde se anuncia y guarda.

### 8.6 Si algo no funciona

| Síntoma | Qué revisar |
|---|---|
| `/alexa` dice SIN CONEXIÓN | Que las claves estén completas (APP SECRET de 73 caracteres) y que el ESP32 tenga internet |
| Alexa no encuentra el Calentador | Que la skill Sinric Pro esté activada con la **misma** cuenta; repetir "descubre mis dispositivos" |
| Alexa dice que el dispositivo no responde | Que el ESP32 esté encendido y `/alexa` diga CONECTADA |
| Alexa no entiende "cuál es el nivel del calentador" | Revisar que la capacidad Range "Nivel" tenga **Idioma Español** (Locale Spanish); si se cambió la plantilla, borrar el Calentador de la app Alexa y volver a descubrir |
| Alexa dice un dato viejo | Normal hasta 5 minutos en temperatura; revisar "Última temperatura" en `/alexa` |
| "pon el tiempo despierto..." no hace nada | Que el segundo Range se llame exactamente `Tiempo despierto` y **no** sea No controlable |
| Sinric no deja agregar más capacidades | El plan gratuito permite 3 por plantilla: deja solo las de la tabla 8.2 |
| Alexa dice la temperatura en grados Fahrenheit (por ejemplo 110 con 43 °C) | El ESP32 manda Celsius. En la app Alexa: **Dispositivos > Echo y Alexa >** el Echo **> Configuración > Unidades de medida > Temperatura: Celsius**, en cada Echo |
| Alexa dice un nivel que no cuadra (por ejemplo siempre 1 %) | Los dos Range de la plantilla quedaron en orden inverso: el primero debe ser **Nivel** y el segundo **Tiempo despierto** (tabla 8.2). Comparar con `lastLevel` en `/alexa/status` |

## 9. Puente Tuya (Smart Life) (en pausa)

> **En pausa.** El docente pidió que el sistema use **un solo ESP32**, así que el puente Tuya no forma parte de la versión actual. Se conservan el código y las instrucciones para retomarlo después; todo lo que sigue describe cómo funcionaba y cómo se probó.

### 9.1 Qué hace

El firmware del calentador no se puede conectar directo a la app de Tuya. Por eso se usa un **segundo ESP32**, el *puente Tuya*, programado con el paquete oficial **Tuya Open**:

1. El puente se empareja con la app **Smart Life** (Bluetooth + Wi-Fi de 2.4 GHz).
2. Cada 2 minutos pide los datos al calentador por la red de la casa: `http://<IP del calentador>/data?pasivo=1`. La consulta *pasiva* no impide que el calentador entre en reposo.
3. Publica la temperatura y el nivel en la nube de Tuya, y la app los muestra.

```
ESP32 del calentador  --(Wi-Fi de la casa, HTTP)-->  ESP32 puente  --(internet)-->  Nube de Tuya  -->  app Smart Life
```

> **Importante:** el puente y el calentador deben estar en la **misma red Wi-Fi**, y en `config_tuya.h` hay que escribir la **IP** del calentador. El puente **no** entiende `calentador.local` (Tuya Open no resuelve nombres mDNS).

### 9.2 Qué se necesita

| Cosa | Detalle |
|---|---|
| Un segundo ESP32 DevKit v1 | Sin sensores. Con un cargador USB de 5 V donde se va a quedar |
| Cable USB **de datos** | Uno de solo carga no deja programarlo |
| Computadora con Arduino IDE 2 | Para programarlo una vez |
| Una licencia de Tuya | UUID (20 caracteres) y AuthKey (32). **Una por ESP32. Es secreta: no se sube a GitHub ni se manda por chat** |
| La IP del calentador | Ver [9.5](#95-configurar-config_tuyah) |
| Celular con Smart Life | Con Bluetooth encendido y la cuenta del dueño de la casa |

### 9.3 Producto en la plataforma de Tuya (ya está hecho)

El producto ya existe en [platform.tuya.com](https://platform.tuya.com) y **no hay que volver a crearlo**: **Calentador solar ESP32**, PID `mb6pwuaddwdklhcz` (el PID no es secreto y ya viene en la plantilla). Categoría *Temp & Humidity Sensor*, TuyaOS, *Custom Solution*, protocolo Wi-Fi + Bluetooth LE. Todas sus funciones son *Report Only* (solo envían datos):

| DP | Identificador | Tipo | Qué lleva | Dónde se ve en Smart Life |
|---|---|---|---|---|
| 1 | `temp_current` (estándar) | Value, escala 1, °C | Temperatura del agua (45.6 °C se envía como 456) | **Temperatura** |
| 2 | `humidity_value` (estándar), nombre "Nivel del tanque" | Value 0 a 100, % | **Copia del nivel** del tanque | **Humedad actual** (ver la nota) |
| 101 | `nivel` | Value 0 a 100, % | Nivel del tanque | No se ve en el panel; sirve para automatizaciones |
| 102 | `nivel_bajo` | Bool | Verdadero si el nivel es menor a 25 % | No se ve en el panel; sirve para automatizaciones |

> **Nota sobre "Humedad actual":** el panel gratuito de la app ("Forest", de la categoría *Temp & Humidity Sensor*) solo dibuja temperatura y humedad, y no deja cambiar sus textos. Por eso el puente manda el nivel también al DP 2. **En Smart Life, el valor que dice "Humedad actual" es el nivel del tanque en %.** El mensaje de abajo ("Temperature very hot, Air slightly dry") lo pone el panel y no aplica a este proyecto.

**Licencias:** se obtuvieron gratis (2 por producto) en *Purchase > Order List > Debugging & Sample Order*. Para verlas: abre la orden, descarga la **License List** y guárdala solo en tu computadora. Marca en esa lista cuál licencia ya se usó, para no ponerla en dos ESP32.

### 9.4 Preparar Arduino IDE 2 (una sola vez)

1. **Archivo > Preferencias > URLs adicionales de gestor de placas**: toca el botón de la derecha y agrega, **en un renglón nuevo** (sin borrar las que ya estén):
   `https://github.com/tuya/arduino-tuyaopen/releases/download/global/package_tuya_open_index.json`
2. Toca **Aceptar**. Abre el **Gestor de placas** (segundo ícono de la izquierda), busca `tuya` e instala **Tuya Open** versión **1.2.6**.
   - La descarga es de casi **1 GB** (compiladores para varias placas). Con internet lento puede fallar con `context deadline exceeded`. Si pasa: cierra Arduino IDE, abre el archivo `C:\Users\<tu usuario>\.arduinoIDE\arduino-cli.yaml`, agrega al final estas dos líneas, guarda, abre el IDE y vuelve a darle **Instalar** (lo ya descargado no se pierde):
     ```yaml
     network:
         connection_timeout: 3600s
     ```
3. En **Herramientas > Placa > Tuya Open** elige **ESP32**. No es la "ESP32 Dev Module" de Espressif: la correcta tiene en *Herramientas* solo la opción *Upload Speed*.

### 9.5 Configurar `config_tuya.h`

1. Descarga el repositorio y copia la carpeta `PuenteTuya/` a tu carpeta de proyectos de Arduino (normalmente `Documentos\Arduino\`).
2. Dentro de `PuenteTuya/`, haz una **copia** de `config_tuya.ejemplo.h` y ponle de nombre **`config_tuya.h`**. Debe quedar en la misma carpeta que `PuenteTuya.ino`.
3. Abre `PuenteTuya.ino` en Arduino IDE. Arriba aparecen pestañas; entra a **`config_tuya.h`** y cambia **solo** estas tres líneas:

   | Línea | Qué escribir | Ejemplo |
   |---|---|---|
   | `TUYA_DEVICE_UUID` | El UUID de **una** licencia | `"uuid1234567890abcdef"` |
   | `TUYA_DEVICE_AUTHKEY` | La AuthKey **de la misma fila** | 32 letras y números |
   | `CALENTADOR_HOST` | La IP del calentador, **sin** `http://` ni `/` | `"192.168.1.75"` |

   Deja las comillas. Lo demás (PID, DP, intervalo) ya está listo. Guarda con **Ctrl+S**.
4. **Cómo saber la IP del calentador** (cualquiera de estas):
   - Desde una computadora en la misma red, abre `http://calentador.local/status` y busca `"ip":"..."`.
   - En el Monitor serie del calentador, al arrancar, sale `Servidor iniciado: abre http://<IP>`.
   - En la página del router, en la lista de dispositivos conectados.
5. **Reserva esa IP en el router** (DHCP estático / reserva de dirección). Si el router le cambia la IP al calentador, el puente deja de recibir datos y habría que volver a programarlo.

> `config_tuya.h` tiene la licencia: **no lo subas a GitHub**. El archivo `PuenteTuya/.gitignore` lo excluye, pero si subes archivos arrastrándolos en la página de GitHub, no lo arrastres.

### 9.6 Subir el firmware al ESP32

1. Conecta el ESP32 del puente con el cable de datos. En **Herramientas > Puerto** elige su COM.
2. Presiona **Subir** (flecha). Compilar y subir tarda unos 2 minutos. Termina bien cuando la salida dice `[INFO]: Flash write success.`
3. Abre el **Monitor serie** a **115200 baudios**. Debe aparecer:
   `[PUENTE] Esperando emparejamiento: agrega el dispositivo en Smart Life`
   Un mensaje `error enabling advertisement; rc=21` al arrancar es normal: el Bluetooth se recupera solo unas líneas después (`Start Adv`).

### 9.7 Emparejar en Smart Life (en la casa donde se va a quedar)

1. Conecta el puente a su cargador, **dentro de la casa** y con buena señal de Wi-Fi. El LED azul **parpadea**.
2. En el celular: activa el **Bluetooth**, abre **Smart Life** con la cuenta del dueño de la casa y toca **+ > Agregar dispositivo**.
3. Debe aparecer **Calentador solar ESP32**. Tócalo y elige la red Wi-Fi de la casa con su contraseña.
   - La red debe ser de **2.4 GHz**. Si el router tiene una sola red para 2.4 y 5 GHz, normalmente funciona igual. Si la app insiste, revisa en el router que la banda de 2.4 GHz esté activa.
4. Cuando termina, el LED queda **encendido fijo** y en el Monitor serie sale `[PUENTE] Conectado a Tuya`.
5. En menos de 2 minutos la app muestra **Temperatura** y **Humedad actual** (= nivel del tanque).

### 9.8 Quitarlo de una cuenta o cambiarlo de casa

- **Desde la app (recomendado):** abre el dispositivo en Smart Life, toca el **lápiz** (arriba a la derecha) y luego **Quitar dispositivo > Desconectar y borrar datos**. En unos 20 s el puente vuelve a modo emparejamiento (LED parpadeando).
- **Desde el ESP32:** mantén presionado el botón **BOOT** 3 segundos.
- Si cambias de casa o de router: cambia `CALENTADOR_HOST` por la IP del calentador en la red nueva, vuelve a subir el firmware y empareja otra vez.
- Cada vez que se agreguen o cambien funciones (DP) en la plataforma de Tuya, hay que **quitar y volver a emparejar** el puente: guarda la lista de funciones al emparejarse.

### 9.9 Mensajes del Monitor serie

| Mensaje | Qué significa |
|---|---|
| `[PUENTE] Esperando emparejamiento...` | Listo para agregarse en Smart Life |
| `[PUENTE] Conectado a Tuya` | Emparejado y conectado a la nube |
| `[PUENTE] temp=45.0 C  nivel=80 %` | Leyó al calentador correctamente |
| `dp rept out: {"2":80}` | Mandó un dato a la nube (aquí, el nivel al DP 2) |
| `[PUENTE] Falta la IP del calentador...` | `CALENTADOR_HOST` todavía dice `192.168.X.X` o `calentador.local`: escribe la IP |
| `DNS parser host calentador.local failed` | `CALENTADOR_HOST` tiene `calentador.local`: cámbialo por la IP |
| `[PUENTE] Sin respuesta de <IP> (error 2, ...)` | El calentador está apagado, en otra red o cambió de IP |
| `[PUENTE] temp=--  nivel=--` | Algo contestó en esa IP pero no es el calentador (IP equivocada) |
| `dpid 2 not found` | El puente tiene la lista de funciones vieja: quítalo de la app y vuelve a emparejarlo |

### 9.10 Probar sin el calentador (opcional)

Sirve para revisar el puente y la app antes de llevarlo a la casa. Se usa `PuenteTuya/simulador_calentador.ps1`, que hace que una computadora con Windows responda como si fuera el calentador (temperatura de 40 a 50 °C y nivel de 20 a 80 %).

1. Conecta la computadora y el celular a la **misma red** (puede ser el hotspot del celular en 2.4 GHz).
2. En la computadora, abre **PowerShell** y escribe `ipconfig`. Anota la **Dirección IPv4** del adaptador Wi-Fi.
3. Abre **PowerShell como administrador** (clic derecho > *Ejecutar como administrador*) y ejecuta (cambia la ruta si guardaste la carpeta en otro lugar):
   ```
   powershell -ExecutionPolicy Bypass -File "$HOME\Documents\Arduino\PuenteTuya\simulador_calentador.ps1"
   ```
   Debe decir `Simulador (HttpListener) escuchando en el puerto 80`. Si Windows pregunta por el firewall, permite el acceso. Deja la ventana abierta.
4. En `config_tuya.h` pon esa IP en `CALENTADOR_HOST`, sube el firmware y empareja el puente (9.7).
5. Al terminar la prueba: cierra PowerShell, **regresa `CALENTADOR_HOST` a la IP del calentador**, vuelve a subir el firmware y quita el puente de la app (9.8) si se va a emparejar con otra cuenta.
