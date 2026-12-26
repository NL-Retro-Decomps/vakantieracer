// Small helpers of the menu. The name of the unit is in Menu.exe; the others are ours.
unit MenuUtils;

interface

uses
  Graphics;

procedure DrawPoints(Canvas: TCanvas; X, Y, Value, Change: Integer);
function FormatRaceTime(Time: Integer): string;
function ClearReadOnly(FileName: string): Boolean;
function GuidToText(Guid: PGUID): string;

implementation

uses
  SysUtils, MenuData;

// Draws a row of little pictures: what stays, what is lost and what is new.
// FUNCTION: MENU 0x004677fc
procedure DrawPoints(Canvas: TCanvas; X, Y, Value, Change: Integer);
var
  I, Same, Lost, Won, Position: Integer;
begin
  Data.MenuIni.Bitmaps[0].Transparent := True;
  if Change < 0 then
  begin
    Same := Value + Change;
    Lost := -Change;
    Won := 0;
  end
  else
  begin
    Same := Value;
    Lost := 0;
    Won := Change;
  end;
  Position := 0;
  for I := 0 to Same - 1 do
  begin
    Canvas.Draw(Position * 13 + X, Y, Data.MenuIni.Bitmaps[0]);
    Inc(Position);
  end;
  for I := 0 to Lost - 1 do
  begin
    Canvas.Draw(Position * 13 + X, Y, Data.MenuIni.Bitmaps[1]);
    Inc(Position);
  end;
  for I := 0 to Won - 1 do
  begin
    Canvas.Draw(Position * 13 + X, Y, Data.MenuIni.Bitmaps[2]);
    Inc(Position);
  end;
end;

// FUNCTION: MENU 0x004679a0
function FormatRaceTime(Time: Integer): string;
begin
  Result := Format(Data.MenuIni.TimeFormat, [Time div 60000, Time div 1000 mod 60, Time div 10 mod 100]);
end;

// FUNCTION: MENU 0x00467a18
function ClearReadOnly(FileName: string): Boolean;
var
  Attributes: Integer;
begin
  Attributes := FileGetAttr(FileName);
  if Attributes = -1 then
    Result := False
  else if Attributes and faReadOnly = faReadOnly then
  begin
    Attributes := Attributes and not faReadOnly;
    Result := FileSetAttr(FileName, Attributes) = 0;
  end
  else
    Result := True;
end;

// FUNCTION: MENU 0x00467a98
function GuidToText(Guid: PGUID): string;
begin
  if Guid <> nil then
    Result := Format('%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d', [Guid.D1, Guid.D2, Guid.D3, Guid.D4[0], Guid.D4[1],
      Guid.D4[2], Guid.D4[3], Guid.D4[4], Guid.D4[5], Guid.D4[6], Guid.D4[7]])
  else
    Result := '0,0,0,0,0,0,0,0,0,0,0';
end;

end.
