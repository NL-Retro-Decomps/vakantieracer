// A track, with its texts and sounds. The names of the unit, the class and LoadFromIniFile are in
// Menu.exe; the others are ours, after the names in STATIC.INI.
unit DataTrack;

interface

uses
  SysUtils, Classes, BaseData, IniStuff;

type
  TQualifyIndex = 0..2;

  TTrack = class(TDataObject)
  private
    FName: TDataName;
    FTrackType: string;
    FStory: string;
    FWinText: string;
    FLoseText: string;
    FQualifyText: string;
    FIntroWav: string;
    FWinWavName: string;
    FLoseWavName: string;
    FQualifyWavName: string;
    FTrackLength: string;
    FIndexInGame: Integer;
    FBitmap: TDataName;
    FNrLaps: Integer;
    FQualifyPositions: array[TQualifyIndex] of Integer;
  public
    function DumpToString: string; override;
    procedure LoadFromIniFile(Index: Integer; Ini: TSafeIniFile);
    property IndexInGame: Integer read FIndexInGame;
    property NrLaps: Integer read FNrLaps;
  end;

implementation

uses
  CoolBug;

// FUNCTION: MENU 0x0046dab8
function TTrack.DumpToString: string;
var
  S: string;
begin
  S := 'Name : ' + FName + #10;
  S := S + 'zero-b. index : ' + IntToStr(FIndexInGame) + #10;
  S := S + 'zero-based qual.pos for easy setting : ' + IntToStr(FQualifyPositions[0]) + #10;
  Result := S;
end;

// FUNCTION: MENU 0x0046dc14
procedure TTrack.LoadFromIniFile(Index: Integer; Ini: TSafeIniFile);
var
  Section, Line: string;
  List: TStringList;
  I: TQualifyIndex;
begin
  Debug.InProc(ClassName + '.' + 'LoadFromIniFile', []);
  Section := 'track' + IntToStr(Index);
  FName := Ini.ReadString(Section, 'name', '...');
  FBitmap := Ini.ReadString(Section, 'bitmap', '...');
  FStory := Ini.ReadString(Section, 'story', '...');
  FTrackType := Ini.ReadString(Section, 'type', '...');
  FTrackLength := Ini.ReadString(Section, 'length', '...');
  FNrLaps := Ini.ReadInteger(Section, 'nrlaps', 2);
  FWinText := Ini.ReadString(Section, 'wintext', '...');
  FQualifyText := Ini.ReadString(Section, 'QualifyText', '...');
  FLoseText := Ini.ReadString(Section, 'losetext', '...');
  FIntroWav := Ini.ReadString(Section, 'IntroWav', '');
  FWinWavName := Ini.ReadString(Section, 'winWavName', '...');
  FQualifyWavName := Ini.ReadString(Section, 'QualifyWavName', '...');
  FLoseWavName := Ini.ReadString(Section, 'loseWavName', '...');
  FIndexInGame := Ini.ReadInteger(Section, 'indexingame', 0);
  List := TStringList.Create;
  Line := Ini.ReadList(Section, 'qualifyposition', List);
  for I := 0 to 2 do
    FQualifyPositions[I] := StrToInt(List[I]);
  List.Free;
  Debug.ExitProc;
end;

end.
