# SolarTankMonitor · Monitor del calentador solar

Sistema de monitoreo de **temperatura y nivel de agua** para un calentador solar doméstico. Usa una sonda SHNGki de 4 hilos (montaje lateral), un ESP32 DevKit v1, una **app multiplataforma** (Windows y Android) hecha en Delphi/FireMonkey, **páginas web** servidas por el propio ESP32, **Alexa** (por medio de Sinric Pro) y la app **Tuya Smart / Smart Life** (por medio de un segundo ESP32, el *puente Tuya*).

Equipo: Rodríguez Martínez Alan Mitchel · Segura Ortiz Juan Manuel · Castañón Haro Jesús Isaac
Instituto Tecnológico de Tlajomulco, Ingeniería en Sistemas Computacionales.

## Guía rápida para revisar el proyecto

**Novedades de la versión 2.3.0**
- **Alexa** por medio de Sinric Pro: el calentador aparece como sensor de temperatura y, opcionalmente, como sensor de "nivel bajo". Las claves se escriben en la página nueva `/alexa` y se guardan en el ESP32; **no van en el código** (ver [8. Alexa](#8-alexa-sinric-pro)).
- **Ajuste de temperatura** de un punto en la página Calibración: se escribe lo que marca el termómetro de referencia y el ESP32 guarda la corrección.
- **Puente Tuya**: firmware para un segundo ESP32 que publica la temperatura y el nivel en la app Smart Life (ver [9. Puente Tuya](#9-puente-tuya-smart-life)).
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
2. Usa la carpeta `SolarTankMonitor_v2_3_0/` **completa**: contiene `SolarTankMonitor_v2_3_0.ino` y `paginas_web.h`, y los dos deben quedar juntos en la misma carpeta. Si solo se descarga el `.ino`, no compila.

**2. Cargar el firmware al ESP32**
1. En Arduino IDE 2, instala el soporte para **esp32 (Espressif Systems) versión 3.x** y las librerías **WiFiManager (tzapu)**, **SinricPro**, **ArduinoJson 7** y **WebSockets (Markus Sattler)**.
2. Abre `SolarTankMonitor_v2_3_0/SolarTankMonitor_v2_3_0.ino`. Deben aparecer dos pestañas: el `.ino` y `paginas_web.h`.
3. Elige la placa **ESP32 Dev Module**, en *Herramientas > Partition Scheme* elige **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**, elige el puerto **COMx** y presiona **Subir**.
4. Conéctate a la red **SolarTank-Config** (contraseña `12345678`), abre `http://192.168.4.1` y elige la red Wi-Fi.

Los pasos detallados están en [5. Cargar el firmware](#5-cargar-el-firmware).

**3. Revisar las páginas web**
1. Abre el Monitor serie a 115200 baudios y copia la IP que muestra.
2. Desde un navegador **en la misma red**, abre esa IP o `http://calentador.local`.
3. Recorre el menú: **Inicio, Monitor, Calibración, Energía, WiFi y Alexa**. Qué revisar en cada una está en [6. Prueba rápida](#6-prueba-rápida).

**4. Revisar la app**
- **Android:** instala `Monitor tanque solar.apk` (está en la raíz del repositorio), escribe la IP del ESP32 y presiona **Monitorear**. Después agrega el widget **Calentador solar** desde la pantalla de inicio.
  - Si Android no deja instalarlo porque ya hay una versión anterior de la app, desinstálala primero: cada computadora firma el APK con una clave distinta.
- **Windows:** abre `app/MonitorCalentador.dproj` en RAD Studio 13 (Community) y ejecútalo con la plataforma *Windows 32-bit*.

Más detalles en [7. App](#7-app-rad-studio-multi-device-application).

**5. Alexa y Tuya**
- **Alexa:** crea los dispositivos en sinric.pro y escribe sus claves en la página `/alexa` del ESP32 ([8. Alexa](#8-alexa-sinric-pro)).
- **Tuya / Smart Life:** carga el firmware `PuenteTuya/` en un segundo ESP32 y agrégalo en la app Smart Life ([9. Puente Tuya](#9-puente-tuya-smart-life)).

## Estructura del repositorio

```
SolarTankMonitor_v2_3_0/
├── SolarTankMonitor_v2_3_0.ino Firmware del ESP32 v2.3.0 (lectura, API JSON, reposo, servidor web, Alexa)
└── paginas_web.h               HTML/CSS/JS de las páginas web (se compila junto con el .ino)
PuenteTuya/
├── PuenteTuya.ino              Firmware del segundo ESP32 (publica los datos en Tuya / Smart Life)
├── config_tuya.ejemplo.h       Plantilla de configuración (PID, licencia, DP). Copiar como config_tuya.h
└── appConfig.json              Versión del firmware (la pide el paquete Tuya Open)
app/
├── MonitorCalentador.dpr/.dproj  Proyecto Delphi (Multi-Device Application)
├── uPrincipal.pas / .fmx         Lógica e interfaz de la app
├── iconos/                       Logotipo (logo.svg), iconos de Android, pantallas de carga y .ico de Windows
├── widget/                       Widget de Android: código Java, .jar compilado y recursos (res/)
└── AndroidManifest.template.xml  Plantilla del manifiesto (permite HTTP en red local)
Monitor tanque solar.apk         App compilada para Android (incluye el widget)
Guia_Uso_App_y_Web.pdf           Guía de uso de la app y de las páginas web
Guia_Cambio_IP_ESP32.pdf         Guía para cambiar la IP del ESP32
docs/
├── Manual_Tecnico_CalentadorSolar.docx  Diagramas, circuito, construcción y software
└── Manual_Usuario_CalentadorSolar.docx  Instalación paso a paso y uso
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
| Vacío seco (09:27–09:30) | ~3399 | 4 % |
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
| REPOSO | 80 MHz (fijo) | Siempre encendido (`WIFI_PS_NONE`) | No lee |

- **Cuándo entra en reposo:** tras 60 s sin peticiones (`IDLE_TIMEOUT_MS`), o con `/sleep`.
- **Cómo se despierta:** con **cualquier petición HTTP**. Se atiende de inmediato porque el Wi-Fi nunca se apaga. Con `/wake?min=N` además se mantiene activo N minutos.
- **Por qué no se usa modem sleep ni light sleep:** se probó apagar el radio entre beacons y el ESP32 dejaba de responder bien a las páginas web. Por eso el Wi-Fi se queda siempre encendido.
- **Por qué el CPU ya no cambia de frecuencia (v2.2.1):** en la v2.2.0 el CPU bajaba de 240 a 80 MHz con `setCpuFrequencyMhz()` con el Wi-Fi encendido, y el ESP32 dejaba de responder después de entrar en reposo. Ahora se fija a 80 MHz una sola vez en `setup()`, antes de iniciar el Wi-Fi (`CPU_FREQ_MHZ`), y el reposo solo deja de leer los sensores.

## 3. API JSON del ESP32

| Ruta | Función |
|---|---|
| `/data` | Lecturas: `adc`, `voltage`, `level`, `levelRaw`, `temperatureC`, `temperatureRaw` (sin ajuste), `state`, `awakeRemaining`, `uptime` |
| `/data?pasivo=1` | Igual, pero **no cuenta como actividad** (no despierta al ESP32). La usa el puente Tuya |
| `/status` | Firmware, estado, modo de reposo (`sleepMode`), SSID, IP, MAC, gateway, máscara, nombre mDNS (`mdns`), RSSI, calibración, `tempOffset`, `alexaConfigured`, `alexaConnected`, `uptime` |
| `/wake?min=5` | Despierta y mantiene activo N minutos (máximo 60) |
| `/sleep` | Reposo inmediato |
| `/calibrate?point=empty\|full\|default` | Guarda el ADC actual como vacío o lleno, o restaura los valores por defecto (3400 / 2449). Se guarda en NVS. |
| `/calibrate?point=temp&ref=55` | Ajusta la temperatura para que marque 55 °C (máximo ±15 °C de corrección). Se guarda en NVS |
| `/calibrate?point=tempreset` | Quita el ajuste de temperatura |
| `/resetwifi` | Borra la red guardada y reinicia en modo configuración |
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
2. En *Herramientas > Placa > Gestor de placas*, instala **esp32** (Espressif Systems) **versión 3.x** (probado con 3.3.13). Si tienes una 2.x, actualízala: SinricPro no compila con la 2.x.
3. En *Herramientas > Administrar bibliotecas*, instala:
   - **WiFiManager** (tzapu)
   - **SinricPro** (Sinric Pro), 5.x
   - **ArduinoJson** (Benoit Blanchon), **7.x**. La 6.x no sirve con SinricPro 5.x
   - **WebSockets** (Markus Sattler), 2.4 o mayor

**Cargar:**
1. Abre `SolarTankMonitor_v2_3_0/SolarTankMonitor_v2_3_0.ino`. Deben aparecer dos pestañas: el `.ino` y `paginas_web.h`. La carpeta y el `.ino` deben llamarse igual.
2. Elige la placa **ESP32 Dev Module**.
3. En *Herramientas > Partition Scheme* elige **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**. Con el esquema por defecto aparece "text section exceeds available space": con Alexa el programa ocupa ~1.35 MB. Cambiar el esquema no borra la calibración ni la red guardada.
4. Elige el puerto **COMx** y presiona **Subir**. Si se queda en "Connecting…", mantén presionado **BOOT**.
5. Con la sonda nueva, repite la calibración de vacío y lleno en `/calibracion`.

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
  - También se puede instalar a mano el APK de `app\MonitorCalentador\bin\MonitorCalentador.apk` (o el `Monitor tanque solar.apk` de la raíz del repositorio).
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

## 8. Alexa (Sinric Pro)

Sinric Pro es un servicio gratuito (hasta 3 dispositivos) que funciona como puente entre Alexa y el ESP32. El ESP32 abre una conexión segura hacia `ws.sinric.pro` (no hay que abrir puertos en el router).

**Crear los dispositivos (una vez):**
1. En sinric.pro crea una cuenta.
2. En **Devices > Add Device** crea un **Temperature Sensor** llamado *Calentador*.
3. (Opcional) Crea un **Contact Sensor** llamado *Nivel del calentador*: queda *cerrado* con el nivel normal y se *abre* cuando el nivel baja del porcentaje configurado (25 % por defecto).
4. En **Credentials** copia el APP KEY y el APP SECRET; en cada dispositivo, su Device ID.

**Conectar el ESP32:** abre `http://calentador.local/alexa` (o la IP), escribe las claves y presiona **Guardar y reiniciar**. El estado debe cambiar a **CONECTADA**. En el Monitor serie aparece `[ALEXA] Conectado a Sinric Pro`.

**Alexa:** en la app Amazon Alexa, *Más > Skills y juegos*, busca **Sinric Pro**, actívala con tu cuenta de sinric.pro y di "Alexa, descubre mis dispositivos".

- La temperatura se envía 15 s después de conectarse y luego cada 5 minutos (Sinric Pro acepta como máximo un evento de sensor por minuto).
- El aviso de nivel se envía al conectarse y cada vez que cambia. Sirve para crear una rutina de Alexa ("cuando *Nivel del calentador* se abra, anunciar...").
- **Las claves no deben subirse al repositorio**: se guardan solo en la memoria NVS del ESP32, y las páginas muestran solo el inicio del APP KEY.

## 9. Puente Tuya (Smart Life)

Tuya no tiene una forma oficial de conectar el firmware del calentador (core de Espressif) a su app. Por eso se usa un **segundo ESP32** con el paquete oficial **Tuya Open**: se vincula con la app Smart Life y, cada 2 minutos, lee `http://calentador.local/data?pasivo=1` y publica los datos como funciones (DP) del producto de Tuya.

**Producto en la Tuya Developer Platform (una vez, en iot.tuya.com):**
El producto ya está creado: **Calentador solar ESP32**, PID `mb6pwuaddwdklhcz` (el PID no es secreto y ya viene en la plantilla de configuración). Se hizo así:
1. *Create Product* → categoría **Temp & Humidity Sensor** → **TuyaOS** → **Custom Solution** → protocolo **WiFi-Bluetooth**, alimentación estándar.
2. Funciones (todas *Report Only*):
   - DP 1 `temp_current` (estándar de la categoría): Value, escala 1 (décimas de °C), unidad °C. Ahí va la temperatura del agua
   - DP 101 `nivel` (personalizada): Value, 0 a 100, escala 0, unidad %
   - DP 102 `nivel_bajo` (personalizada): Bool
3. Panel de la app: panel público gratuito "森林" de *Temp & Humidity Sensor U2*.
4. Hardware: TuyaOS, módulo T5-E1 (solo para obtener licencias) y **2 códigos de autorización gratuitos**. La licencia (UUID y AuthKey) está en la lista de licencias de la cuenta. **Una licencia por ESP32; es secreta y no se sube al repositorio.**

**Preparar Arduino IDE 2 para el puente:**
1. En *Preferencias*, agrega la URL de placas `https://github.com/tuya/arduino-tuyaopen/releases/download/global/package_tuya_open_index.json`.
2. En el Gestor de placas instala **Tuya Open** (probado con 1.2.6) y elige la placa **ESP32** (de Tuya Open, no la de Espressif).

**Cargar:**
1. En `PuenteTuya/`, copia `config_tuya.ejemplo.h` como **`config_tuya.h`** y escribe solo la **licencia** (UUID y AuthKey); el PID y los DP ya vienen llenos. **No subas `config_tuya.h` al repositorio** (`PuenteTuya/.gitignore` lo excluye).
2. Abre `PuenteTuya/PuenteTuya.ino` y súbelo.
3. En la app **Smart Life**, toca **+ > Agregar dispositivo**: con el Bluetooth del teléfono encendido debe aparecer el puente. Agrégalo con la red Wi-Fi (2.4 GHz) de la casa.
4. El LED azul parpadea mientras espera el emparejamiento y queda encendido al conectarse. Mantener **BOOT** 3 s desvincula el puente para volver a emparejarlo.

- El puente y el calentador deben estar en la **misma red**. Si `calentador.local` no funciona en el router, pon la IP fija del calentador en `CALENTADOR_HOST`.
- Los datos se publican al cambiar (0.2 °C o más, cualquier cambio de nivel) y se reenvían completos cada 30 minutos.
