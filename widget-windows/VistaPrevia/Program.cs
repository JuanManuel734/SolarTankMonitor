using System.IO;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Threading;
using AdaptiveCards;
using AdaptiveCards.Rendering.Wpf;
using CalentadorWidget;

namespace VistaPrevia;

// Ventana que imita una tarjeta del panel de Widgets (tamaño mediano) y la
// llena igual que el proveedor real. Argumento opcional: host del ESP32
// (por omisión calentador.local; para el ESP32 falso: 127.0.0.1:8787).
public static class Program
{
    [STAThread]
    public static void Main(string[] args)
    {
        var app = new Application();
        app.Run(new Ventana(args.Length > 0 ? args[0] : null));
    }
}

public sealed class Ventana : Window
{
    private static readonly TimeSpan INTERVALO = TimeSpan.FromSeconds(5);

    private readonly AdaptiveCardRenderer _renderer = new();
    private readonly Border _tarjeta;
    private readonly TextBlock _estado;
    private readonly DispatcherTimer _timer;

    private string _host;
    private Lectura? _lectura;
    private string? _aviso;
    private bool _configurando;
    private int _consultas;

    public Ventana(string? host)
    {
        _host = DatosWidget.HostValido(host);
        Title = "Vista previa · widget Calentador solar";
        Width = 420;
        Height = 360;
        WindowStartupLocation = WindowStartupLocation.CenterScreen;
        Background = new SolidColorBrush(Color.FromRgb(0xE9, 0xEE, 0xF5));   // fondo del panel

        _tarjeta = new Border
        {
            Width = 300,
            MinHeight = 152,
            CornerRadius = new CornerRadius(8),
            Background = Brushes.White,
            Padding = new Thickness(4),
            HorizontalAlignment = HorizontalAlignment.Center,
            Margin = new Thickness(0, 24, 0, 8),
        };
        _estado = new TextBlock
        {
            Foreground = Brushes.Gray,
            FontSize = 11,
            HorizontalAlignment = HorizontalAlignment.Center,
            TextWrapping = TextWrapping.Wrap,
            Margin = new Thickness(12, 0, 12, 0),
        };
        var panel = new StackPanel();
        panel.Children.Add(_tarjeta);
        panel.Children.Add(_estado);
        Content = panel;

        _timer = new DispatcherTimer { Interval = INTERVALO };
        _timer.Tick += async (_, _) => await ConsultarAsync();
        Loaded += async (_, _) => { Dibujar(); _timer.Start(); await ConsultarAsync(); };
    }

    private async Task ConsultarAsync()
    {
        try
        {
            _lectura = await DatosWidget.LeerAsync(_host);
            _aviso = null;
        }
        catch (Exception)
        {
            _aviso = "Sin conexión con " + _host;
        }
        _consultas++;
        Dibujar();
    }

    private void Dibujar()
    {
        string archivo;
        JsonObject datos;
        if (_configurando)
        {
            archivo = "configurar.json";
            datos = new JsonObject { ["host"] = _host };
        }
        else
        {
            archivo = "calentador.json";
            datos = DatosWidget.Construir(_host, _lectura, _aviso);
        }

        string plantilla = File.ReadAllText(Path.Combine(AppContext.BaseDirectory, "Plantillas", archivo));
        string json = AdaptarParaWpf(Enlazar(plantilla, datos));

        try
        {
            var card = AdaptiveCard.FromJson(json).Card;
            var rc = _renderer.RenderCard(card);
            rc.OnAction += (_, e) => Accion(e.Action, rc);
            _tarjeta.Child = rc.FrameworkElement;
        }
        catch (Exception ex)
        {
            _tarjeta.Child = new TextBlock { Text = "Error en la plantilla: " + ex.Message, TextWrapping = TextWrapping.Wrap };
        }

        _estado.Text = $"Datos: {datos.ToJsonString()}\nConsultas a {_host}: {_consultas} (cada {INTERVALO.TotalSeconds:0} s)";
    }

    private void Accion(AdaptiveAction accion, RenderedAdaptiveCard rc)
    {
        if (accion is not AdaptiveSubmitAction sub)
            return;
        string verbo = JsonNode.Parse(sub.DataJson ?? "{}")?["verb"]?.GetValue<string>() ?? "";
        switch (verbo)
        {
            case "refrescar":
                _aviso = "Actualizando...";
                Dibujar();
                _ = ConsultarAsync();
                break;
            case "configurar":
                _configurando = true;
                Dibujar();
                break;
            case "guardar":
                rc.UserInputs.AsDictionary().TryGetValue("host", out var nuevo);
                _host = DatosWidget.HostValido(nuevo);
                _configurando = false;
                _lectura = null;
                _aviso = "Conectando con " + _host + "...";
                Dibujar();
                _ = ConsultarAsync();
                break;
            case "cancelar":
                _configurando = false;
                Dibujar();
                break;
        }
    }

    // Enlace sencillo de ${campo}: en las plantillas todos van dentro de cadenas.
    private static string Enlazar(string plantilla, JsonObject datos) =>
        Regex.Replace(plantilla, @"\$\{(\w+)\}", m =>
        {
            string valor = datos[m.Groups[1].Value]?.GetValue<string>() ?? "";
            string escapado = JsonSerializer.Serialize(valor);
            return escapado[1..^1];
        });

    // El renderizador WPF no conoce Action.Execute (lo usa el panel de Widgets):
    // aquí se cambia por Action.Submit con el verbo en sus datos.
    private static string AdaptarParaWpf(string json)
    {
        json = Regex.Replace(json, "\"type\":\\s*\"Action.Execute\"", "\"type\": \"Action.Submit\"");
        json = Regex.Replace(json, "\"verb\":\\s*\"(\\w+)\"", "\"data\": { \"verb\": \"$1\" }");
        json = Regex.Replace(json, ",\\s*\"associatedInputs\":\\s*\"\\w+\"", "");
        json = Regex.Replace(json, "\"version\":\\s*\"1.5\"", "\"version\": \"1.3\"");
        return json;
    }
}
