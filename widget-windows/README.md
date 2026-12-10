# Widgets de Windows

Hay dos, los dos aparte de la app Delphi:

- **CalentadorEscritorio** (`WidgetCalentador.exe`): ventanita siempre visible con ícono en la bandeja del sistema. Es el que se comparte.
- **CalentadorWidget**: widget para el panel de Widgets de Windows 11 (en proceso).

## Widget de escritorio con ícono en la bandeja (CalentadorEscritorio)

- Muestra nivel (con los colores del widget de Android), temperatura, barra y hora de la última lectura.
- Arrastrar para moverla. **↻** lee ahora. **×** la oculta; sigue en la bandeja.
- Ícono en la bandeja: clic para mostrar u ocultar. Con clic derecho: Actualizar ahora, cambiar el ESP32, Regresar a la esquina, Iniciar con Windows y Salir. Al pasar el mouse muestra nivel y temperatura.
- Solo consulta `/data` (cada 15 s) mientras la ventanita está visible, para que el ESP32 pueda dormir.
- La primera vez toma la IP que se escribió en la app Delphi (`Documentos\monitor_calentador.ini`). Guarda sus ajustes en `%APPDATA%\CalentadorSolar\widget.json`.
- Para compartirlo en un solo `.exe` que no necesita instalar .NET:

  ```powershell
  dotnet publish CalentadorEscritorio -c Release -p:Platform=x64 -r win-x64 --self-contained true -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -p:EnableCompressionInSingleFile=true -o publicado
  ```

# Widget de Windows 11 (panel de Widgets)

Proveedor de widgets en C# (.NET 10 + Windows App SDK 1.8) que pone el **Calentador solar** en el panel de Widgets de Windows 11 (Win+W). Es un programa aparte; la app Delphi no cambia.

- Muestra nivel del tanque (con los mismos colores que el widget de Android), temperatura, una barra y la hora de la última lectura.
- Consulta `http://<ESP32>/data` cada 30 s, solo mientras el panel está abierto. Con el panel cerrado no consulta y el ESP32 puede dormir.
- Cada widget guarda su propio ESP32. Con dos calentadores se agregan dos widgets: uno con `calentador.local` y otro con `calentador2.local` (o sus IP). Se cambia con el botón **Cambiar ESP32** o en ··· > **Personalizar widget**.

## Instalar

1. Activa el **Modo de programador**: Configuración > Sistema > Para programadores. El paquete no está firmado y Windows solo lo acepta así.
2. Necesitas el Windows App Runtime 1.8 y el .NET 10 Desktop Runtime (vienen con Visual Studio).
3. Ejecuta:

   ```powershell
   powershell -ExecutionPolicy Bypass -File registrar.ps1
   ```

4. Abre el panel de Widgets (Win+W) > **+** > **Calentador solar**.

Para quitarlo: `Get-AppxPackage ITTJ.CalentadorSolarWidget | Remove-AppxPackage`.

## Probar sin el panel (VistaPrevia)

Abre `CalentadorWidget.slnx` en Visual Studio. El proyecto de inicio **VistaPrevia** dibuja la misma tarjeta, con las mismas plantillas y el mismo `DatosWidget.cs`, en una ventana normal (consulta cada 5 s). No necesita el Modo de programador. El perfil de arranque se elige junto al botón Start: `ESP32 falso (127.0.0.1:8787)`, `calentador.local` o `calentador2.local`.

## Archivos

- `CalentadorWidget/ProveedorCalentador.cs`: el proveedor (IWidgetProvider). Consulta al ESP32 y arma los datos de la tarjeta.
- `CalentadorWidget/Program.cs`: registra el servidor COM que abre el panel de Widgets.
- `CalentadorWidget/Plantillas/*.json`: diseño de la tarjeta (Adaptive Cards).
- `CalentadorWidget/AppxManifest.xml`: identidad del paquete y definición del widget.
