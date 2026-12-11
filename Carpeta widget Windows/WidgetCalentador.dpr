program WidgetCalentador;

{
  Widget de escritorio del calentador solar - RAD Studio (FireMonkey), Windows.
  App aparte de la app principal: ventanita siempre visible (uWidgetWin.pas)
  e ícono en la bandeja del sistema (uControlador.pas). Ver README.md.
}

uses
  System.StartUpCopy,
  System.Classes,
  Winapi.Windows,
  FMX.Forms,
  uWidgetWin in 'uWidgetWin.pas',
  uControlador in 'uControlador.pas';

{$R *.res}
{$R IconoWidget.res}   // ícono de la bandeja (se genera de IconoWidget.rc con cgrc)

var
  Mutex: THandle;
  Controlador: TControlador;
  VisibleAlIniciar: Boolean;

begin
  // Una sola instancia de este widget
  Mutex := CreateMutex(nil, True, 'WidgetCalentadorRAD_UnaInstancia');
  if GetLastError = ERROR_ALREADY_EXISTS then
    Exit;
  try
    Application.Initialize;
    Controlador := TControlador.Create(Application);
    Application.MainForm := Controlador.Ventana;
    VisibleAlIniciar := Controlador.VisibleAlIniciar;
    // Al arrancar: mostrar u ocultar la ventanita según el último uso
    TThread.ForceQueue(nil,
      procedure
      begin
        Controlador.Mostrar(VisibleAlIniciar);
      end);
    Application.Run;
  finally
    CloseHandle(Mutex);
  end;
end.
