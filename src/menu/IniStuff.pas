// INI files that report what is missing. The names of the classes, of the unit and of DoLoadFromFile
// and DoSaveToFile are in Menu.exe; the others are ours.
unit IniStuff;

interface

uses
  SysUtils, Classes, IniFiles;

type
  TSafeIniFile = class(TIniFile)
  private
    procedure CheckExists(const Section, Ident: string);
  public
    function ReadInteger(const Section, Ident: string; Default: Longint): Longint; override;
    function ReadString(const Section, Ident, Default: string): string; override;
    function ReadList(const Section, Ident: string; List: TStrings): string;
  end;

  TIniObject = class
  protected
    procedure DoLoadFromFile(Ini: TSafeIniFile); virtual; abstract;
    procedure DoSaveToFile(Ini: TSafeIniFile); virtual; abstract;
  public
    procedure LoadFromFile(FileName: string);
    procedure SaveToFile(FileName: string);
  end;

implementation

uses
  CoolBug;

// TSafeIniFile

// FUNCTION: MENU 0x00464bd0
// KEEP: TSafeIniFile.Create('').ReadInteger('', '', 0);
procedure TSafeIniFile.CheckExists(const Section, Ident: string);
begin
  if not SectionExists(Section) then
    if FileExists(FileName) then
    begin
      Debug.WriteString(Format('"%s", Section [%s] does not exist!!!', [FileName, Section]));
      raise Exception.Create(Format('"%s", Section [%s] does not exist', [FileName, Section]));
    end
    else
    begin
      Debug.WriteString(Format('"%s", does not exist', [FileName]));
      raise Exception.Create(Format('"%s", does not exist', [FileName]));
    end;
  if not ValueExists(Section, Ident) then
    Debug.WriteString(Format('"%s", [%s], Identifier "%s" does not exist', [FileName, Section, Ident]));
end;

// FUNCTION: MENU 0x00464e48
function TSafeIniFile.ReadInteger(const Section, Ident: string; Default: Longint): Longint;
begin
  CheckExists(Section, Ident);
  Result := inherited ReadInteger(Section, Ident, Default);
end;

// FUNCTION: MENU 0x00464e84
function TSafeIniFile.ReadString(const Section, Ident, Default: string): string;
begin
  CheckExists(Section, Ident);
  Result := inherited ReadString(Section, Ident, Default);
end;

// Reads a line with commas. Returns the whole line, and puts its parts in List.
// FUNCTION: MENU 0x00464ec0
function TSafeIniFile.ReadList(const Section, Ident: string; List: TStrings): string;
var
  P: Integer;
  Rest: string;
begin
  Result := ReadString(Section, Ident, '');
  Rest := Result;
  List.Clear;
  P := Pos(',', Rest);
  while P <> 0 do
  begin
    List.Add(Copy(Rest, 0, P - 1));
    Rest := Copy(Rest, P + 1, Length(Rest));
    P := Pos(',', Rest);
  end;
  List.Add(Rest);
end;

// TIniObject

// FUNCTION: MENU 0x00464fc4
procedure TIniObject.LoadFromFile(FileName: string);
var
  Ini: TSafeIniFile;
begin
  Ini := TSafeIniFile.Create(FileName);
  try
    DoLoadFromFile(Ini);
  finally
    Ini.Free;
  end;
end;

// FUNCTION: MENU 0x00465050
procedure TIniObject.SaveToFile(FileName: string);
var
  Ini: TSafeIniFile;
begin
  Ini := TSafeIniFile.Create(FileName);
  try
    DoSaveToFile(Ini);
  finally
    Ini.Free;
  end;
end;

end.
