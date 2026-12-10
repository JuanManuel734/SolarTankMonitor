using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Effects;
using CalentadorWidget;

namespace CalentadorEscritorio;

// Ventanita sin bordes, siempre encima, con el mismo contenido que el widget
// de Android: nivel, temperatura, barra y hora de la última lectura.
//  - Arrastrar: moverla.  - ↻: leer ahora.  - ×: ocultarla (sigue en la bandeja).
public sealed class VentanaWidget : Window
{
    private const double ANCHO = 320, ALTO = 100, MARGEN_SOMBRA = 10;

    public event Action? RefrescarPedido;
    public event Action? OcultarPedido;

    private readonly TextBlock _titulo, _nivel, _temp, _info;
    private readonly Border _barra;
    private readonly Grid _barraFondo;

    public VentanaWidget()
    {
        Title = "Calentador solar";
        WindowStyle = WindowStyle.None;
        AllowsTransparency = true;
        Background = Brushes.Transparent;
        ResizeMode = ResizeMode.NoResize;
        Topmost = true;
        ShowInTaskbar = false;
        Width = ANCHO + 2 * MARGEN_SOMBRA;
        Height = ALTO + 2 * MARGEN_SOMBRA;

        var tarjeta = new Border
        {
            Margin = new Thickness(MARGEN_SOMBRA),
            CornerRadius = new CornerRadius(12),
            Background = Brushes.White,
            BorderBrush = new SolidColorBrush(Color.FromRgb(0xDD, 0xDD, 0xDD)),
            BorderThickness = new Thickness(1),
            Effect = new DropShadowEffect { BlurRadius = 10, ShadowDepth = 2, Opacity = 0.25 },
            Cursor = Cursors.SizeAll,
        };
        tarjeta.MouseLeftButtonDown += (_, e) =>
        {
            if (e.ButtonState == MouseButtonState.Pressed)
                DragMove();
        };

        var lienzo = new Grid { Margin = new Thickness(14, 6, 8, 8) };
        lienzo.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
        lienzo.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
        lienzo.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
        lienzo.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });

        // Fila 0: título + botones
        var fila0 = new DockPanel { LastChildFill = true };
        var cerrar = Boton("×", "Ocultar (sigue en la bandeja)", () => OcultarPedido?.Invoke(), Gris(0x88));
        var refrescar = Boton("↻", "Leer ahora", () => RefrescarPedido?.Invoke(),
            new SolidColorBrush(Color.FromRgb(0x19, 0x76, 0xD2)));
        DockPanel.SetDock(cerrar, Dock.Right);
        DockPanel.SetDock(refrescar, Dock.Right);
        fila0.Children.Add(cerrar);
        fila0.Children.Add(refrescar);
        _titulo = Texto(11, false, Gris(0x77));
        _titulo.VerticalAlignment = VerticalAlignment.Center;
        fila0.Children.Add(_titulo);
        Grid.SetRow(fila0, 0);
        lienzo.Children.Add(fila0);

        // Fila 1: nivel y temperatura
        var fila1 = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, -2, 0, 0) };
        _nivel = Texto(26, true, Gris(0x99));
        _nivel.MinWidth = 90;
        _temp = Texto(18, true, new SolidColorBrush(Color.FromRgb(0xE6, 0x51, 0x00)));
        _temp.VerticalAlignment = VerticalAlignment.Center;
        _temp.Margin = new Thickness(8, 4, 0, 0);
        fila1.Children.Add(_nivel);
        fila1.Children.Add(_temp);
        Grid.SetRow(fila1, 1);
        lienzo.Children.Add(fila1);

        // Fila 2: barra de nivel
        _barraFondo = new Grid { Height = 6, Margin = new Thickness(0, 2, 6, 0) };
        _barraFondo.Children.Add(new Border { CornerRadius = new CornerRadius(3), Background = Gris(0xE0) });
        _barra = new Border
        {
            CornerRadius = new CornerRadius(3),
            Background = new SolidColorBrush(Color.FromRgb(0x19, 0x76, 0xD2)),
            HorizontalAlignment = HorizontalAlignment.Left,
            Width = 0,
        };
        _barraFondo.Children.Add(_barra);
        Grid.SetRow(_barraFondo, 2);
        lienzo.Children.Add(_barraFondo);

        // Fila 3: información
        _info = Texto(11, false, Gris(0x77));
        _info.Margin = new Thickness(0, 4, 0, 0);
        _info.TextTrimming = TextTrimming.CharacterEllipsis;
        Grid.SetRow(_info, 3);
        lienzo.Children.Add(_info);

        tarjeta.Child = lienzo;
        Content = tarjeta;
    }

    public void Mostrar(string host, Lectura? l, string? aviso)
    {
        _titulo.Text = "Calentador solar · " + host;
        var datos = DatosWidget.Construir(host, l, aviso);   // mismos textos que el widget de Windows 11
        _nivel.Text = datos["nivel"]!.GetValue<string>();
        _temp.Text = datos["temp"]!.GetValue<string>();
        _info.Text = datos["info"]!.GetValue<string>();

        if (l != null)
        {
            _nivel.Foreground = new SolidColorBrush(ColorNivel(l.Nivel));
            double ancho = Math.Max(0, ANCHO - 14 - 8 - 6);
            _barra.Width = ancho * Math.Clamp(l.Nivel, 0, 100) / 100;
        }
        else
        {
            _nivel.Foreground = Gris(0x99);
            _barra.Width = 0;
        }
    }

    // Mismos colores que el widget de Android (NivelWidget.java)
    private static Color ColorNivel(double nivel) =>
        nivel <= 0 ? Color.FromRgb(0xE7, 0x4C, 0x3C)
        : nivel < 50 ? Color.FromRgb(0xE6, 0x7E, 0x22)
        : nivel < 80 ? Color.FromRgb(0xF1, 0xC4, 0x0F)
        : Color.FromRgb(0x2E, 0xCC, 0x71);

    public void UbicarEnEsquina()
    {
        var area = SystemParameters.WorkArea;
        Left = area.Right - Width - 6;
        Top = area.Bottom - Height - 6;
    }

    private static SolidColorBrush Gris(byte v) => new(Color.FromRgb(v, v, v));

    private static TextBlock Texto(double tamano, bool negrita, Brush color) => new()
    {
        FontSize = tamano,
        FontWeight = negrita ? FontWeights.Bold : FontWeights.Normal,
        Foreground = color,
        FontFamily = new FontFamily("Segoe UI"),
    };

    private static Button Boton(string texto, string ayuda, Action accion, Brush color)
    {
        var b = new Button
        {
            Content = texto,
            ToolTip = ayuda,
            Width = 24,
            Height = 24,
            FontSize = 15,
            FontWeight = FontWeights.Bold,
            Foreground = color,
            Background = Brushes.Transparent,
            BorderThickness = new Thickness(0),
            Cursor = Cursors.Hand,
            Padding = new Thickness(0),
        };
        b.Click += (_, _) => accion();
        return b;
    }
}
