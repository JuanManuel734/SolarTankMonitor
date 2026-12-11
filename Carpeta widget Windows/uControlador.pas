unit uControlador;

{
  Widget de escritorio del calentador solar (RAD Studio / FireMonkey, Windows).

  Une la ventanita (uWidgetWin.pas) con:
    - Las consultas al ESP32: GET http://<host>/data cada 15 s, solo mientras
      la ventanita está visible (así el ESP32 puede entrar en reposo).
    - El ícono en la bandeja del sistema (Shell_NotifyIcon):
        clic izquierdo  -> mostrar u ocultar la ventanita
        clic derecho    -> menú: Mostrar/Ocultar, Actualizar ahora,
                           ESP32 (cambiar), Regresar a la esquina,
                           Iniciar con Windows, Salir
        texto emergente -> nivel, temperatura y hora de la última lectura
    - Los ajustes en %APPDATA%\CalentadorSolar\widget.json (los mismos que usa
      la versión en C#). La primera vez toma la IP que guardó la app principal
      en Documentos\monitor_calentador.ini.
}

interface

uses
  System.SysUtils, System.Classes, System.Types, System.UITypes, System.JSON, System.IOUtils,
  System.Threading, System.Net.HttpClient, System.Win.Registry,
  Winapi.Windows, Winapi.Messages, Winapi.ShellAPI,
  FMX.Types, FMX.Forms, FMX.DialogService,
  uWidgetWin;

type
  TControlador = class(TComponent)
  private
    FVentana: TfrmWidget;
    FTimer: TTimer;
    FVentanaMensajes: HWND;
    FIcono: TNotifyIconData;
    FHost: string;
    FVisible: Boolean;
    FConsultando: Boolean;
    FHayLectura: Boolean;
    FNivel, FTemp: Double;
    FTempValida: Boolean;
    FHora: string;
    FAviso: string;
    procedure WndProc(var Msg: TMessage);
    procedure CrearIconoBandeja;
    procedure QuitarIconoBandeja;
    procedure MostrarMenu;
    procedure ActualizarTextoBandeja;
    procedure TimerTick(Sender: TObject);
    procedure Consultar;
    procedure ProcesarRespuesta(const Cuerpo: string);
    procedure SinRespuesta;
    procedure CambiarHost;
    procedure CargarAjustes;
    procedure GuardarAjustes;
    function RutaAjustes: string;
    function HostDeLaApp: string;
    function IniciaConWindows: Boolean;
    procedure PonerInicioConWindows(Activo: Boolean);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Mostrar(Visible: Boolean);
    procedure Salir;
    property Ventana: TfrmWidget read FVentana;
    property VisibleAlIniciar: Boolean read FVisible;
  end;

function HostValido(const Texto: string): string;

implementation

const
  HOST_POR_OMISION = 'calentador.local';
  WM_BANDEJA = WM_USER + 1;
  CLAVE_RUN = 'Software\Microsoft\Windows\CurrentVersion\Run';
  NOMBRE_RUN = 'WidgetCalentadorRAD';

  CMD_MOSTRAR = 1;
  CMD_ACTUALIZAR = 2;
  CMD_HOST = 3;
  CMD_ESQUINA = 4;
  CMD_INICIO = 5;
  CMD_SALIR = 6;

function HostValido(const Texto: string): string;
begin
  Result := Trim(Texto);
  if Result.StartsWith('http://', True) then
    Result := Result.Substring(7);
  while Result.EndsWith('/') do
    Result := Result.Substring(0, Result.Length - 1);
  if Result = '' then
    Result := HOST_POR_OMISION;
end;

{ TControlador }

constructor TControlador.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  CargarAjustes;

  FVentana := TfrmWidget.Crear(Self, 'Calentador solar');
  FVentana.PonerTitulo('Calentador solar ' + #$00B7 + ' ' + FHost);
  FVentana.OnRefrescar :=
    procedure
    begin
      Consultar;
    end;
  FVentana.OnOcultar :=
    procedure
    begin
      Mostrar(False);
    end;

  FTimer := TTimer.Create(Self);
  FTimer.Interval := 15000;
  FTimer.Enabled := False;
  FTimer.OnTimer := TimerTick;

  FVentanaMensajes := AllocateHWnd(WndProc);
  CrearIconoBandeja;
end;

destructor TControlador.Destroy;
begin
  QuitarIconoBandeja;
  if FVentanaMensajes <> 0 then
    DeallocateHWnd(FVentanaMensajes);
  inherited;
end;

// ---------------- ajustes ----------------

function TControlador.RutaAjustes: string;
begin
  Result := TPath.Combine(TPath.Combine(TPath.GetHomePath, 'CalentadorSolar'), 'widget.json');
end;

function TControlador.HostDeLaApp: string;
var
  Ini: string;
  Linea: string;
begin
  Result := '';
  Ini := TPath.Combine(TPath.GetDocumentsPath, 'monitor_calentador.ini');
  if not TFile.Exists(Ini) then
    Exit;
  try
    for Linea in TFile.ReadAllLines(Ini) do
      if Linea.StartsWith('Host=', True) then
        Exit(Trim(Linea.Substring(5)));
  except
    Result := '';
  end;
end;

procedure TControlador.CargarAjustes;
var
  V: TJSONValue;
  X, Y: Double;
  TieneX, TieneY: Boolean;
begin
  FHost := '';
  FVisible := True;
  TieneX := False;
  TieneY := False;
  X := 0;
  Y := 0;
  try
    if TFile.Exists(RutaAjustes) then
    begin
      V := TJSONObject.ParseJSONValue(TFile.ReadAllText(RutaAjustes));
      try
        if V is TJSONObject then
        begin
          TJSONObject(V).TryGetValue<string>('Host', FHost);
          TJSONObject(V).TryGetValue<Boolean>('Visible', FVisible);
          TieneX := TJSONObject(V).TryGetValue<Double>('X', X);
          TieneY := TJSONObject(V).TryGetValue<Double>('Y', Y);
        end;
      finally
        V.Free;
      end;
    end;
  except
    // ajustes dañados: se usan los valores por omisión
  end;
  if Trim(FHost) = '' then
    FHost := HostDeLaApp;
  FHost := HostValido(FHost);

  // La posición se aplica cuando ya existe la ventana
  TThread.ForceQueue(nil,
    procedure
    var
      Area: TRectF;
    begin
      Area := Screen.DesktopRect;
      if TieneX and TieneY and (X >= Area.Left - 50) and (Y >= Area.Top - 50) and
         (X < Area.Right - 50) and (Y < Area.Bottom - 50) then
      begin
        FVentana.Left := Round(X);
        FVentana.Top := Round(Y);
      end
      else
        FVentana.UbicarEnEsquina;
    end);
end;

procedure TControlador.GuardarAjustes;
var
  O: TJSONObject;
begin
  O := TJSONObject.Create;
  try
    O.AddPair('Host', FHost);
    O.AddPair('X', TJSONNumber.Create(FVentana.Left));
    O.AddPair('Y', TJSONNumber.Create(FVentana.Top));
    O.AddPair('Visible', TJSONBool.Create(FVisible));
    try
      ForceDirectories(ExtractFilePath(RutaAjustes));
      TFile.WriteAllText(RutaAjustes, O.Format(2));
    except
      // si no se puede guardar, el widget sigue funcionando
    end;
  finally
    O.Free;
  end;
end;

// ---------------- iniciar con Windows ----------------

function TControlador.IniciaConWindows: Boolean;
var
  R: TRegistry;
begin
  R := TRegistry.Create(KEY_READ);
  try
    R.RootKey := HKEY_CURRENT_USER;
    Result := R.OpenKeyReadOnly(CLAVE_RUN) and R.ValueExists(NOMBRE_RUN);
  finally
    R.Free;
  end;
end;

procedure TControlador.PonerInicioConWindows(Activo: Boolean);
var
  R: TRegistry;
begin
  R := TRegistry.Create;
  try
    R.RootKey := HKEY_CURRENT_USER;
    if R.OpenKey(CLAVE_RUN, True) then
    begin
      if Activo then
        R.WriteString(NOMBRE_RUN, '"' + ParamStr(0) + '"')
      else if R.ValueExists(NOMBRE_RUN) then
        R.DeleteValue(NOMBRE_RUN);
    end;
  finally
    R.Free;
  end;
end;

// ---------------- ventanita ----------------

procedure TControlador.Mostrar(Visible: Boolean);
begin
  FVisible := Visible;
  if Visible then
  begin
    FVentana.Show;
    FVentana.QuitarDeLaBarraDeTareas;
    FTimer.Enabled := True;
    Consultar;
  end
  else
  begin
    FVentana.Hide;
    FTimer.Enabled := False;
  end;
  GuardarAjustes;
end;

procedure TControlador.TimerTick(Sender: TObject);
begin
  Consultar;
end;

// ---------------- consultas al ESP32 ----------------

procedure TControlador.Consultar;
var
  Url: string;
begin
  if FConsultando then
    Exit;
  FConsultando := True;
  Url := 'http://' + FHost + '/data';
  TTask.Run(
    procedure
    var
      Cliente: THTTPClient;
      Cuerpo: string;
      Ok: Boolean;
    begin
      Ok := False;
      Cuerpo := '';
      Cliente := THTTPClient.Create;
      try
        Cliente.ConnectionTimeout := 4000;
        Cliente.ResponseTimeout := 5000;
        try
          with Cliente.Get(Url) do
            if StatusCode = 200 then
            begin
              Cuerpo := ContentAsString(TEncoding.UTF8);
              Ok := True;
            end;
        except
          Ok := False;
        end;
      finally
        Cliente.Free;
      end;
      TThread.Queue(nil,
        procedure
        begin
          FConsultando := False;
          if Ok then
            ProcesarRespuesta(Cuerpo)
          else
            SinRespuesta;
        end);
    end);
end;

procedure TControlador.ProcesarRespuesta(const Cuerpo: string);
var
  V: TJSONValue;
  O: TJSONObject;
  Estado: string;
  N: TJSONValue;
begin
  V := TJSONObject.ParseJSONValue(Cuerpo);
  try
    if not (V is TJSONObject) then
    begin
      SinRespuesta;
      Exit;
    end;
    O := TJSONObject(V);
    FNivel := 0;
    O.TryGetValue<Double>('level', FNivel);
    N := O.GetValue('temperatureC');
    FTempValida := (N is TJSONNumber);
    if FTempValida then
      FTemp := TJSONNumber(N).AsDouble;
    Estado := '';
    O.TryGetValue<string>('state', Estado);
  finally
    V.Free;
  end;

  FHayLectura := True;
  FHora := FormatDateTime('hh:nn', Now);
  FAviso := '';
  FVentana.MostrarLectura(FNivel, FTempValida, FTemp, Estado, Now);
  ActualizarTextoBandeja;
end;

procedure TControlador.SinRespuesta;
begin
  FAviso := 'Sin conexi' + #$00F3 + 'n con el ESP32';
  FVentana.MostrarAviso(FAviso);
  ActualizarTextoBandeja;
end;

procedure TControlador.CambiarHost;
begin
  TDialogService.InputQuery('ESP32 del calentador',
    ['IP del ESP32 o su nombre (calentador.local o calentador2.local):'], [FHost],
    procedure(const AResult: TModalResult; const AValues: array of string)
    begin
      if (AResult = mrOk) and (Length(AValues) > 0) then
      begin
        FHost := HostValido(AValues[0]);
        FHayLectura := False;
        FVentana.PonerTitulo('Calentador solar ' + #$00B7 + ' ' + FHost);
        FVentana.MostrarAviso('Conectando...');
        GuardarAjustes;
        Consultar;
      end;
    end);
end;

// ---------------- bandeja del sistema ----------------

procedure TControlador.CrearIconoBandeja;
begin
  ZeroMemory(@FIcono, SizeOf(FIcono));
  FIcono.cbSize := SizeOf(FIcono);
  FIcono.Wnd := FVentanaMensajes;
  FIcono.uID := 1;
  FIcono.uFlags := NIF_ICON or NIF_MESSAGE or NIF_TIP;
  FIcono.uCallbackMessage := WM_BANDEJA;
  FIcono.hIcon := LoadImage(HInstance, 'ICONO_WIDGET', IMAGE_ICON,
    GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
  if FIcono.hIcon = 0 then
    FIcono.hIcon := LoadIcon(0, IDI_APPLICATION);
  StrPLCopy(FIcono.szTip, 'Calentador solar', Length(FIcono.szTip) - 1);
  Shell_NotifyIcon(NIM_ADD, @FIcono);
end;

procedure TControlador.QuitarIconoBandeja;
begin
  if FIcono.cbSize <> 0 then
  begin
    Shell_NotifyIcon(NIM_DELETE, @FIcono);
    FIcono.cbSize := 0;
  end;
end;

procedure TControlador.ActualizarTextoBandeja;
var
  Texto: string;
begin
  Texto := 'Calentador solar';
  if FHayLectura then
  begin
    Texto := Texto + #13#10 + Format('%d%%', [Round(FNivel)]);
    if FTempValida then
      Texto := Texto + ' ' + #$00B7 + ' ' + FormatFloat('0.0', FTemp) + ' ' + #$00B0 + 'C';
    if FAviso <> '' then
      Texto := Texto + #13#10 + FAviso + ' ' + #$00B7 + ' ' + #$00FA + 'ltima ' + FHora
    else
      Texto := Texto + #13#10 + 'Actualizado ' + FHora;
  end
  else if FAviso <> '' then
    Texto := Texto + #13#10 + FAviso;
  StrPLCopy(FIcono.szTip, Texto, Length(FIcono.szTip) - 1);
  FIcono.uFlags := NIF_TIP;
  Shell_NotifyIcon(NIM_MODIFY, @FIcono);
  FIcono.uFlags := NIF_ICON or NIF_MESSAGE or NIF_TIP;
end;

procedure TControlador.MostrarMenu;
var
  Menu: HMENU;
  P: TPoint;
  Cmd: Integer;
  Marca: UINT;
begin
  Menu := CreatePopupMenu;
  try
    if FVisible then
      AppendMenu(Menu, MF_STRING, CMD_MOSTRAR, 'Ocultar widget')
    else
      AppendMenu(Menu, MF_STRING, CMD_MOSTRAR, 'Mostrar widget');
    AppendMenu(Menu, MF_STRING, CMD_ACTUALIZAR, 'Actualizar ahora');
    AppendMenu(Menu, MF_SEPARATOR, 0, nil);
    AppendMenu(Menu, MF_STRING, CMD_HOST, PChar('ESP32: ' + FHost + '  (cambiar...)'));
    AppendMenu(Menu, MF_STRING, CMD_ESQUINA, 'Regresar a la esquina');
    if IniciaConWindows then
      Marca := MF_CHECKED
    else
      Marca := MF_UNCHECKED;
    AppendMenu(Menu, MF_STRING or Marca, CMD_INICIO, 'Iniciar con Windows');
    AppendMenu(Menu, MF_SEPARATOR, 0, nil);
    AppendMenu(Menu, MF_STRING, CMD_SALIR, 'Salir');

    GetCursorPos(P);
    SetForegroundWindow(FVentanaMensajes);   // para que el menú se cierre al hacer clic fuera
    Cmd := Integer(TrackPopupMenu(Menu, TPM_RETURNCMD or TPM_RIGHTBUTTON or TPM_BOTTOMALIGN,
      P.X, P.Y, 0, FVentanaMensajes, nil));
    PostMessage(FVentanaMensajes, WM_NULL, 0, 0);
  finally
    DestroyMenu(Menu);
  end;

  case Cmd of
    CMD_MOSTRAR: Mostrar(not FVisible);
    CMD_ACTUALIZAR: Consultar;
    CMD_HOST: CambiarHost;
    CMD_ESQUINA:
      begin
        FVentana.UbicarEnEsquina;
        Mostrar(True);
      end;
    CMD_INICIO: PonerInicioConWindows(not IniciaConWindows);
    CMD_SALIR: Salir;
  end;
end;

procedure TControlador.WndProc(var Msg: TMessage);
begin
  if Msg.Msg = WM_BANDEJA then
  begin
    case LOWORD(Msg.LParam) of
      WM_LBUTTONUP: Mostrar(not FVisible);
      WM_RBUTTONUP: MostrarMenu;
    end;
    Msg.Result := 0;
  end
  else
    Msg.Result := DefWindowProc(FVentanaMensajes, Msg.Msg, Msg.WParam, Msg.LParam);
end;

procedure TControlador.Salir;
begin
  GuardarAjustes;
  FTimer.Enabled := False;
  QuitarIconoBandeja;
  Application.Terminate;
end;

end.
