using System.Collections.Concurrent;
using System.Runtime.InteropServices;
using System.Text.Json;
using System.Text.Json.Nodes;
using Microsoft.Windows.Widgets.Providers;

namespace CalentadorWidget;

// Proveedor del widget "Calentador solar" del panel de Widgets de Windows 11.
//
// Cada widget agregado guarda su propia dirección del ESP32 (CustomState), así
// se pueden tener dos: uno con calentador.local y otro con calentador2.local.
// Mientras el panel está abierto (Activate) consulta /data cada 30 s; con el
// panel cerrado no consulta, y el ESP32 puede dormir.
[ComVisible(true)]
[Guid("b5993ef0-7fb8-4b5a-a64f-9a5fdf04199b")]
public sealed class ProveedorCalentador : IWidgetProvider, IWidgetProvider2
{
    public static readonly ManualResetEvent SinWidgets = new(false);

    private static readonly TimeSpan INTERVALO = TimeSpan.FromSeconds(30);

    private sealed class Estado
    {
        public required string Id;
        public string Host = DatosWidget.HOST_POR_OMISION;
        public bool Activo;
        public bool Configurando;
        public Timer? Temporizador;
        public Lectura? UltimaLectura;
        public string? Aviso;
        public int Consultando;             // 0/1, evita consultas encimadas
    }

    private readonly ConcurrentDictionary<string, Estado> _widgets = new();

    public ProveedorCalentador()
    {
        // Recuperar los widgets que ya estaban agregados (si el proceso se reinició)
        foreach (var info in WidgetManager.GetDefault().GetWidgetInfos())
        {
            var ctx = info.WidgetContext;
            var e = new Estado { Id = ctx.Id, Host = DatosWidget.HostValido(info.CustomState) };
            _widgets[ctx.Id] = e;
            if (ctx.IsActive)
                Activar(e);
        }
    }

    // ---------------- IWidgetProvider ----------------

    public void CreateWidget(WidgetContext widgetContext)
    {
        var e = new Estado { Id = widgetContext.Id };
        _widgets[e.Id] = e;
        Dibujar(e);
        _ = ConsultarAsync(e);
    }

    public void DeleteWidget(string widgetId, string customState)
    {
        if (_widgets.TryRemove(widgetId, out var e))
            e.Temporizador?.Dispose();
        if (_widgets.IsEmpty)
            SinWidgets.Set();
    }

    public void OnActionInvoked(WidgetActionInvokedArgs args)
    {
        if (!_widgets.TryGetValue(args.WidgetContext.Id, out var e))
            return;

        switch (args.Verb)
        {
            case "refrescar":
                e.Aviso = "Actualizando...";
                Dibujar(e);
                _ = ConsultarAsync(e);
                break;

            case "configurar":
                e.Configurando = true;
                Dibujar(e);
                break;

            case "guardar":
                try
                {
                    var datos = JsonNode.Parse(args.Data) as JsonObject;
                    e.Host = DatosWidget.HostValido(datos?["host"]?.GetValue<string>());
                }
                catch (JsonException) { }
                e.Configurando = false;
                e.UltimaLectura = null;
                e.Aviso = "Conectando con " + e.Host + "...";
                Dibujar(e);
                _ = ConsultarAsync(e);
                break;

            case "cancelar":
                e.Configurando = false;
                Dibujar(e);
                break;
        }
    }

    public void OnWidgetContextChanged(WidgetContextChangedArgs args)
    {
        if (_widgets.TryGetValue(args.WidgetContext.Id, out var e))
            Dibujar(e);
    }

    public void Activate(WidgetContext widgetContext)
    {
        var e = _widgets.GetOrAdd(widgetContext.Id, id => new Estado { Id = id });
        Activar(e);
    }

    public void Deactivate(string widgetId)
    {
        if (_widgets.TryGetValue(widgetId, out var e))
        {
            e.Activo = false;
            e.Temporizador?.Dispose();
            e.Temporizador = null;
        }
    }

    // ---------------- IWidgetProvider2 ----------------

    // "Personalizar widget" en el menú ··· del widget
    public void OnCustomizationRequested(WidgetCustomizationRequestedArgs args)
    {
        if (_widgets.TryGetValue(args.WidgetContext.Id, out var e))
        {
            e.Configurando = true;
            Dibujar(e);
        }
    }

    // ---------------- lógica ----------------

    private void Activar(Estado e)
    {
        e.Activo = true;
        e.Temporizador?.Dispose();
        e.Temporizador = new Timer(_ => _ = ConsultarAsync(e), null, TimeSpan.Zero, INTERVALO);
    }

    private async Task ConsultarAsync(Estado e)
    {
        if (Interlocked.Exchange(ref e.Consultando, 1) == 1)
            return;
        try
        {
            e.UltimaLectura = await DatosWidget.LeerAsync(e.Host);
            e.Aviso = null;
        }
        catch (Exception)
        {
            e.Aviso = "Sin conexión con " + e.Host;
        }
        finally
        {
            Interlocked.Exchange(ref e.Consultando, 0);
        }

        if (_widgets.ContainsKey(e.Id))
            Dibujar(e);
    }

    private void Dibujar(Estado e)
    {
        JsonObject datos;
        string plantilla;

        if (e.Configurando)
        {
            plantilla = Plantilla("configurar.json");
            datos = new JsonObject { ["host"] = e.Host };
        }
        else
        {
            plantilla = Plantilla("calentador.json");
            datos = DatosWidget.Construir(e.Host, e.UltimaLectura, e.Aviso);
        }

        var opciones = new WidgetUpdateRequestOptions(e.Id)
        {
            Template = plantilla,
            Data = datos.ToJsonString(),
            CustomState = e.Host,
        };
        try
        {
            WidgetManager.GetDefault().UpdateWidget(opciones);
        }
        catch (Exception)
        {
            // El widget pudo haberse quitado mientras tanto.
        }
    }

    private static readonly ConcurrentDictionary<string, string> CachePlantillas = new();

    private static string Plantilla(string archivo) =>
        CachePlantillas.GetOrAdd(archivo, a =>
            File.ReadAllText(Path.Combine(AppContext.BaseDirectory, "Plantillas", a)));
}
