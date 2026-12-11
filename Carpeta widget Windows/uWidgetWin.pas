unit uWidgetWin;

{
  Ventanita del widget de escritorio (RAD Studio / FireMonkey).

  Ventanita sin bordes, siempre encima de las demás, que imita el widget de
  Android (NivelWidget.java): nivel del tanque, temperatura, barra de nivel y
  la hora de la última lectura. No consulta al ESP32 por su cuenta: se lo pasa
  uControlador.pas, que también maneja el ícono de la bandeja.

  - Arrastrar con el mouse: mover la ventanita.
  - Doble clic: OnAbrir (sin uso en la app aparte).
  - ↻: pedir una lectura ahora (o empezar a monitorear).
  - ×: ocultar el widget (sigue en la bandeja).

  Se crea en código (sin .fmx).
}

interface

uses
  System.SysUtils, System.Classes, System.Types, System.UITypes, System.Math,
  FMX.Types, FMX.Controls, FMX.Forms, FMX.Graphics, FMX.Objects,
  FMX.StdCtrls
  {$IFDEF MSWINDOWS}, Winapi.Windows, FMX.Platform.Win{$ENDIF};

type
  TfrmWidget = class(TForm)
  private
    FFondo: TRectangle;
    FTitulo: TLabel;
    FNivel: TLabel;
    FTemp: TLabel;
    FInfo: TLabel;
    FRefrescar: TLabel;
    FCerrar: TLabel;
    FBarraFondo: TRectangle;
    FBarra: TRectangle;
    FHayDatos: Boolean;
    FHora: string;
    function Etiqueta(X, Y, Ancho, Alto, Tamano: Single; Negrita: Boolean;
      Color: TAlphaColor; const Texto: string): TLabel;
    procedure FondoMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Single);
    procedure FondoDblClick(Sender: TObject);
    procedure RefrescarClick(Sender: TObject);
    procedure CerrarClick(Sender: TObject);
  public
    OnRefrescar: TProc;
    OnAbrir: TProc;
    OnOcultar: TProc;
    procedure PonerTitulo(const Texto: string);
    procedure QuitarDeLaBarraDeTareas;
    constructor Crear(AOwner: TComponent; const Titulo: string);
    procedure MostrarLectura(Nivel: Double; TempValida: Boolean; Temp: Double;
      const Estado: string; Hora: TDateTime);
    procedure MostrarAviso(const Texto: string);
    procedure UbicarEnEsquina;
  end;

implementation

const
  ANCHO = 320;
  ALTO = 96;
  COLOR_GRIS = $FF999999;
  COLOR_TEMP = $FFE65100;
  COLOR_BARRA = $FF1976D2;

// Mismos colores que el widget de Android
function ColorNivel(Nivel: Double): TAlphaColor;
begin
  if Nivel <= 0 then
    Result := $FFE74C3C
  else if Nivel < 50 then
    Result := $FFE67E22
  else if Nivel < 80 then
    Result := $FFF1C40F
  else
    Result := $FF2ECC71;
end;

constructor TfrmWidget.Crear(AOwner: TComponent; const Titulo: string);
begin
  inherited CreateNew(AOwner);
  Caption := Titulo;
  BorderStyle := TFmxFormBorderStyle.None;
  FormStyle := TFormStyle.StayOnTop;
  Transparency := True;            // para que se vean las esquinas redondeadas
  ClientWidth := ANCHO;
  ClientHeight := ALTO;

  FFondo := TRectangle.Create(Self);
  FFondo.Parent := Self;
  FFondo.Align := TAlignLayout.Contents;
  FFondo.Fill.Color := TAlphaColors.White;
  FFondo.Stroke.Color := $FFCCCCCC;
  FFondo.XRadius := 14;
  FFondo.YRadius := 14;
  FFondo.Cursor := crSizeAll;
  FFondo.OnMouseDown := FondoMouseDown;
  FFondo.OnDblClick := FondoDblClick;

  FTitulo := Etiqueta(14, 8, 230, 16, 11, False, $FF777777, Titulo);
  FNivel := Etiqueta(14, 24, 96, 34, 26, True, COLOR_GRIS, '--%');
  FTemp := Etiqueta(112, 30, 150, 28, 18, True, COLOR_TEMP, '-- '#176'C');

  FRefrescar := Etiqueta(ANCHO - 58, 4, 24, 24, 16, True, COLOR_BARRA, #$21BB);
  FRefrescar.TextSettings.HorzAlign := TTextAlign.Center;
  FRefrescar.HitTest := True;
  FRefrescar.Cursor := crHandPoint;
  FRefrescar.Hint := 'Actualizar ahora';
  FRefrescar.OnClick := RefrescarClick;

  FCerrar := Etiqueta(ANCHO - 32, 4, 24, 24, 16, True, $FF888888, #$00D7);
  FCerrar.TextSettings.HorzAlign := TTextAlign.Center;
  FCerrar.HitTest := True;
  FCerrar.Cursor := crHandPoint;
  FCerrar.Hint := 'Ocultar widget';
  FCerrar.OnClick := CerrarClick;

  FBarraFondo := TRectangle.Create(Self);
  FBarraFondo.Parent := FFondo;
  FBarraFondo.SetBounds(14, 62, ANCHO - 28, 6);
  FBarraFondo.Fill.Color := $FFE0E0E0;
  FBarraFondo.Stroke.Kind := TBrushKind.None;
  FBarraFondo.XRadius := 3;
  FBarraFondo.YRadius := 3;
  FBarraFondo.HitTest := False;

  FBarra := TRectangle.Create(Self);
  FBarra.Parent := FBarraFondo;
  FBarra.SetBounds(0, 0, 0, 6);
  FBarra.Fill.Color := COLOR_BARRA;
  FBarra.Stroke.Kind := TBrushKind.None;
  FBarra.XRadius := 3;
  FBarra.YRadius := 3;
  FBarra.HitTest := False;

  FInfo := Etiqueta(14, 72, ANCHO - 28, 18, 11, False, $FF777777,
    'Sin datos ' + #$00B7 + ' toca ' + #$21BB);
end;

function TfrmWidget.Etiqueta(X, Y, Ancho, Alto, Tamano: Single;
  Negrita: Boolean; Color: TAlphaColor; const Texto: string): TLabel;
begin
  Result := TLabel.Create(Self);
  Result.Parent := FFondo;
  Result.AutoSize := False;
  Result.WordWrap := False;
  Result.SetBounds(X, Y, Ancho, Alto);
  Result.StyledSettings := [];
  Result.TextSettings.Font.Size := Tamano;
  if Negrita then
    Result.TextSettings.Font.Style := [TFontStyle.fsBold];
  Result.TextSettings.FontColor := Color;
  Result.TextSettings.VertAlign := TTextAlign.Center;
  Result.Text := Texto;
  Result.HitTest := False;         // los clics van al fondo (arrastrar)
end;

procedure TfrmWidget.UbicarEnEsquina;
var
  Area: TRectF;
begin
  Area := Screen.WorkAreaRect;
  Left := Round(Area.Right) - ANCHO - 16;
  Top := Round(Area.Bottom) - ALTO - 16;
end;

procedure TfrmWidget.MostrarLectura(Nivel: Double; TempValida: Boolean;
  Temp: Double; const Estado: string; Hora: TDateTime);
var
  Info: string;
begin
  FHayDatos := True;
  FHora := FormatDateTime('hh:nn', Hora);

  FNivel.Text := Format('%d%%', [Round(Nivel)]);
  FNivel.TextSettings.FontColor := ColorNivel(Nivel);
  FBarra.Width := FBarraFondo.Width * EnsureRange(Nivel, 0, 100) / 100;

  if TempValida then
    FTemp.Text := Format('%.1f '#176'C', [Temp])
  else
    FTemp.Text := '-- '#176'C';

  Info := 'Actualizado ' + FHora;
  if Estado <> '' then
    Info := Info + ' ' + #$00B7 + ' ' + Estado;
  FInfo.Text := Info;
end;

procedure TfrmWidget.MostrarAviso(const Texto: string);
begin
  if FHayDatos then
    FInfo.Text := Texto + ' ' + #$00B7 + ' ' + #$00FA'ltima ' + FHora
  else
    FInfo.Text := Texto;
end;

procedure TfrmWidget.FondoMouseDown(Sender: TObject; Button: TMouseButton;
  Shift: TShiftState; X, Y: Single);
begin
  if (Button = TMouseButton.mbLeft) and not (ssDouble in Shift) then
    StartWindowDrag;
end;

procedure TfrmWidget.FondoDblClick(Sender: TObject);
begin
  if Assigned(OnAbrir) then
    OnAbrir();
end;

procedure TfrmWidget.RefrescarClick(Sender: TObject);
begin
  FInfo.Text := 'Actualizando...';
  if Assigned(OnRefrescar) then
    OnRefrescar();
end;

procedure TfrmWidget.CerrarClick(Sender: TObject);
begin
  Hide;
  if Assigned(OnOcultar) then
    OnOcultar();
end;

procedure TfrmWidget.PonerTitulo(const Texto: string);
begin
  FTitulo.Text := Texto;
end;

// Que no aparezca un botón en la barra de tareas (queda solo el de la bandeja)
procedure TfrmWidget.QuitarDeLaBarraDeTareas;
{$IFDEF MSWINDOWS}
var
  H: HWND;
{$ENDIF}
begin
{$IFDEF MSWINDOWS}
  // El botón de la barra de tareas puede ser de la ventana oculta de la
  // aplicación de FireMonkey: también se marca como ventana de herramientas.
  H := ApplicationHWND;
  if H <> 0 then
  begin
    ShowWindow(H, SW_HIDE);
    SetWindowLong(H, GWL_EXSTYLE,
      (GetWindowLong(H, GWL_EXSTYLE) or WS_EX_TOOLWINDOW) and not WS_EX_APPWINDOW);
  end;
  H := FormToHWND(Self);
  if H = 0 then
    Exit;
  ShowWindow(H, SW_HIDE);
  SetWindowLong(H, GWL_EXSTYLE,
    (GetWindowLong(H, GWL_EXSTYLE) or WS_EX_TOOLWINDOW) and not WS_EX_APPWINDOW);
  ShowWindow(H, SW_SHOWNOACTIVATE);
{$ENDIF}
end;

end.
