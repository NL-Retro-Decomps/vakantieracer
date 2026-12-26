// A player's saved game (SaveGame<n>.rcr), and how the menu tells the game about it in GAME.INI and RASER.INI.
// The names of the unit, the classes and the methods with a debug text are in Menu.exe; the others are ours.
unit DataPlayer;

interface

uses
  SysUtils, Classes, IniFiles, BaseData, DataCharResult, DataSettings, DataGameCharacter;

type
  TSaveGameHeader = class(TDataObject)
  private
    FName: TDataName;
    FFileNr: Integer;
    FUnk2C: Integer;
    FUnk30: Integer;
    FUnk34: Integer;
    FCurrentCharacter: TCharacterIndex;
  public
    function DumpToString: string; override;
    procedure LoadFromFile(FileName: string);
    procedure LoadFromStream(Stream: TDataStream); override;
    procedure SaveToStream(Stream: TDataStream); override;
    property Name: TDataName read FName;
    property FileNr: Integer read FFileNr;
  end;

  // The choices for a quick race
  TQRState = class(TDataObject)
  private
    FCharacter: TCharacterIndex;
    FTrack: Integer;
    FExtraCar: Boolean;
  public
    function DumpToString: string; override;
    procedure LoadFromStream(Stream: TDataStream); override;
    procedure SaveToStream(Stream: TDataStream); override;
    property Character: TCharacterIndex read FCharacter write FCharacter;
    property Track: Integer read FTrack write FTrack;
    property ExtraCar: Boolean read FExtraCar write FExtraCar;
  end;

  TSaveGame = class(TDataObject)
  private
    FHeader: TSaveGameHeader;
    FQRState: TQRState;
    FTrackToDrive: Integer;
    FSettings: TSettings;
    FResults: array[TCharacterIndex] of TCharResult;
    function GetName: TDataName;
    procedure SetName(Value: TDataName);
    function GetResult(Index: TCharacterIndex): TCharResult;
    function GetCurrentResult: TCharResult;
    function GetCurrentCharacter: TCharacterIndex;
    procedure SetCurrentCharacter(Value: TCharacterIndex);
    procedure WriteControlStuffToIni(Ini: TIniFile);
    procedure WriteQRStuffToIni(Ini: TIniFile);
    procedure WriteVRStuffToIni(Ini: TIniFile);
    procedure WriteRaserIni(Ini: TIniFile);
    procedure WriteGeneralStuffToIni(Ini: TIniFile);
  public
    constructor Create; override;
    constructor CreateNewPlayer(AName: string; AFileNr: Integer);
    destructor Destroy; override;
    function DumpToString: string; override;
    procedure Assign(Source: TDataObject); override;
    procedure LoadFromStream(Stream: TDataStream); override;
    procedure SaveToStream(Stream: TDataStream); override;
    procedure LoadFromFile(FileName: string);
    procedure SaveToFile(FileName: string);
    procedure WriteToInis;
    procedure ReadInstalledResolution;
    function HasWonAll: Boolean;
    property Name: TDataName read GetName write SetName;
    property QRState: TQRState read FQRState;
    property TrackToDrive: Integer read FTrackToDrive write FTrackToDrive;
    property Settings: TSettings read FSettings;
    property Results[Index: TCharacterIndex]: TCharResult read GetResult;
    property CurrentResult: TCharResult read GetCurrentResult;
    property CurrentCharacter: TCharacterIndex read GetCurrentCharacter write SetCurrentCharacter;
  end;

function ConvertVolume(Volume: Integer): Integer;

implementation

uses
  Math, CoolBug, DirectSound, MenuSoundUtils, MenuUtils, MenuData;

// From the menu's volume to the game's, which is logarithmic and the other way round
// FUNCTION: MENU 0x0046a1f0
function ConvertVolume(Volume: Integer): Integer;
var
  Low, High, Range, Part, Exponent: Double;
  Value: Integer;
begin
  Low := Log10(1);
  High := Log10(100);
  Range := High - Low;
  Part := (100 - Volume) / 100;
  Exponent := Part * Range + Low;
  Value := 100 - Trunc(Power(10, Exponent));
  if Value < 1 then
    Value := 1;
  if Value > 100 then
    Value := 100;
  Result := Value;
end;

{ TSaveGame }

// FUNCTION: MENU 0x0046a2c8
constructor TSaveGame.Create;
var
  I: TCharacterIndex;
begin
  Debug.InProc('TSaveGame.Create', []);
  inherited Create;
  FHeader := TSaveGameHeader.Create;
  FQRState := TQRState.Create;
  FSettings := TSettings.Create;
  for I := 0 to 4 do
    FResults[I] := TCharResult.Create;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046a3a4
destructor TSaveGame.Destroy;
var
  I: TCharacterIndex;
begin
  Debug.InProc('TSaveGame.Destroy', []);
  FreeAndNil(FHeader);
  FreeAndNil(FSettings);
  FreeAndNil(FQRState);
  for I := 0 to 4 do
    FResults[I].Free;
  inherited Destroy;
  Debug.ExitProc;
end;

// This takes over the header itself, not its contents.
// FUNCTION: MENU 0x0046a454
procedure TSaveGame.Assign(Source: TDataObject);
begin
  Debug.InProc('TSaveGame.Assign', []);
  inherited Assign(Source);
  FHeader := (Source as TSaveGame).FHeader;
  FSettings.Assign((Source as TSaveGame).FSettings);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046a4e4
procedure TSaveGame.LoadFromStream(Stream: TDataStream);
var
  I: TCharacterIndex;
begin
  Debug.InProc(ClassName + '.' + 'LoadFromStream', []);
  FHeader.LoadFromStream(Stream);
  FSettings.LoadFromStream(Stream);
  FQRState.LoadFromStream(Stream);
  for I := 0 to 4 do
    Results[I].LoadFromStream(Stream);
  Stream.ReadInteger(FTrackToDrive);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046a608
procedure TSaveGame.SaveToStream(Stream: TDataStream);
var
  I: TCharacterIndex;
begin
  Debug.InProc(ClassName + '.' + 'SaveToStream', []);
  FHeader.SaveToStream(Stream);
  FSettings.SaveToStream(Stream);
  FQRState.SaveToStream(Stream);
  for I := 0 to 4 do
    Results[I].SaveToStream(Stream);
  Stream.WriteInteger(FTrackToDrive);
  Debug.ExitProc;
end;






















































// FUNCTION: MENU 0x0046a72c
procedure TSaveGame.LoadFromFile(FileName: string);
var
  Stream: TDataStream;
begin
  Assert(Self <> nil, ' Self = nil: TSaveGame.LoadFromFile');
  Debug.InProc('TSaveGame.LoadFromFile', [], [FileName]);
  Stream := TDataStream.Create(FileName, fmOpenRead);
  try
    LoadFromStream(Stream);
    if SoundAvailable then
      SetMusicVolume(FSettings.MusicVolume);
  finally
    Stream.Free;
  end;
  ReadInstalledResolution;
  Debug.ExitProc;
end;










// FUNCTION: MENU 0x0046a89c
procedure TSaveGame.SaveToFile(FileName: string);
var
  Stream: TDataStream;
begin
  Assert(Self <> nil, ' Self = nil: TSaveGame.SaveToFile');
  Debug.InProc('TSaveGame.SaveToFile', [], [FileName]);
  Stream := TDataStream.Create(FileName, fmCreate);
  try
    SaveToStream(Stream);
  finally
    Stream.Free;
  end;
  Debug.ExitProc;
end;



// FUNCTION: MENU 0x0046a9f0
function TSaveGame.DumpToString: string;
var
  I: TCharacterIndex;
  S: string;
begin
  Assert(Self <> nil, ' Self = nil: TSaveGame.DumpToString');
  S := FHeader.DumpToString + '   curr char : ' + Data.Static.Characters[CurrentCharacter].Name + #13;
  S := S + '   difficulty (0=easy) : ' + IntToStr(Ord(FSettings.Difficulty)) + #13;
  S := S + '   tracktodrive : ' + IntToStr(FTrackToDrive) + #13;
  for I := 0 to 4 do
    S := S + Data.Static.Characters[I].Name + ' : ' + Results[I].DumpToString + #13;
  S := S + FSettings.DumpToString;
  Result := S;
end;

// FUNCTION: MENU 0x0046ac34
// KEEP: TSaveGame(nil).Name := TSaveGame(nil).Name;
function TSaveGame.GetName: TDataName;
begin
  Result := Copy(FHeader.FName, 1, 18);
end;

// FUNCTION: MENU 0x0046ac70
// KEEP: TSaveGame(nil).Name := '';
procedure TSaveGame.SetName(Value: TDataName);
begin
  if FHeader.FName <> Value then
    FHeader.FName := Copy(Value, 1, 18);
end;

// FUNCTION: MENU 0x0046acd8
// KEEP: TSaveGame(nil).Results[0];
function TSaveGame.GetResult(Index: TCharacterIndex): TCharResult;
begin
  Result := FResults[Index];
end;

{ TSaveGameHeader }

// FUNCTION: MENU 0x0046acfc
function TSaveGameHeader.DumpToString: string;
begin
  Result := 'Name : ' + FName + #10#13 + 'FileNr : ' + IntToStr(FFileNr);
end;

// FUNCTION: MENU 0x0046ade4
procedure TSaveGameHeader.LoadFromFile(FileName: string);
var
  Stream: TDataStream;
begin
  Debug.InProc(ClassName + '.' + 'LoadFromFile', [], [FileName]);
  Stream := TDataStream.Create(FileName, fmOpenRead);
  try
    LoadFromStream(Stream);
  finally
    Stream.Free;
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046af18
procedure TSaveGameHeader.LoadFromStream(Stream: TDataStream);
var
  Value: Integer;
begin
  Debug.InProc('TSaveGameHeader.LoadFromStream', [dfNoIndent]);
  Stream.ReadName(FName);
  Stream.ReadInteger(FFileNr);
  Stream.ReadInteger(Value);
  FCurrentCharacter := TCharacterIndex(Value);
end;

// FUNCTION: MENU 0x0046af9c
procedure TSaveGameHeader.SaveToStream(Stream: TDataStream);
begin
  Debug.InProc('TSaveGameHeader.SaveToStream', [dfNoIndent]);
  Stream.WriteName(FName);
  Stream.WriteInteger(FFileNr);
  Stream.WriteInteger(FCurrentCharacter);
end;

{ TSaveGame }

// FUNCTION: MENU 0x0046b01c
constructor TSaveGame.CreateNewPlayer(AName: string; AFileNr: Integer);
begin
  Debug.InProc(ClassName + '.' + 'CreateNewPlayer', [], [AName, AFileNr]);
  Create;
  Name := AName;
  FHeader.FFileNr := AFileNr;
  CurrentCharacter := 4;
  FSettings.Assign(Data.Static.Settings);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046b19c
// KEEP: TSaveGame(nil).CurrentResult;
function TSaveGame.GetCurrentResult: TCharResult;
begin
  Result := Results[CurrentCharacter];
end;

// FUNCTION: MENU 0x0046b1c4
procedure TSaveGame.WriteToInis;
var
  Ini: TIniFile;
begin
  Debug.InProc(ClassName + '.' + 'WriteToInis', []);
  Ini := TIniFile.Create(Data.Path + 'Game.ini');
  try
    WriteControlStuffToIni(Ini);
    WriteGeneralStuffToIni(Ini);
    case Data.MenuIni.PrevState of
      1: WriteQRStuffToIni(Ini);
      2: WriteVRStuffToIni(Ini);
    end;
  finally
    Ini.Free;
  end;
  Ini := TIniFile.Create(Data.Path + 'raser.ini');
  try
    WriteRaserIni(Ini);
  finally
    Ini.Free;
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046b3d8
// KEEP: TSaveGame(nil).WriteToInis;
procedure TSaveGame.WriteControlStuffToIni(Ini: TIniFile);
const
  INPUT = 'INPUT';
var
  Device, Sensitivity: Integer;
begin
  Debug.InProc(ClassName + '.' + 'WriteControlStuffToIni', []);
  case FSettings.Controls.ControlType of
    3:
      begin
        Device := 3;
        Sensitivity := FSettings.Controls.JoySensitivity;
      end;
    4:
      begin
        Device := 3;
        Sensitivity := FSettings.Controls.WheelSensitivity;
      end;
  else
    Device := FSettings.Controls.ControlType;
    Sensitivity := 50;
  end;
  Ini.WriteInteger(INPUT, 'DEVICE', Device);
  Ini.WriteInteger(INPUT, 'LEFT', FSettings.Controls.Left);
  Ini.WriteInteger(INPUT, 'RIGHT', FSettings.Controls.Right);
  Ini.WriteInteger(INPUT, 'UP', FSettings.Controls.Up);
  Ini.WriteInteger(INPUT, 'DOWN', FSettings.Controls.Down);
  Ini.WriteInteger(INPUT, 'EXTRA1', FSettings.Controls.Extra1);
  Ini.WriteInteger(INPUT, 'EXTRA2', FSettings.Controls.Extra2);
  Ini.WriteInteger(INPUT, 'EXTRA3', FSettings.Controls.Extra3);
  Ini.WriteInteger(INPUT, 'SENSITIVITY', Sensitivity);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046b6b0
// KEEP: TSaveGame(nil).WriteToInis;
procedure TSaveGame.WriteQRStuffToIni(Ini: TIniFile);
const
  PLAYER = 'PLAYER';
begin
  Debug.InProc(ClassName + '.' + 'WriteQRStuffToIni', []);
  Ini.WriteInteger(PLAYER, 'MONEY', 0);
  if FQRState.ExtraCar then
    Ini.WriteInteger(PLAYER, 'CAR', 5)
  else
    Ini.WriteInteger(PLAYER, 'CAR', Data.Static.Characters[FQRState.Character].IndexInGame);
  Ini.WriteInteger(PLAYER, 'DAMAGE', 0);
  Ini.WriteInteger(PLAYER, 'TURBO_AMOUNT', 100);
  Ini.WriteBool(PLAYER, 'MOTOR', True);
  Ini.WriteBool(PLAYER, 'BANDEN', True);
  Ini.WriteBool(PLAYER, 'ABS', True);
  Ini.WriteBool(PLAYER, 'VERSNELLINGSBAK', True);
  Ini.WriteInteger(PLAYER, 'POSITION', 4);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046b920
// KEEP: TSaveGame(nil).WriteToInis;
procedure TSaveGame.WriteVRStuffToIni(Ini: TIniFile);
const
  PLAYER = 'PLAYER';
begin
  Debug.InProc(ClassName + '.' + 'WriteVRStuffToIni', []);
  Ini.WriteInteger(PLAYER, 'MONEY', CurrentResult.Points);
  Ini.WriteInteger(PLAYER, 'CAR', Data.Static.Characters[CurrentCharacter].IndexInGame);
  Ini.WriteInteger(PLAYER, 'DAMAGE', CurrentResult.Damage);
  Ini.WriteBool(PLAYER, 'MOTOR', CurrentResult.HasTuneUp(0));
  Ini.WriteBool(PLAYER, 'BANDEN', CurrentResult.HasTuneUp(1));
  Ini.WriteBool(PLAYER, 'ABS', CurrentResult.HasTuneUp(2));
  Ini.WriteBool(PLAYER, 'VERSNELLINGSBAK', CurrentResult.HasTuneUp(3));
  Ini.WriteInteger(PLAYER, 'TURBO_AMOUNT', CurrentResult.Turbo);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046bb9c
// KEEP: TSaveGame(nil).WriteToInis;
procedure TSaveGame.WriteRaserIni(Ini: TIniFile);
const
  SOUND = 'SOUND';
begin
  Ini.WriteInteger('PROGRAM', 'RESOLUTION', FSettings.Resolution);
  if FSettings.MusicOn then
    Ini.WriteInteger(SOUND, 'MUSICVOLUME', ConvertVolume(FSettings.MusicVolume))
  else
    Ini.WriteInteger(SOUND, 'MUSICVOLUME', 0);
  if FSettings.EffectsOn then
    Ini.WriteInteger(SOUND, 'SFXVOLUME', ConvertVolume(FSettings.EffectsVolume))
  else
    Ini.WriteInteger(SOUND, 'SFXVOLUME', 0);
  if FSettings.VoicesOn then
    Ini.WriteInteger(SOUND, 'POLICEVOLUME', ConvertVolume(FSettings.VoicesVolume))
  else
    Ini.WriteInteger(SOUND, 'POLICEVOLUME', 0);
  Ini.WriteInteger('directx', 'index', FSettings.DriverIndex);
  Debug.WriteString('RASER.INI : [directx] index=' + IntToStr(FSettings.DriverIndex));
  if FSettings.HasDriverGuid then
  begin
    Ini.WriteString('directx', 'guid', GuidToText(FSettings.DriverGuid));
    Debug.WriteString('RASER.INI : [directx] guid=' + GuidToText(FSettings.DriverGuid));
  end
  else
    Debug.WriteString('not writing guid!');
  Ini.WriteInteger('program', 'resolution', FSettings.Resolution);
  Debug.WriteString('RASER.INI : [program] resolution=' + IntToStr(FSettings.Resolution));
  Ini.WriteInteger('program', 'focus', FSettings.RenderFocus);
  Debug.WriteString('RASER.INI : [program] focus=' + IntToStr(FSettings.RenderFocus));
end;

{ TQRState }

// FUNCTION: MENU 0x0046bfbc
function TQRState.DumpToString: string;
begin
end;

// FUNCTION: MENU 0x0046bfcc
procedure TQRState.LoadFromStream(Stream: TDataStream);
var
  Value: Integer;
begin
  Debug.InProc(ClassName + '.' + 'LoadFromStream', []);
  inherited LoadFromStream(Stream);
  Stream.ReadInteger(Value);
  FCharacter := TCharacterIndex(Value);
  Stream.ReadInteger(FTrack);
  Stream.ReadBoolean(FExtraCar);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046c0d4
procedure TQRState.SaveToStream(Stream: TDataStream);
begin
  Debug.InProc(ClassName + '.' + 'SaveToStream', []);
  inherited SaveToStream(Stream);
  Stream.WriteInteger(FCharacter);
  Stream.WriteInteger(FTrack);
  Stream.WriteBoolean(FExtraCar);
  Debug.ExitProc;
end;

{ TSaveGame }

// FUNCTION: MENU 0x0046c1d8
// KEEP: TSaveGame(nil).WriteToInis;
procedure TSaveGame.WriteGeneralStuffToIni(Ini: TIniFile);
begin
  Debug.InProc(ClassName + '.' + 'WriteGeneralStuffToIni', []);
  Ini.WriteInteger('ETAPPE', 'ETAPPE', Data.Static.Tracks[FTrackToDrive].IndexInGame);
  Ini.WriteInteger('OPTIONS', 'NRLAPS', Data.Static.Tracks[FTrackToDrive].NrLaps);
  Ini.WriteInteger('LEAGUE', 'LEAGUE', Ord(FSettings.Difficulty));
  Ini.WriteInteger('gfx options', 'gamma', FSettings.Gamma);
  Debug.WriteString('RASER.INI : [gfx options] gamma=' + IntToStr(FSettings.Gamma));
  Ini.WriteBool('gfx options', 'alpha_blending', FSettings.AlphaBlending);
  Debug.WriteString('RASER.INI : [gfx options] alpha_blending=' + IntToStr(Ord(FSettings.AlphaBlending)));
  Ini.WriteBool('options', 'waitvbl', FSettings.WaitVbl);
  Debug.WriteString('RASER.INI : [options] waitvbl=' + IntToStr(Ord(FSettings.WaitVbl)));
  if FSettings.BilinearFiltering then
  begin
    Ini.WriteInteger('options', 'filter', 2);
    Debug.WriteString('RASER.INI : [options] filter=2');
  end
  else
  begin
    Ini.WriteInteger('options', 'filter', 0);
    Debug.WriteString('RASER.INI : [options] filter=0');
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046c63c
procedure TSaveGame.ReadInstalledResolution;
var
  Ini: TIniFile;
begin
  Debug.InProc(ClassName + '.' + 'ReadInstalledResolution', []);
  Ini := TIniFile.Create(Data.Path + 'raser.ini');
  try
    FSettings.Resolution := Ini.ReadInteger('PROGRAM', 'RESOLUTION', 3);
  finally
    Ini.Free;
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046c7d0
// KEEP: TSaveGame(nil).CurrentCharacter;
function TSaveGame.GetCurrentCharacter: TCharacterIndex;
begin
  Result := FHeader.FCurrentCharacter;
end;

// FUNCTION: MENU 0x0046c7ec
// KEEP: TSaveGame(nil).CurrentCharacter := 0;
procedure TSaveGame.SetCurrentCharacter(Value: TCharacterIndex);
begin
  FHeader.FCurrentCharacter := Value;
end;

// FUNCTION: MENU 0x0046c808
function TSaveGame.HasWonAll: Boolean;
var
  I: TCharacterIndex;
begin
  Result := True;
  for I := 0 to 4 do
    if not Results[I].HasWon then
    begin
      Result := False;
      Break;
    end;
end;

end.
