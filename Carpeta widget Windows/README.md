# Widget de escritorio para Windows (RAD Studio)

Ventanita siempre visible con el **nivel del tanque**, la **temperatura** y la **hora de la última lectura**, más un **ícono en la bandeja del sistema**. Es una app aparte de la app principal (`app/`), hecha en **RAD Studio 12 (Delphi, FireMonkey)** para Windows.

## Usarlo

1. Abre `WidgetCalentador.exe`. No se instala. Si Windows muestra "Windows protegió su PC", elige **Más información > Ejecutar de todas formas**.
2. Aparece la ventanita abajo a la derecha y el ícono junto al reloj (puede estar dentro de la flechita **^**).
3. Clic derecho en el ícono > **ESP32: … (cambiar...)** y escribe la IP del ESP32 (o `calentador.local`). La primera vez toma la IP que se escribió en la app principal.
4. Opcional: en el mismo menú, **Iniciar con Windows**.

| Acción | Qué hace |
|---|---|
| Arrastrar la ventanita | La mueve |
| **↻** | Lee al ESP32 en ese momento |
| **×** | Oculta la ventanita (sigue en la bandeja) |
| Clic en el ícono de la bandeja | Muestra u oculta la ventanita |
| Clic derecho en el ícono | Actualizar ahora, cambiar el ESP32, regresar a la esquina, iniciar con Windows y salir |

- Consulta `http://<ESP32>/data` cada 15 s, **solo mientras la ventanita está visible**, para que el ESP32 pueda entrar en reposo.
- La computadora debe estar en la misma red que el ESP32.
- Guarda sus ajustes en `%APPDATA%\CalentadorSolar\widget.json` (los mismos que la versión en C# de `widget-windows/`).

## Compilarlo en RAD Studio

1. Abre `WidgetCalentador.dproj` en RAD Studio 12 (Community sirve).
2. Plataforma **Windows 32-bit** y presiona **Shift+F9** (Build). El `.exe` queda en esta misma carpeta.

| Archivo | Contenido |
|---|---|
| `WidgetCalentador.dpr` / `.dproj` | Proyecto. Una sola instancia abierta a la vez |
| `uWidgetWin.pas` | La ventanita (sin bordes, siempre encima, colores del widget de Android) |
| `uControlador.pas` | Consultas al ESP32 (`THTTPClient` en segundo plano), ícono y menú de la bandeja (`Shell_NotifyIcon`), ajustes e "Iniciar con Windows" |
| `WidgetCalentador.ico` | Ícono del programa |
| `IconoWidget.rc` / `.res` | Ícono de la bandeja. El `.res` ya va compilado porque `brcc32` no acepta íconos PNG; si cambias el ícono, regenéralo con `cgrc IconoWidget.rc` |
| `WidgetCalentador.exe` | Programa ya compilado (Win32) |

Puede abrirse al mismo tiempo que la versión en C# (`widget-windows/CalentadorEscritorio`): cada una tiene su propio candado de instancia y su propia entrada de "Iniciar con Windows".
