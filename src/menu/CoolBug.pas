// Davilex's log file for finding bugs. The names of the class, the unit and the methods WriteString,
// InProc, ExitProc and ClearFile are in Menu.exe; the others are ours. Assertions store their line
// numbers, so blank lines stand for lines of the original that we do not know.
unit CoolBug;

interface

type
  TDebugFlag = (dfResetIndent, dfNoIndent);
  TDebugFlags = set of TDebugFlag;

  TDebug = class
  private
    FFileName: string;
    FProcName: string;
    FActive: Boolean;
    FIndent: Integer;
  public
    constructor Create(AFileName: string);
    procedure Deactivate;
    procedure WriteString(AStr: string);
    procedure InProc(AName: string; Flags: TDebugFlags; Args: array of const); overload;
    procedure InProc(AName: string; Flags: TDebugFlags); overload;
    procedure ExitProc;
    procedure ClearFile;
  end;

var
  DebugFileName: string;

function Debug: TDebug;

implementation

uses
  SysUtils;

var
  TheDebug: TDebug;

// FUNCTION: MENU 0x00464068
function Debug: TDebug;
begin
  if TheDebug = nil then
  begin
    Assert(DebugFileName <> '', 'Debugfilename not init.');
    TheDebug := TDebug.Create(DebugFileName);
  end;
  Result := TheDebug;
end;

// FUNCTION: MENU 0x004640fc
constructor TDebug.Create(AFileName: string);
var
  F: TextFile;
begin
  FFileName := AFileName;
  FActive := True;
  if FileExists(FFileName) then
  begin
    AssignFile(F, FFileName);
    Append(F);
    Writeln(F, '-------------------------------');
    CloseFile(F);
  end
  else
  begin
    AssignFile(F, FFileName);
    Rewrite(F);
    CloseFile(F);
  end;
end;

// FUNCTION: MENU 0x00464238
procedure TDebug.Deactivate;
begin
  FActive := False;
end;

// FUNCTION: MENU 0x0046424c
procedure TDebug.WriteString(AStr: string);
var
  Indent, Line: string;
  I: Integer;
  F: TextFile;
begin
  Assert(Self <> nil, ' Self = nil: TDebug.WriteString (aStr : string)');
  if FActive then
  begin
    Indent := '';
    for I := 0 to FIndent - 1 do
      Indent := Indent + '___';
    Line := TimeToStr(Time) + ' ' + Indent + AStr;
    try
      AssignFile(F, FFileName);
      Append(F);
      Writeln(F, Line);
      CloseFile(F);
    except
      Deactivate;
    end;
  end;
end;

// The example MakeStr from Delphi's help, with '_' in front of each value
// FUNCTION: MENU 0x00464438
// KEEP: Debug.InProc('', [], []);
function MakeStr(const Args: array of const): string;
const
  BoolChars: array[Boolean] of Char = ('F', 'T');
var
  I: Integer;
begin
  Result := '';
  for I := 0 to High(Args) do
    with Args[I] do
      case VType of
        vtInteger: Result := Result + '_' + IntToStr(VInteger);
        vtBoolean: Result := Result + '_' + BoolChars[VBoolean];
        vtChar: Result := Result + '_' + VChar;
        vtExtended: Result := Result + '_' + FloatToStr(VExtended^);
        vtString: Result := Result + '_' + VString^;
        vtPChar: Result := Result + '_' + VPChar;
        vtAnsiString: Result := Result + '_' + string(VAnsiString);
        vtVariant: Result := Result + '_' + string(VVariant^);
      end;
end;

// FUNCTION: MENU 0x00464684
// KEEP: Debug.InProc('', [], []);
procedure TDebug.InProc(AName: string; Flags: TDebugFlags; Args: array of const);
var
  S: string;
begin
  Assert(Self <> nil, ' Self = nil: TDebug.InProc');
  if FActive then
  begin
    S := MakeStr(Args);
    if dfResetIndent in Flags then
      FIndent := 0;
    WriteString(AName + '  ( ' + S + ' )');
    if not (dfNoIndent in Flags) then
      Inc(FIndent);
  end;
end;




// FUNCTION: MENU 0x004647e4
// KEEP: Debug.InProc('', []);
procedure TDebug.InProc(AName: string; Flags: TDebugFlags);
begin
  Assert(Self <> nil, ' Self = nil: TDebug.InProc');
  if FActive then
  begin
    if dfResetIndent in Flags then
      FIndent := 0;
    WriteString(AName);
    if not (dfNoIndent in Flags) then
    begin
      FProcName := AName;
      Inc(FIndent);
    end;
  end;
end;

// FUNCTION: MENU 0x004648d0
procedure TDebug.ExitProc;
begin
  Assert(Self <> nil, ' Self = nil: TDebug.ExitProc');
  if FActive then
  begin
    Dec(FIndent);
    WriteString('===');
    FProcName := '';
  end;
end;

// FUNCTION: MENU 0x0046497c
procedure TDebug.ClearFile;
var
  F: TextFile;
begin
  Assert(Self <> nil, ' Self = nil: TDebug.ClearFile');
  if FileExists(FFileName) then
  begin
    AssignFile(F, FFileName);
    Rewrite(F);
    CloseFile(F);
  end;
end;

// FUNCTION: MENU 0x00464a80
initialization
  DebugFileName := '';
  TheDebug := nil;
// FUNCTION: MENU 0x00464a34
finalization
  TheDebug.Free;
  TheDebug := nil;
end.
