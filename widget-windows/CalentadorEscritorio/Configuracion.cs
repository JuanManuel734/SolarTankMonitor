using System;
using System.IO;
using System.Text.Json;
using CalentadorWidget;
using Microsoft.Win32;

namespace CalentadorEscritorio;

// Ajustes del widget en %APPDATA%\CalentadorSolar\widget.json
public sealed class Configuracion
{
    public string Host { get; set; } = "";
    public double? X { get; set; }
    public double? Y { get; set; }
    public bool Visible { get; set; } = true;

    private static readonly string Carpeta =
        Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "CalentadorSolar");
    private static readonly string Archivo = Path.Combine(Carpeta, "widget.json");

    public static Configuracion Cargar()
    {
        Configuracion c;
        try
        {
            c = File.Exists(Archivo)
                ? JsonSerializer.Deserialize<Configuracion>(File.ReadAllText(Archivo)) ?? new()
                : new();
        }
        catch (Exception)
        {
            c = new();
        }

        // Primera vez: usar la IP que ya se escribió en la app Delphi, si hay
        if (string.IsNullOrWhiteSpace(c.Host))
            c.Host = HostDeLaApp() ?? DatosWidget.HOST_POR_OMISION;
        c.Host = DatosWidget.HostValido(c.Host);
        return c;
    }

    public void Guardar()
    {
        try
        {
            Directory.CreateDirectory(Carpeta);
            File.WriteAllText(Archivo, JsonSerializer.Serialize(this, new JsonSerializerOptions { WriteIndented = true }));
        }
        catch (Exception)
        {
            // Si no se puede guardar, el widget sigue funcionando con lo que hay.
        }
    }

    // Lee Host= de Documentos\monitor_calentador.ini (lo guarda la app Delphi)
    private static string? HostDeLaApp()
    {
        try
        {
            string ini = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),
                "monitor_calentador.ini");
            if (!File.Exists(ini))
                return null;
            foreach (var linea in File.ReadAllLines(ini))
            {
                if (linea.StartsWith("Host=", StringComparison.OrdinalIgnoreCase))
                {
                    string h = linea[5..].Trim();
                    return h.Length > 0 ? h : null;
                }
            }
        }
        catch (Exception) { }
        return null;
    }

    // ---- Iniciar con Windows (HKCU\...\Run) ----

    private const string CLAVE_RUN = @"Software\Microsoft\Windows\CurrentVersion\Run";
    private const string NOMBRE_RUN = "WidgetCalentadorSolar";

    public static bool IniciaConWindows
    {
        get
        {
            using var k = Registry.CurrentUser.OpenSubKey(CLAVE_RUN);
            return k?.GetValue(NOMBRE_RUN) is string;
        }
        set
        {
            using var k = Registry.CurrentUser.CreateSubKey(CLAVE_RUN);
            if (value)
                k.SetValue(NOMBRE_RUN, $"\"{Environment.ProcessPath}\"");
            else
                k.DeleteValue(NOMBRE_RUN, false);
        }
    }
}
