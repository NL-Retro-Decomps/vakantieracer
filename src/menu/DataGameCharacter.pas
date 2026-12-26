// A character to play with, and its car. The names of the unit, the class, Create, Destroy and
// DumpToString are in Menu.exe; the others are ours, after the names in STATIC.INI.
unit DataGameCharacter;

interface

uses
  SysUtils, BaseData, IniStuff;

type
  TCharacterIndex = 0..4;

  TGameCharacter = class(TDataObject)
  private
    FName: string;
    FIndex: TCharacterIndex;
    FIndexInGame: Integer;
    FStory: string;
    FWinText: string;
    FWinRaceText: string;
    FBitmap: TDataName;
    FResultsBmp: string;
    FHostWinBmp: string;
    FHostQualBmp: string;
    FHostLoseBmp: string;
    FCarBitmap: string;
    FQRBmp: string;
    FWOFBmp: string;
    FVideo: string;
    FSpeed: Integer;
    FAccell: Integer;
    FBrakes: Integer;
    FHandling: Integer;
    FIntroWav: string;
    FOutroWav: string;
    FChosenWav: string;
    FRndWinPrizeWav: string;
    FRndWinNothingWav: string;
  public
    constructor Create; override;
    destructor Destroy; override;
    function DumpToString: string; override;
    procedure LoadFromIniFile(Ini: TSafeIniFile; AIndex: TCharacterIndex);
    property Name: string read FName;
    property Index: TCharacterIndex read FIndex write FIndex;
    property IndexInGame: Integer read FIndexInGame;
    property Story: string read FStory;
    property WinText: string read FWinText;
    property WinRaceText: string read FWinRaceText;
    property Bitmap: TDataName read FBitmap;
    property ResultsBmp: string read FResultsBmp;
    property HostWinBmp: string read FHostWinBmp;
    property HostQualBmp: string read FHostQualBmp;
    property HostLoseBmp: string read FHostLoseBmp;
    property CarBitmap: string read FCarBitmap;
    property QRBmp: string read FQRBmp;
    property WOFBmp: string read FWOFBmp;
    property Video: string read FVideo;
    property Speed: Integer read FSpeed;
    property Accell: Integer read FAccell;
    property Brakes: Integer read FBrakes;
    property Handling: Integer read FHandling;
    property IntroWav: string read FIntroWav;
    property OutroWav: string read FOutroWav;
    property ChosenWav: string read FChosenWav;
    property RndWinPrizeWav: string read FRndWinPrizeWav;
    property RndWinNothingWav: string read FRndWinNothingWav;
  end;

implementation

uses
  CoolBug;

// FUNCTION: MENU 0x0048ef40
constructor TGameCharacter.Create;
begin
  Debug.InProc('TGameCharacter.Create', [dfNoIndent]);
  inherited Create;
end;

// FUNCTION: MENU 0x0048efbc
destructor TGameCharacter.Destroy;
begin
  Debug.InProc('TGameCharacter.Destroy', [dfNoIndent]);
  inherited Destroy;
end;




















// FUNCTION: MENU 0x0048f028
function TGameCharacter.DumpToString: string;
var
  S: string;
begin
  Assert(Self <> nil, ' Self = nil: TGameCharacter.DumpToString');
  S := FName;
  Result := S;
end;

// FUNCTION: MENU 0x0048f100
procedure TGameCharacter.LoadFromIniFile(Ini: TSafeIniFile; AIndex: TCharacterIndex);
var
  Section: string;
begin
  Section := 'char' + IntToStr(AIndex);
  FName := Ini.ReadString(Section, 'Name', '');
  FIndexInGame := Ini.ReadInteger(Section, 'IndexInGame', 0);
  FBitmap := Ini.ReadString(Section, 'bitmap', '');
  FCarBitmap := Ini.ReadString(Section, 'carbitmap', '');
  FResultsBmp := Ini.ReadString(Section, 'ResultsBmp', '');
  FHostWinBmp := Ini.ReadString(Section, 'HostWinBmp', '...');
  FHostQualBmp := Ini.ReadString(Section, 'HostQualBmp', '...');
  FHostLoseBmp := Ini.ReadString(Section, 'HostLoseBmp', '...');
  FQRBmp := Ini.ReadString(Section, 'QRBmp', '...');
  FWOFBmp := Ini.ReadString(Section, 'WOFBmp', '...');
  FVideo := Ini.ReadString(Section, 'Video', '...');
  FWinText := Ini.ReadString(Section, 'wintext', '...');
  FWinRaceText := Ini.ReadString(Section, 'winracetext', '...');
  FStory := Ini.ReadString(Section, 'Story', '...');
  FIntroWav := Ini.ReadString(Section, 'IntroWav', '');
  FOutroWav := Ini.ReadString(Section, 'OutroWav', '');
  FChosenWav := Ini.ReadString(Section, 'ChosenWav', '');
  FRndWinPrizeWav := Ini.ReadString(Section, 'RndWinPrizeWav', '');
  FRndWinNothingWav := Ini.ReadString(Section, 'RndWinNothingWav', '');
  FSpeed := Ini.ReadInteger(Section, 'Speed', 0);
  FBrakes := Ini.ReadInteger(Section, 'Brakes', 0);
  FAccell := Ini.ReadInteger(Section, 'Accell', 0);
  FHandling := Ini.ReadInteger(Section, 'Handling', 0);
end;

end.
