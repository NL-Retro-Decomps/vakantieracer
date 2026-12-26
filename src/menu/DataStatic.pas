// Everything the menu reads from STATIC.INI. The names of the unit, the classes, Create, Destroy,
// DumpToString, LoadFromIniFile and GetCharacterByGameIndex are in Menu.exe; the others are ours.
unit DataStatic;

interface

uses
  SysUtils, Classes, BaseData, IniStuff, DataTrack, DataTuneUp, DataGameCharacter, DataSettings;

type
  // A prize of the wheel of fortune
  TWheelPrize = class(TDataObject)
  private
    FIsTuneUp: Boolean;
    FValue: Integer;
    FWinText: string;
    FImageFile: string;
  public
    function DumpToString: string; override;
    property IsTuneUp: Boolean read FIsTuneUp write FIsTuneUp;
    property Value: Integer read FValue write FValue;
    property WinText: string read FWinText write FWinText;
    property ImageFile: string read FImageFile write FImageFile;
  end;

  TStatic = class(TDataObject)
  private
    FUnk4: Integer;
    FCharacters: array[TCharacterIndex] of TGameCharacter;
    FTuneUps: array[TTuneUpIndex] of TTuneUp;
    FSettings: TSettings;
    FTracks: TDataList;
    FWheelPrizes: TDataList;
    FRepairCost: Integer;
    FTurboOilCost: Integer;
    FCriticalDamage: Integer;
    FLowPoints: Integer;
    FWavs: TStringList;
    function GetCharacter(Index: TCharacterIndex): TGameCharacter;
    function GetTrack(Index: Integer): TTrack;
    function GetTuneUp(Index: TTuneUpIndex): TTuneUp;
    function GetWheelPrize(Index: Integer): TWheelPrize;
    function GetWav(Index: Integer): string;
  public
    constructor Create; override;
    destructor Destroy; override;
    function DumpToString: string; override;
    procedure Assign(Source: TDataObject); override;
    function TrackCount: Integer;
    procedure LoadFromIniFile(FileName: string);
    function GetCharacterByGameIndex(Index: Integer): TCharacterIndex;
    property Characters[Index: TCharacterIndex]: TGameCharacter read GetCharacter;
    property Tracks[Index: Integer]: TTrack read GetTrack;
    property TuneUps[Index: TTuneUpIndex]: TTuneUp read GetTuneUp;
    property WheelPrizes[Index: Integer]: TWheelPrize read GetWheelPrize;
    property Wavs[Index: Integer]: string read GetWav;
    property Settings: TSettings read FSettings;
    property RepairCost: Integer read FRepairCost;
    property TurboOilCost: Integer read FTurboOilCost;
    property CriticalDamage: Integer read FCriticalDamage;
    property LowPoints: Integer read FLowPoints;
  end;

implementation

uses
  CoolBug;

// FUNCTION: MENU 0x0046cd64
procedure TStatic.Assign(Source: TDataObject);
begin
  inherited Assign(Source);
end;

// FUNCTION: MENU 0x0046cd80
constructor TStatic.Create;
var
  I: TCharacterIndex;
  J: TTuneUpIndex;
begin
  Debug.InProc('TStatic.Create', []);
  inherited Create;
  FSettings := TSettings.Create;
  FWheelPrizes := TDataList.Create(TWheelPrize);
  FTracks := TDataList.Create(TTrack);
  FWavs := TStringList.Create;
  for I := 0 to 4 do
  begin
    FCharacters[I] := TGameCharacter.Create;
    FCharacters[I].Index := I;
  end;
  for J := 0 to 3 do
    FTuneUps[J] := TTuneUp.Create;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046ceac
destructor TStatic.Destroy;
var
  I: TCharacterIndex;
  J: TTuneUpIndex;
begin
  Debug.InProc('TStatic.Destroy', []);
  FTracks.Clear;
  FTracks.Free;
  FTracks := nil;
  FSettings.Free;
  FSettings := nil;
  FWheelPrizes.Clear;
  FreeAndNil(FWheelPrizes);
  FreeAndNil(FWavs);
  for I := 0 to 4 do
    FCharacters[I].Free;
  for J := 0 to 3 do
    FTuneUps[J].Free;
  inherited Destroy;
  Debug.ExitProc;
end;





























// FUNCTION: MENU 0x0046cfa8
function TStatic.DumpToString: string;
var
  S: string;
  I: TCharacterIndex;
  J: TTuneUpIndex;
begin
  Debug.InProc('TStatic.DumpToString', [dfNoIndent]);
  Assert(Self <> nil, ' Self = nil: TStatic.DumpToString');
  for I := 0 to 4 do
    S := S + FCharacters[I].DumpToString;
  for J := 0 to 3 do
    S := S + FTuneUps[J].DumpToString;
  S := S + FTracks.DumpToString;
  Result := S;
end;

// FUNCTION: MENU 0x0046d11c
// KEEP: TStatic(nil).Characters[0];
function TStatic.GetCharacter(Index: TCharacterIndex): TGameCharacter;
begin
  Result := FCharacters[Index];
end;

// FUNCTION: MENU 0x0046d140
// KEEP: TStatic(nil).Tracks[0];
function TStatic.GetTrack(Index: Integer): TTrack;
begin
  Result := FTracks[Index] as TTrack;
end;

// FUNCTION: MENU 0x0046d170
function TStatic.TrackCount: Integer;
begin
  Result := FTracks.Count;
end;

// FUNCTION: MENU 0x0046d190
procedure TStatic.LoadFromIniFile(FileName: string);
const
  GARAGE = 'GARAGE';
var
  Ini: TSafeIniFile;
  List: TStringList;
  Track: TTrack;
  I, Count: Integer;
  C: TCharacterIndex;
  T: TTuneUpIndex;
  Prize: TWheelPrize;
begin
  Debug.InProc(ClassName + '.' + 'LoadFromIniFile', []);
  Ini := nil;
  List := nil;
  try
    Ini := TSafeIniFile.Create(FileName);
    List := TStringList.Create;
    try
      FRepairCost := Ini.ReadInteger(GARAGE, 'RepairCost', 15);
      FTurboOilCost := Ini.ReadInteger(GARAGE, 'TurboOilCost', 20);
      FCriticalDamage := Ini.ReadInteger(GARAGE, 'CriticalDamage', 70);
      FLowPoints := Ini.ReadInteger(GARAGE, 'LowPoints', 30);
      Count := Ini.ReadInteger('WOFPRIZES', 'count', 0);
      for I := 0 to Count - 1 do
      begin
        Prize := TWheelPrize.Create;
        Prize.IsTuneUp := Ini.ReadBool('WOFPRIZES', IntToStr(I) + 'istuneup', False);
        Prize.Value := Ini.ReadInteger('WOFPRIZES', IntToStr(I) + 'value', 20);
        Prize.WinText := Ini.ReadString('WOFPRIZES', IntToStr(I) + 'WinText', '...');
        Prize.ImageFile := Ini.ReadString('WOFPRIZES', IntToStr(I) + 'ImageFile', '');
        FWheelPrizes.Add(Prize);
      end;
      Count := Ini.ReadInteger('WAVS', 'count', 0);
      for I := 0 to Count - 1 do
        FWavs.Add(Ini.ReadString('WAVS', IntToStr(I), '...'));
      Count := Ini.ReadInteger('GENERAL', 'trackcount', 0);
      for I := 0 to Count - 1 do
      begin
        Track := TTrack.Create;
        Track.LoadFromIniFile(I, Ini);
        FTracks.Add(Track);
      end;
      for C := 0 to 4 do
        FCharacters[C].LoadFromIniFile(Ini, C);
      for T := 0 to 3 do
        FTuneUps[T].LoadFromIniFile(Ini, T);
      FSettings.LoadFromIniFile(Ini);
    except
      Debug.WriteString('problem reading static.ini');
      raise;
    end;
  finally
    Ini.Free;
    List.Free;
  end;
  Debug.ExitProc;
end;














// FUNCTION: MENU 0x0046d784
function TStatic.GetCharacterByGameIndex(Index: Integer): TCharacterIndex;
var
  I: TCharacterIndex;
  Found: Boolean;
begin
  Assert(Self <> nil, ' Self = nil: GetCharacterByGameIndex');
  Result := 0;
  Found := False;
  for I := 0 to 4 do
    if Characters[I].IndexInGame = Index then
    begin
      Result := I;
      Found := True;
      Break;
    end;

  Assert(Found = True, 'charby index not found ' + IntToStr(Index) + ' : ' + ClassName + '.' + 'GetCharacterByGameIndex');
end;

// FUNCTION: MENU 0x0046d93c
// KEEP: TStatic(nil).TuneUps[0];
function TStatic.GetTuneUp(Index: TTuneUpIndex): TTuneUp;
begin
  Result := FTuneUps[Index];
end;

// FUNCTION: MENU 0x0046d960
// KEEP: TStatic(nil).WheelPrizes[0];
function TStatic.GetWheelPrize(Index: Integer): TWheelPrize;
begin
  Result := TWheelPrize(FWheelPrizes[Index]);
end;

// FUNCTION: MENU 0x0046d984
function TWheelPrize.DumpToString: string;
begin
end;

// FUNCTION: MENU 0x0046d994
// KEEP: TStatic(nil).Wavs[0];
function TStatic.GetWav(Index: Integer): string;
begin
  Result := FWavs[Index];
end;

end.
