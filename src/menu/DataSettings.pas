// The settings of a player. The names of the unit, the classes, GetKeySettingByIndex and the fields in the
// DumpToString functions are in Menu.exe; the others are ours, after the names in STATIC.INI.
unit DataSettings;

interface

uses
  SysUtils, BaseData, IniStuff;

type
  TDifficulty = (dfEasy, dfMedium, dfHard);

  TControls = class(TDataObject)
  private
    FUp: Integer;
    FDown: Integer;
    FLeft: Integer;
    FRight: Integer;
    FExtra1: Integer;
    FExtra2: Integer;
    FExtra3: Integer;
    FControlType: Integer;
    FJoySensitivity: Integer;
    FWheelSensitivity: Integer;
  public
    function DumpToString: string; override;
    procedure Assign(Source: TDataObject); override;
    procedure SaveToStream(Stream: TDataStream); override;
    procedure LoadFromStream(Stream: TDataStream); override;
    function GetKeySettingByIndex(Index: Integer): Integer;
    procedure LoadFromIniFile(Ini: TSafeIniFile);
    property Up: Integer read FUp write FUp;
    property Down: Integer read FDown write FDown;
    property Left: Integer read FLeft write FLeft;
    property Right: Integer read FRight write FRight;
    property Extra1: Integer read FExtra1 write FExtra1;
    property Extra2: Integer read FExtra2 write FExtra2;
    property Extra3: Integer read FExtra3 write FExtra3;
    property ControlType: Integer read FControlType write FControlType;
    property JoySensitivity: Integer read FJoySensitivity write FJoySensitivity;
    property WheelSensitivity: Integer read FWheelSensitivity write FWheelSensitivity;
  end;

  TSettings = class(TDataObject)
  private
    FDifficulty: TDifficulty;
    FControls: TControls;
    FEffectsVolume: Integer;
    FVoicesVolume: Integer;
    FMusicVolume: Integer;
    FEffectsOn: Boolean;
    FMusicOn: Boolean;
    FVoicesOn: Boolean;
    FShowStartInfo: Boolean;
    FDriverIndex: Integer;
    FDriverGuid: PGUID;
    FHasDriverGuid: Boolean;
    FResolution: Integer;
    FGamma: Integer;
    FBilinearFiltering: Boolean;
    FAlphaBlending: Boolean;
    FRenderFocus: Integer;
    FWaitVbl: Boolean;
    procedure SetEffectsVolume(Value: Integer);
    procedure SetMusicVolume(Value: Integer);
    procedure SetRenderFocus(Value: Integer);
  public
    constructor Create; override;
    destructor Destroy; override;
    function DumpToString: string; override;
    procedure Assign(Source: TDataObject); override;
    procedure SaveToStream(Stream: TDataStream); override;
    procedure LoadFromStream(Stream: TDataStream); override;
    procedure LoadFromIniFile(Ini: TSafeIniFile);
    property Difficulty: TDifficulty read FDifficulty write FDifficulty;
    property Controls: TControls read FControls;
    property Resolution: Integer read FResolution write FResolution;
    property EffectsVolume: Integer read FEffectsVolume write SetEffectsVolume;
    property VoicesVolume: Integer read FVoicesVolume write FVoicesVolume;
    property MusicVolume: Integer read FMusicVolume write SetMusicVolume;
    property EffectsOn: Boolean read FEffectsOn write FEffectsOn;
    property MusicOn: Boolean read FMusicOn write FMusicOn;
    property VoicesOn: Boolean read FVoicesOn write FVoicesOn;
    property ShowStartInfo: Boolean read FShowStartInfo write FShowStartInfo;
    property AlphaBlending: Boolean read FAlphaBlending write FAlphaBlending;
    property BilinearFiltering: Boolean read FBilinearFiltering write FBilinearFiltering;
    property WaitVbl: Boolean read FWaitVbl write FWaitVbl;
    property Gamma: Integer read FGamma write FGamma;
    property RenderFocus: Integer read FRenderFocus write SetRenderFocus;
    property DriverGuid: PGUID read FDriverGuid write FDriverGuid;
    property HasDriverGuid: Boolean read FHasDriverGuid write FHasDriverGuid;
    property DriverIndex: Integer read FDriverIndex write FDriverIndex;
  end;

implementation

uses
  CoolBug;

{ TSettings }

// FUNCTION: MENU 0x0048f7e4
constructor TSettings.Create;
begin
  Debug.InProc('TSettings.Create', []);
  inherited Create;
  FControls := TControls.Create;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048f878
destructor TSettings.Destroy;
begin
  Debug.InProc('TSettings.Destroy', []);
  inherited Destroy;
  FControls.Free;
  FControls := nil;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048f8fc
procedure TSettings.Assign(Source: TDataObject);
begin
  Debug.InProc('TSettings.Assign', []);
  inherited Assign(Source);
  FResolution := (Source as TSettings).FResolution;
  FEffectsVolume := (Source as TSettings).FEffectsVolume;
  FVoicesVolume := (Source as TSettings).FVoicesVolume;
  FMusicVolume := (Source as TSettings).FMusicVolume;
  FEffectsOn := (Source as TSettings).FEffectsOn;
  FMusicOn := (Source as TSettings).FMusicOn;
  FVoicesOn := (Source as TSettings).FVoicesOn;
  FShowStartInfo := (Source as TSettings).FShowStartInfo;
  FAlphaBlending := (Source as TSettings).FAlphaBlending;
  FBilinearFiltering := (Source as TSettings).FBilinearFiltering;
  FWaitVbl := (Source as TSettings).FWaitVbl;
  FGamma := (Source as TSettings).FGamma;
  FRenderFocus := (Source as TSettings).FRenderFocus;
  FDriverGuid := (Source as TSettings).FDriverGuid;
  FHasDriverGuid := (Source as TSettings).FHasDriverGuid;
  FDriverIndex := (Source as TSettings).FDriverIndex;
  FControls.Assign((Source as TSettings).FControls);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048fae4
procedure TSettings.LoadFromStream(Stream: TDataStream);
var
  Value: Integer;
begin
  Debug.InProc('Settings.LoadFromStream', [dfNoIndent]);
  Stream.ReadInteger(Value);
  FDifficulty := TDifficulty(Value);
  Stream.ReadInteger(FResolution);
  Stream.ReadInteger(FEffectsVolume);
  Stream.ReadInteger(FMusicVolume);
  Stream.ReadInteger(FVoicesVolume);
  Stream.ReadBoolean(FEffectsOn);
  Stream.ReadBoolean(FMusicOn);
  Stream.ReadBoolean(FVoicesOn);
  Stream.ReadBoolean(FShowStartInfo);
  Stream.ReadBoolean(FAlphaBlending);
  Stream.ReadBoolean(FBilinearFiltering);
  Stream.ReadBoolean(FWaitVbl);
  Stream.ReadInteger(FGamma);
  Stream.ReadInteger(FDriverIndex);
  Stream.ReadInteger(FRenderFocus);
  FControls.LoadFromStream(Stream);
end;

// FUNCTION: MENU 0x0048fc14
procedure TSettings.SaveToStream(Stream: TDataStream);
begin
  Debug.InProc('Settings.SaveToStream', [dfNoIndent]);
  Stream.WriteInteger(Ord(FDifficulty));
  Stream.WriteInteger(FResolution);
  Stream.WriteInteger(FEffectsVolume);
  Stream.WriteInteger(FMusicVolume);
  Stream.WriteInteger(FVoicesVolume);
  Stream.WriteBoolean(FEffectsOn);
  Stream.WriteBoolean(FMusicOn);
  Stream.WriteBoolean(FVoicesOn);
  Stream.WriteBoolean(FShowStartInfo);
  Stream.WriteBoolean(FAlphaBlending);
  Stream.WriteBoolean(FBilinearFiltering);
  Stream.WriteBoolean(FWaitVbl);
  Stream.WriteInteger(FGamma);
  Stream.WriteInteger(FDriverIndex);
  Stream.WriteInteger(FRenderFocus);
  FControls.SaveToStream(Stream);
end;

// FUNCTION: MENU 0x0048fd40
// KEEP: TSettings(nil).EffectsVolume := 0;
procedure TSettings.SetEffectsVolume(Value: Integer);
begin
  FEffectsVolume := Value;
end;

// FUNCTION: MENU 0x0048fd5c
function TSettings.DumpToString: string;
var
  S: string;
begin
  S := 'MusicVolume : ' + IntToStr(FMusicVolume) + #10#13;
  S := S + 'FEffectsVolume : ' + IntToStr(FEffectsVolume) + #10#13;
  S := S + 'FResolution  : ' + IntToStr(FResolution) + #10#13;
  S := S + 'FRenderFocus : ' + IntToStr(FRenderFocus) + #10#13;
  S := S + FControls.DumpToString;
  Result := S;
end;

{ TControls }

// FUNCTION: MENU 0x0048fee0
procedure TControls.Assign(Source: TDataObject);
begin
  inherited Assign(Source);
  FUp := (Source as TControls).FUp;
  FDown := (Source as TControls).FDown;
  FLeft := (Source as TControls).FLeft;
  FRight := (Source as TControls).FRight;
  FExtra1 := (Source as TControls).FExtra1;
  FExtra2 := (Source as TControls).FExtra2;
  FExtra3 := (Source as TControls).FExtra3;
  FControlType := (Source as TControls).FControlType;
  FJoySensitivity := (Source as TControls).FJoySensitivity;
  FWheelSensitivity := (Source as TControls).FWheelSensitivity;
end;

// FUNCTION: MENU 0x0048ffe4
function TControls.DumpToString: string;
var
  S: string;
begin
  S := 'FUp : ' + IntToStr(FUp) + #13;
  S := S + 'FDown : ' + IntToStr(FDown) + #13;
  S := S + 'FLeft : ' + IntToStr(FLeft) + #13;
  S := S + 'FRight : ' + IntToStr(FRight) + #13;
  Result := S;
end;

























































// FUNCTION: MENU 0x00490138
function TControls.GetKeySettingByIndex(Index: Integer): Integer;
begin
  case Index of
    0: Result := FUp;
    1: Result := FDown;
    2: Result := FLeft;
    3: Result := FRight;
    4: Result := FExtra1;
    5: Result := FExtra2;
    6: Result := FExtra3;
  else
    Result := -1;
    Assert(False, 'ill. index GetKeySettingByIndex');
  end;
end;

// FUNCTION: MENU 0x00490230
procedure TControls.LoadFromIniFile(Ini: TSafeIniFile);
const
  SECTION = 'DEFAULTSETTINGS';
begin
  FUp := Ini.ReadInteger(SECTION, 'UP', 1);
  FDown := Ini.ReadInteger(SECTION, 'Down', 1);
  FLeft := Ini.ReadInteger(SECTION, 'Left', 1);
  FRight := Ini.ReadInteger(SECTION, 'Right', 1);
  FExtra1 := Ini.ReadInteger(SECTION, 'Extra1', 1);
  FExtra2 := Ini.ReadInteger(SECTION, 'Extra2', 1);
  FExtra3 := Ini.ReadInteger(SECTION, 'Extra3', 1);
  FControlType := Ini.ReadInteger(SECTION, 'ControlType', 1);
  FJoySensitivity := Ini.ReadInteger(SECTION, 'JoySensitivity', 1);
  FWheelSensitivity := Ini.ReadInteger(SECTION, 'WheelSensitivity', 1);
end;

// FUNCTION: MENU 0x00490414
procedure TControls.LoadFromStream(Stream: TDataStream);
begin
  Stream.ReadInteger(FUp);
  Stream.ReadInteger(FDown);
  Stream.ReadInteger(FLeft);
  Stream.ReadInteger(FRight);
  Stream.ReadInteger(FExtra1);
  Stream.ReadInteger(FExtra2);
  Stream.ReadInteger(FExtra3);
  Stream.ReadInteger(FControlType);
  Stream.ReadInteger(FJoySensitivity);
  Stream.ReadInteger(FWheelSensitivity);
end;

// FUNCTION: MENU 0x004904b0
procedure TControls.SaveToStream(Stream: TDataStream);
begin
  Stream.WriteInteger(FUp);
  Stream.WriteInteger(FDown);
  Stream.WriteInteger(FLeft);
  Stream.WriteInteger(FRight);
  Stream.WriteInteger(FExtra1);
  Stream.WriteInteger(FExtra2);
  Stream.WriteInteger(FExtra3);
  Stream.WriteInteger(FControlType);
  Stream.WriteInteger(FJoySensitivity);
  Stream.WriteInteger(FWheelSensitivity);
end;

{ TSettings }

// FUNCTION: MENU 0x0049054c
procedure TSettings.LoadFromIniFile(Ini: TSafeIniFile);
const
  SECTION = 'DEFAULTSETTINGS';
var
  Value: Integer;
begin
  Value := Ini.ReadInteger(SECTION, 'DIFFICULTY', 1);
  FDifficulty := TDifficulty(Value);
  FResolution := Ini.ReadInteger(SECTION, 'RESOLUTION', 1);
  FMusicVolume := Ini.ReadInteger(SECTION, 'MUSICVOLUME', 100);
  FEffectsVolume := Ini.ReadInteger(SECTION, 'FXVOLUME', 100);
  FVoicesVolume := Ini.ReadInteger(SECTION, 'VOICESVOLUME', 100);
  FMusicOn := Ini.ReadBool(SECTION, 'MUSICON', True);
  FEffectsOn := Ini.ReadBool(SECTION, 'FXON', True);
  FVoicesOn := Ini.ReadBool(SECTION, 'VOICESON', True);
  FShowStartInfo := Ini.ReadBool(SECTION, 'SHOWSTARTINFO', True);
  FAlphaBlending := Ini.ReadBool(SECTION, 'AlphaBlending', True);
  FBilinearFiltering := Ini.ReadBool(SECTION, 'BiliniarFiltering', True);
  FWaitVbl := Ini.ReadBool(SECTION, 'WaitVbl', False);
  FGamma := Ini.ReadInteger(SECTION, 'Gamma', 0);
  FRenderFocus := Ini.ReadInteger(SECTION, 'RenderFocus', 0);
  FDriverIndex := Ini.ReadInteger(SECTION, 'DriverIndex', 0);
  FControls.LoadFromIniFile(Ini);
end;

// FUNCTION: MENU 0x00490840
// KEEP: TSettings(nil).MusicVolume := 0;
procedure TSettings.SetMusicVolume(Value: Integer);
begin
  FMusicVolume := Value;
end;

// FUNCTION: MENU 0x0049085c
// KEEP: TSettings(nil).RenderFocus := 0;
procedure TSettings.SetRenderFocus(Value: Integer);
begin
  FRenderFocus := Value;
  Debug.WriteString('setting renderfocus to : ' + IntToStr(FRenderFocus));
end;

end.
