// The result of a race, which the game leaves in GAME.INI. The names of the unit, the classes, DoLoadFromFile
// and LoadFromFile are in Menu.exe; the others are ours, after the names in GAME.INI.
unit DataGameIni;

interface

uses
  SysUtils, Classes, BaseData, IniStuff, DataGameCharacter;

type
  // Nothing in Menu.exe uses the fields that are called FUnk.
  TOtherRacer = class
  private
    FCharacter: TCharacterIndex;
    FPlace: Integer; // likely: the game writes the car, the place and the time; nothing in Menu.exe uses it
    FTime: Integer;
  public
    property Character: TCharacterIndex read FCharacter write FCharacter;
    property Time: Integer read FTime write FTime;
  end;

  TGameIni = class(TDataObject)
  private
    FDamage: Integer;
    FMoney: Integer;
    FFinished: Boolean;
    FTrackTime: Integer;
    FUnk14: Integer;
    FTurboAmount: Integer;
    FLapTimes: TIntegerList;
    FUnk20: Integer;
    FUnk24: Integer;
    FRacers: TList;
    procedure DoLoadFromFile(Ini: TSafeIniFile);
    function GetRacer(Index: Integer): TOtherRacer;
    function GetLapTime(Index: Integer): Integer;
  public
    constructor Create; override;
    destructor Destroy; override;
    function DumpToString: string; override;
    procedure LoadFromFile(FileName: string);
    property Damage: Integer read FDamage;
    property Money: Integer read FMoney;
    property Finished: Boolean read FFinished;
    property TrackTime: Integer read FTrackTime;
    property TurboAmount: Integer read FTurboAmount;
    property Racers[Index: Integer]: TOtherRacer read GetRacer;
    property LapTimes[Index: Integer]: Integer read GetLapTime;
  end;

implementation

uses
  CoolBug, MenuData;

// FUNCTION: MENU 0x004696fc
constructor TGameIni.Create;
begin
  inherited Create;
  FRacers := TList.Create;
  FLapTimes := TIntegerList.Create;
end;

// Bugs of the original: the loop skips the first racer, and FreeMem does not call the destructor.
// FUNCTION: MENU 0x00469764
destructor TGameIni.Destroy;
var
  I: Integer;
begin
  for I := 1 to FRacers.Count - 1 do
    FreeMem(FRacers[I]);
  FRacers.Free;
  FLapTimes.Free;
  inherited Destroy;
end;

// FUNCTION: MENU 0x004697e8
// KEEP: TGameIni(nil).LoadFromFile('');
procedure TGameIni.DoLoadFromFile(Ini: TSafeIniFile);
const
  PLAYER = 'PLAYER';
var
  I: Integer;
  Line, Ident: string;
  Racer: TOtherRacer;
  List: TStringList;
begin
  Debug.InProc(ClassName + '.' + 'DoLoadFromFile', []);
  FDamage := Ini.ReadInteger(PLAYER, 'DAMAGE', 0);
  FMoney := Ini.ReadInteger(PLAYER, 'MONEY', 0);
  FTurboAmount := Ini.ReadInteger(PLAYER, 'TURBO_AMOUNT', 0);
  FFinished := Ini.ReadBool(PLAYER, 'FINISHED', False);
  FTrackTime := Ini.ReadInteger(PLAYER, 'TRACKTIME', 0);
  for I := 0 to 4 do
    if Ini.ValueExists(PLAYER, 'LAP_' + IntToStr(I + 1) + '_TIME') then
      FLapTimes.Add(Ini.ReadInteger(PLAYER, 'LAP_' + IntToStr(I + 1) + '_TIME', 0));
  for I := 0 to 3 do
  begin
    Ident := IntToStr(I);
    List := TStringList.Create;
    Line := Ini.ReadList('RACERS', Ident, List);
    Racer := TOtherRacer.Create;
    try
      Racer.Character := Data.Static.GetCharacterByGameIndex(StrToInt(List[0]));
      Debug.WriteString('read char : ' + Data.Static.Characters[Racer.Character].Name);
      Racer.Time := StrToInt(List[2]);
      FRacers.Add(Racer);
    finally
      List.Free;
    end;
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x00469be8
function TGameIni.DumpToString: string;
begin
  Result := 'game.ini';
end;

// FUNCTION: MENU 0x00469c1c
// KEEP: TGameIni(nil).Racers[0];
function TGameIni.GetRacer(Index: Integer): TOtherRacer;
begin
  Result := FRacers[Index];
end;

// FUNCTION: MENU 0x00469c40
// KEEP: TGameIni(nil).LapTimes[0];
function TGameIni.GetLapTime(Index: Integer): Integer;
begin
  Result := FLapTimes[Index];
end;

// FUNCTION: MENU 0x00469c64
procedure TGameIni.LoadFromFile(FileName: string);
var
  Ini: TSafeIniFile;
begin
  Debug.InProc(ClassName + '.' + 'TGameIni.LoadFromFile', [], [FileName]);
  Ini := TSafeIniFile.Create(FileName);
  try
    DoLoadFromFile(Ini);
  finally
    Ini.Free;
  end;
  Debug.ExitProc;
end;

end.
