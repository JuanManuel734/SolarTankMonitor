using System;
using System.Drawing;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Threading;
using CalentadorWidget;
using Forms = System.Windows.Forms;

namespace CalentadorEscritorio;

// Widget de escritorio del calentador solar (app aparte de la app Delphi).
// Vive en la bandeja del sistema; desde ahí se muestra/oculta la ventanita,
// se cambia el ESP32 y se elige si arranca con Windows.
//
// Solo consulta al ESP32 mientras la ventanita está visible (y cuando se pide
// "Actualizar ahora"), para que el ESP32 pueda dormir el resto del tiempo.
public static class Program
{
    [STAThread]
    public static void Main()
    {
        using var mutex = new Mutex(true, "WidgetCalentadorSolar_UnaInstancia", out bool primera);
        if (!primera)
            return;     // ya está abierto (en la bandeja)

        var app = new Application { ShutdownMode = ShutdownMode.OnExplicitShutdown };
        var controlador = new Controlador(app);
        app.Startup += (_, _) => controlador.Iniciar();
        app.Run();
    }
}

internal sealed class Controlador
{
    private static readonly TimeSpan INTERVALO = TimeSpan.FromSeconds(15);

    private readonly Application _app;
    private readonly Configuracion _cfg = Configuracion.Cargar();
    private readonly VentanaWidget _ventana = new();
    private readonly DispatcherTimer _timer = new() { Interval = INTERVALO };
    private readonly Forms.NotifyIcon _bandeja = new();
    private readonly Forms.ToolStripMenuItem _miMostrar, _miHost, _miInicio;

    private Lectura? _lectura;
    private string? _aviso;
    private bool _consultando;

    public Controlador(Application app)
    {
        _app = app;

        // ----- bandeja -----
        _bandeja.Icon = Icon.ExtractAssociatedIcon(Environment.ProcessPath!) ?? SystemIcons.Application;
        _bandeja.Text = "Calentador solar";
        _bandeja.Visible = true;

        var menu = new Forms.ContextMenuStrip();
        _miMostrar = new Forms.ToolStripMenuItem("Ocultar widget", null, (_, _) => Alternar());
        var miActualizar = new Forms.ToolStripMenuItem("Actualizar ahora", null, async (_, _) => await ConsultarAsync());
        _miHost = new Forms.ToolStripMenuItem("", null, (_, _) => CambiarHost());
        _miInicio = new Forms.ToolStripMenuItem("Iniciar con Windows") { CheckOnClick = true };
        _miInicio.CheckedChanged += (_, _) => Configuracion.IniciaConWindows = _miInicio.Checked;
        var miPosicion = new Forms.ToolStripMenuItem("Regresar a la esquina", null, (_, _) =>
        {
            _ventana.UbicarEnEsquina();
            Mostrar(true);
        });
        var miSalir = new Forms.ToolStripMenuItem("Salir", null, (_, _) => Salir());

        menu.Items.Add(_miMostrar);
        menu.Items.Add(miActualizar);
        menu.Items.Add(new Forms.ToolStripSeparator());
        menu.Items.Add(_miHost);
        menu.Items.Add(miPosicion);
        menu.Items.Add(_miInicio);
        menu.Items.Add(new Forms.ToolStripSeparator());
        menu.Items.Add(miSalir);
        menu.Opening += (_, _) => _miInicio.Checked = Configuracion.IniciaConWindows;
        _bandeja.ContextMenuStrip = menu;
        _bandeja.MouseClick += (_, e) =>
        {
            if (e.Button == Forms.MouseButtons.Left)
                Alternar();
        };

        // ----- ventanita -----
        _ventana.RefrescarPedido += async () => await ConsultarAsync(mostrarAviso: true);
        _ventana.OcultarPedido += () => Mostrar(false);
        _ventana.LocationChanged += (_, _) => { _cfg.X = _ventana.Left; _cfg.Y = _ventana.Top; };

        _timer.Tick += async (_, _) => await ConsultarAsync();
    }

    public void Iniciar()
    {
        if (_cfg.X is double x && _cfg.Y is double y && EnPantalla(x, y))
        {
            _ventana.Left = x;
            _ventana.Top = y;
        }
        else
        {
            _ventana.UbicarEnEsquina();
        }
        ActualizarTextos();
        Mostrar(_cfg.Visible);
        if (!_cfg.Visible)
            _ = ConsultarAsync();   // una lectura para el texto de la bandeja
    }

    private static bool EnPantalla(double x, double y) =>
        x >= SystemParameters.VirtualScreenLeft - 50 &&
        y >= SystemParameters.VirtualScreenTop - 50 &&
        x < SystemParameters.VirtualScreenLeft + SystemParameters.VirtualScreenWidth - 50 &&
        y < SystemParameters.VirtualScreenTop + SystemParameters.VirtualScreenHeight - 50;

    private void Alternar() => Mostrar(!_ventana.IsVisible);

    private void Mostrar(bool visible)
    {
        if (visible)
        {
            _ventana.Show();
            _ventana.Activate();
            _timer.Start();
            _ = ConsultarAsync();
        }
        else
        {
            _ventana.Hide();
            _timer.Stop();
        }
        _cfg.Visible = visible;
        _cfg.Guardar();
        _miMostrar.Text = visible ? "Ocultar widget" : "Mostrar widget";
    }

    private async Task ConsultarAsync(bool mostrarAviso = false)
    {
        if (_consultando)
            return;
        _consultando = true;
        if (mostrarAviso)
        {
            _aviso = "Actualizando...";
            ActualizarTextos();
        }
        try
        {
            _lectura = await DatosWidget.LeerAsync(_cfg.Host);
            _aviso = null;
        }
        catch (Exception)
        {
            _aviso = "Sin conexión con el ESP32";
        }
        finally
        {
            _consultando = false;
        }
        ActualizarTextos();
    }

    private void ActualizarTextos()
    {
        _ventana.Mostrar(_cfg.Host, _lectura, _aviso);
        _miHost.Text = $"ESP32: {_cfg.Host}  (cambiar...)";

        // El texto de la bandeja admite como máximo 127 caracteres
        var d = DatosWidget.Construir(_cfg.Host, _lectura, _aviso);
        string texto = $"Calentador solar\n{d["nivel"]} · {d["temp"]}\n{d["info"]}";
        _bandeja.Text = texto.Length > 127 ? texto[..127] : texto;
    }

    private void CambiarHost()
    {
        var dlg = new DialogoHost(_cfg.Host);
        if (dlg.ShowDialog() == true)
        {
            _cfg.Host = DatosWidget.HostValido(dlg.Host);
            _cfg.Guardar();
            _lectura = null;
            _aviso = "Conectando...";
            ActualizarTextos();
            _ = ConsultarAsync();
        }
    }

    private void Salir()
    {
        _cfg.Guardar();
        _timer.Stop();
        _bandeja.Visible = false;
        _bandeja.Dispose();
        _app.Shutdown();
    }
}
