// What the menu keeps in MENU.INI. The names of the unit, the classes, DoLoadFromFile and DoSaveToFile are in
// Menu.exe; the others are ours, after the names in MENU.INI.
unit DataMenu;

interface

uses
  SysUtils, Classes, Graphics, BaseData, IniStuff;

type
  TMenuBitmap = class
  private
    FFileName: TDataName;
    FBitmap: TBitmap;
    procedure SetFileName(const Value: TDataName);
  public
    constructor Create;
    destructor Destroy; override;
    property FileName: TDataName read FFileName write SetFileName;
    property Bitmap: TBitmap read FBitmap;
  end;

  THighScore = class
  private
    FScore: Integer;
    FName: string;
  public
    property Score: Integer read FScore write FScore;
    property Name: string read FName write FName;
  end;

  TMenuIni = class(TIniObject)
  private
    FFirstTime: Boolean;
    FPrevState: Integer;
    FTimeFormat: string;
    FBitmaps: TList;
    FIntroAvi: string;
    FUnk18: TStringList;
    FLastMusic: Integer;
    FMusicCount: Integer;
    FTitleFontSize: Integer;
    FCurrentPlayer: Integer;
    FHighScores: TList;
    function GetBitmap(Index: Integer): TBitmap;
    function GetHighScore(Index: Integer): THighScore;
  protected
    procedure DoLoadFromFile(Ini: TSafeIniFile); override;
    procedure DoSaveToFile(Ini: TSafeIniFile); override;
  public
    constructor Create; virtual;
    destructor Destroy; override;
    property FirstTime: Boolean read FFirstTime;
    property PrevState: Integer read FPrevState;
    property TimeFormat: string read FTimeFormat;
    property IntroAvi: string read FIntroAvi;
    property TitleFontSize: Integer read FTitleFontSize;
    property CurrentPlayer: Integer read FCurrentPlayer write FCurrentPlayer;
    property Bitmaps[Index: Integer]: TBitmap read GetBitmap;
    property HighScores[Index: Integer]: THighScore read GetHighScore;
  end;

implementation

uses
  Dialogs, CoolBug, MenuStrings, MenuData;

{ TMenuBitmap }

// FUNCTION: MENU 0x0046e2c8
constructor TMenuBitmap.Create;
begin
  inherited Create;
  FBitmap := TBitmap.Create;
end;

// FUNCTION: MENU 0x0046e31c
destructor TMenuBitmap.Destroy;
begin
  FBitmap.Free;
  FBitmap := nil;
  inherited Destroy;
end;

// FUNCTION: MENU 0x0046e360
// KEEP: TMenuBitmap(nil).FileName := '';
procedure TMenuBitmap.SetFileName(const Value: TDataName);
begin
  if FFileName <> Value then
  begin
    FFileName := Value;
    if Value <> '.bmp' then
    begin
      try
        FBitmap.LoadFromFile(Data.Path + FFileName);
      except
        ShowMessage(Format(Strings[25], [FFileName]));
      end;
    end
    else
      FBitmap := nil;
  end;
end;

{ TMenuIni }

// FUNCTION: MENU 0x0046e488
constructor TMenuIni.Create;
begin
  inherited Create;
  FUnk18 := TStringList.Create;
  FHighScores := TList.Create;
  FBitmaps := TList.Create;
end;

// FUNCTION: MENU 0x0046e500
destructor TMenuIni.Destroy;
var
  I: Integer;
begin
  FUnk18.Free;
  FUnk18 := nil;
  for I := 0 to FHighScores.Count - 1 do
    HighScores[I].Free;
  FHighScores.Free;
  FHighScores := nil;
  for I := 0 to FBitmaps.Count - 1 do
    Bitmaps[I].Free;
  FBitmaps.Free;
  FBitmaps := nil;
  inherited Destroy;
end;

// FUNCTION: MENU 0x0046e5e0
// KEEP: TMenuIni.Create.LoadFromFile('');
procedure TMenuIni.DoLoadFromFile(Ini: TSafeIniFile);
const
  GENERAL = 'GENERAL';
var
  I, Count: Integer;
  Score: THighScore;
  Bitmap: TMenuBitmap;
begin
  Debug.InProc(ClassName + '.' + 'DoLoadFromFile', []);
  FCurrentPlayer := Ini.ReadInteger(GENERAL, 'CURRENTPLAYER', 0);
  FPrevState := Ini.ReadInteger(GENERAL, 'PREVSTATE', 0);
  FTimeFormat := Ini.ReadString('FORMAT', 'TIME', '');
  FIntroAvi := Ini.ReadString(GENERAL, 'INTROAVI', '');
  FTitleFontSize := Ini.ReadInteger('LAYOUT', 'TITLEFONTSIZE', 24);
  FFirstTime := False;
  for I := 1 to ParamCount do
    if UpperCase(ParamStr(I)) = '/FIRSTTIME' then
    begin
      FFirstTime := True;
      FPrevState := 0;
    end;
  Count := Ini.ReadInteger('BITMAPS', 'COUNT', 0);
  for I := 0 to Count - 1 do
  begin
    Bitmap := TMenuBitmap.Create;
    Bitmap.FileName := Ini.ReadString('BITMAPS', IntToStr(I), '') + '.bmp';
    FBitmaps.Add(Bitmap);
  end;
  for I := 0 to Data.Static.TrackCount - 1 do
  begin
    Score := THighScore.Create;
    Score.Score := Ini.ReadInteger('HIGHSCORES', IntToStr(I), 0);
    Score.Name := Ini.ReadString('HIGHSCORES', 'name' + IntToStr(I), '<no name>');
    FHighScores.Add(Score);
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046ea68
// KEEP: TMenuIni.Create.SaveToFile('');
procedure TMenuIni.DoSaveToFile(Ini: TSafeIniFile);
const
  GENERAL = 'GENERAL';
var
  I: Integer;
begin
  Debug.InProc(ClassName + '.' + 'DoSaveToFile', []);
  Ini.WriteInteger(GENERAL, 'CURRENTPLAYER', FCurrentPlayer);
  case Data.State of
    psNone: FPrevState := 0;
    psQuickRace: FPrevState := 1;
    psVakantieRace: FPrevState := 2;
  end;
  Ini.WriteInteger(GENERAL, 'PREVSTATE', FPrevState);
  if FPrevState <> 0 then
    Ini.WriteInteger(GENERAL, 'EXITCODE', 40)
  else
    Ini.WriteInteger(GENERAL, 'EXITCODE', 255);
  for I := 0 to Data.Static.TrackCount - 1 do
  begin
    Ini.WriteInteger('HIGHSCORES', IntToStr(I), HighScores[I].Score);
    Ini.WriteString('HIGHSCORES', 'name' + IntToStr(I), HighScores[I].Name);
  end;
  Inc(FLastMusic);
  if FLastMusic = FMusicCount then
    FLastMusic := 0;
  Ini.WriteInteger('MUSIC', 'LAST', FLastMusic);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0046ed78
// KEEP: TMenuIni(nil).Bitmaps[0];
function TMenuIni.GetBitmap(Index: Integer): TBitmap;
begin
  try
    Result := TMenuBitmap(FBitmaps[Index]).Bitmap;
  except
    raise Exception.Create(Format('StaticData: Unsuccessfully tried to access MenuBitmap [%d]', [Index]));
  end;
end;

// FUNCTION: MENU 0x0046ee6c
// KEEP: TMenuIni(nil).HighScores[0];
function TMenuIni.GetHighScore(Index: Integer): THighScore;
begin
  Result := THighScore(FHighScores[Index]);
end;

end.
