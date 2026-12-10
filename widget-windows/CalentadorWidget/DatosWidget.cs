using System;
using System.Threading.Tasks;
using System.Globalization;
using System.Net.Http;
using System.Text.Json;
using System.Text.Json.Nodes;

namespace CalentadorWidget;

// Lectura del ESP32 y armado de los datos de la tarjeta. Lo usan el proveedor
// del panel de Widgets y el proyecto VistaPrevia, así los dos muestran lo mismo.
public sealed record Lectura(double Nivel, double? Temp, string Estado, DateTime Hora);

public static class DatosWidget
{
    public const string HOST_POR_OMISION = "calentador.local";

    private static readonly HttpClient Http = new() { Timeout = TimeSpan.FromSeconds(5) };

    public static string HostValido(string? texto)
    {
        var h = (texto ?? "").Trim();
        if (h.StartsWith("http://", StringComparison.OrdinalIgnoreCase)) h = h[7..];
        h = h.TrimEnd('/');
        return h.Length == 0 ? HOST_POR_OMISION : h;
    }

    // GET http://<host>/data. Lanza excepción si no hay respuesta válida.
    public static async Task<Lectura> LeerAsync(string host)
    {
        string cuerpo = await Http.GetStringAsync($"http://{host}/data");
        using var doc = JsonDocument.Parse(cuerpo);
        var r = doc.RootElement;
        string estado = r.TryGetProperty("state", out var s) && s.ValueKind == JsonValueKind.String
            ? s.GetString() ?? "" : "";
        return new Lectura(Numero(r, "level") ?? 0, Numero(r, "temperatureC"), estado, DateTime.Now);
    }

    private static double? Numero(JsonElement r, string nombre) =>
        r.TryGetProperty(nombre, out var v) && v.ValueKind == JsonValueKind.Number
            ? v.GetDouble() : null;

    // Colores con nombre de Adaptive Cards (mismos rangos que el widget de Android)
    public static string ColorNivel(double nivel) =>
        nivel <= 0 ? "Attention" : nivel < 50 ? "Warning" : nivel < 80 ? "Accent" : "Good";

    public static string Barra(double nivel)
    {
        int llenos = (int)Math.Round(Math.Clamp(nivel, 0, 100) / 10);
        return new string('█', llenos) + new string('░', 10 - llenos);
    }

    // Datos para Plantillas/calentador.json
    public static JsonObject Construir(string host, Lectura? l, string? aviso)
    {
        string hora = l?.Hora.ToString("HH:mm") ?? "";
        string info;
        if (aviso != null)
            info = l != null ? $"{aviso} · última {hora}" : aviso;
        else if (l != null)
            info = $"Actualizado {hora}" + (l.Estado.Length > 0 ? $" · {l.Estado}" : "");
        else
            info = "Sin datos";

        return new JsonObject
        {
            ["titulo"] = "Calentador solar · " + host,
            ["nivel"] = l != null
                ? Math.Round(l.Nivel).ToString(CultureInfo.InvariantCulture) + "%" : "--%",
            ["colorNivel"] = l != null ? ColorNivel(l.Nivel) : "Default",
            ["temp"] = l?.Temp is double t
                ? t.ToString("0.0", CultureInfo.InvariantCulture) + " °C" : "-- °C",
            ["barra"] = l != null ? Barra(l.Nivel) : new string('░', 10),
            ["info"] = info,
        };
    }
}
