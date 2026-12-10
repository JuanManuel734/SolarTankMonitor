using System.Windows;
using System.Windows.Controls;

namespace CalentadorEscritorio;

// Pregunta la IP o el nombre del ESP32 (calentador.local, calentador2.local...)
public sealed class DialogoHost : Window
{
    private readonly TextBox _caja;

    public string Host => _caja.Text;

    public DialogoHost(string actual)
    {
        Title = "ESP32 del calentador";
        Width = 360;
        SizeToContent = SizeToContent.Height;
        ResizeMode = ResizeMode.NoResize;
        WindowStartupLocation = WindowStartupLocation.CenterScreen;
        Topmost = true;

        var panel = new StackPanel { Margin = new Thickness(14) };
        panel.Children.Add(new TextBlock
        {
            Text = "IP del ESP32 o su nombre (calentador.local o calentador2.local):",
            TextWrapping = TextWrapping.Wrap,
            Margin = new Thickness(0, 0, 0, 8),
        });
        _caja = new TextBox { Text = actual, Padding = new Thickness(4) };
        panel.Children.Add(_caja);

        var botones = new StackPanel
        {
            Orientation = Orientation.Horizontal,
            HorizontalAlignment = HorizontalAlignment.Right,
            Margin = new Thickness(0, 12, 0, 0),
        };
        var guardar = new Button { Content = "Guardar", Width = 80, IsDefault = true, Margin = new Thickness(0, 0, 8, 0) };
        guardar.Click += (_, _) => DialogResult = true;
        var cancelar = new Button { Content = "Cancelar", Width = 80, IsCancel = true };
        botones.Children.Add(guardar);
        botones.Children.Add(cancelar);
        panel.Children.Add(botones);

        Content = panel;
        Loaded += (_, _) => { _caja.Focus(); _caja.SelectAll(); };
    }
}
