# Simulador del calentador para probar el Puente Tuya (solo pruebas).
# Responde en el puerto 80 a /data con temperatura (40 a 50 C) y nivel (20 a 80 %).
# Uso (README, seccion 9.10):
#   1. PowerShell como administrador (clic derecho > Ejecutar como administrador).
#   2. powershell -ExecutionPolicy Bypass -File "$HOME\Documents\Arduino\PuenteTuya\simulador_calentador.ps1"
#   3. En config_tuya.h, CALENTADOR_HOST = IPv4 de esta computadora (comando ipconfig).
#   4. Al terminar: Ctrl+C, y regresar CALENTADOR_HOST a la IP del calentador.
$n = 0
function Get-Json {
  $script:n++
  $temp = 40 + ($script:n % 5) * 2.5
  $nivel = 80 - ($script:n % 4) * 20
  return '{"temperatureC":' + $temp.ToString([Globalization.CultureInfo]::InvariantCulture) + ',"level":' + $nivel + ',"sensorOk":true}'
}

# Intento 1: HttpListener (comparte el puerto 80 con http.sys de Windows; requiere PowerShell como administrador)
$h = New-Object System.Net.HttpListener
$h.Prefixes.Add("http://+:80/data/")
try {
  $h.Start()
  Write-Host "Simulador (HttpListener) escuchando en el puerto 80. Ctrl+C para detener."
  while ($true) {
    $ctx = $h.GetContext()
    $json = Get-Json
    $b = [Text.Encoding]::ASCII.GetBytes($json)
    $ctx.Response.ContentType = "application/json"
    $ctx.Response.ContentLength64 = $b.Length
    $ctx.Response.OutputStream.Write($b, 0, $b.Length)
    $ctx.Response.Close()
    Write-Host (Get-Date -Format HH:mm:ss) $ctx.Request.RawUrl "->" $json
  }
} catch {
  Write-Host "HttpListener no pudo iniciar:" $_.Exception.Message
}

# Intento 2: TcpListener directo
$l = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Any, 80)
try { $l.Start() } catch {
  Write-Host "No se pudo abrir el puerto 80:" $_.Exception.Message
  Write-Host "Revisa quien lo usa con:  netstat -ano | findstr LISTENING | findstr :80"
  exit 1
}
Write-Host "Simulador (TcpListener) escuchando en el puerto 80. Ctrl+C para detener."
while ($true) {
  $c = $l.AcceptTcpClient()
  try {
    $s = $c.GetStream()
    $r = New-Object System.IO.StreamReader($s)
    $linea = $r.ReadLine()
    while (($x = $r.ReadLine()) -ne $null -and $x -ne "") { }
    $json = Get-Json
    $resp = "HTTP/1.1 200 OK`r`nContent-Type: application/json`r`nContent-Length: " + $json.Length + "`r`nConnection: close`r`n`r`n" + $json
    $b = [Text.Encoding]::ASCII.GetBytes($resp)
    $s.Write($b, 0, $b.Length)
    Write-Host (Get-Date -Format HH:mm:ss) $linea "->" $json
  } catch { Write-Host "Error:" $_.Exception.Message } finally { $c.Close() }
}
