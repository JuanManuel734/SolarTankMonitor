# Registra (o vuelve a registrar) el widget "Calentador solar" en Windows 11.
# Requiere el Modo de programador: Configuracion > Sistema > Para programadores.
# Uso:  powershell -ExecutionPolicy Bypass -File registrar.ps1
$ErrorActionPreference = 'Stop'
$proyecto = Join-Path $PSScriptRoot 'CalentadorWidget'
$salida   = Join-Path $proyecto 'bin\Release\net10.0-windows10.0.19041.0\win-x64'

dotnet build (Join-Path $proyecto 'CalentadorWidget.csproj') -c Release -nologo -v q
if ($LASTEXITCODE -ne 0) { throw 'La compilacion fallo.' }

# Cerrar el proveedor si esta corriendo, para poder reemplazarlo
Get-Process CalentadorWidget -ErrorAction SilentlyContinue | Stop-Process -Force

Add-AppxPackage -Register (Join-Path $salida 'AppxManifest.xml') -ForceApplicationShutdown
Write-Host 'Listo. Abre el panel de Widgets (Win+W) > + Agregar widgets > Calentador solar.'
