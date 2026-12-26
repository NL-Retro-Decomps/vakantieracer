// How far a player is with one of the characters. The names of the unit, the class and FPoints are in
// Menu.exe; the others are ours.
unit DataCharResult;

interface

uses
  SysUtils, BaseData, DataTuneUp;

type
  TCharResult = class(TDataObject)
  private
    FPoints: Integer;
    FNextUndrivenTrack: Integer;
    FHasWon: Boolean;
    FDamage: Integer;
    FTurbo: Integer;
    FTuneUps: array[TTuneUpIndex] of Boolean;
    // The class is four bytes larger than the fields above; no use of these was found.
    FUnk1C: Integer;
  public
    constructor Create; override;
    destructor Destroy; override;
    function DumpToString: string; override;
    function HasTuneUp(Index: TTuneUpIndex): Boolean;
    procedure AddTuneUp(Index: TTuneUpIndex);
    procedure LoadFromStream(Stream: TDataStream); override;
    procedure SaveToStream(Stream: TDataStream); override;
    procedure ClearTuneUps;
    property Points: Integer read FPoints write FPoints;
    property HasWon: Boolean read FHasWon write FHasWon;
    property Damage: Integer read FDamage write FDamage;
    property Turbo: Integer read FTurbo write FTurbo;
  end;

implementation

// FUNCTION: MENU 0x0046c8e4
constructor TCharResult.Create;
begin
  inherited Create;
end;

// FUNCTION: MENU 0x0046c928
destructor TCharResult.Destroy;
begin
  inherited Destroy;
end;

// FUNCTION: MENU 0x0046c95c
function TCharResult.DumpToString: string;
var
  S: string;
begin
  S := 'NextUndrivenTrack : ' + IntToStr(FNextUndrivenTrack) + #13;
  S := S + 'FPoints : ' + IntToStr(FPoints) + #13;
  S := S + 'damage : ' + IntToStr(FDamage) + #13;
  S := S + 'turbo : ' + IntToStr(FTurbo) + #13;
  Result := S;
end;

// FUNCTION: MENU 0x0046cac0
function TCharResult.HasTuneUp(Index: TTuneUpIndex): Boolean;
begin
  Result := FTuneUps[Index];
end;

// FUNCTION: MENU 0x0046cae4
procedure TCharResult.AddTuneUp(Index: TTuneUpIndex);
begin
  FTuneUps[Index] := True;
end;

// FUNCTION: MENU 0x0046cb04
procedure TCharResult.LoadFromStream(Stream: TDataStream);
var
  I: TTuneUpIndex;
  Value: Boolean;
begin
  inherited LoadFromStream(Stream);
  Stream.ReadInteger(FNextUndrivenTrack);
  Stream.ReadInteger(FPoints);
  Stream.ReadBoolean(FHasWon);
  Stream.ReadInteger(FDamage);
  Stream.ReadInteger(FTurbo);
  for I := 0 to 3 do
  begin
    Stream.ReadBoolean(Value);
    if Value then
      AddTuneUp(I);
  end;
end;

// FUNCTION: MENU 0x0046cb90
procedure TCharResult.SaveToStream(Stream: TDataStream);
var
  I: TTuneUpIndex;
begin
  inherited SaveToStream(Stream);
  Stream.WriteInteger(FNextUndrivenTrack);
  Stream.WriteInteger(FPoints);
  Stream.WriteBoolean(FHasWon);
  Stream.WriteInteger(FDamage);
  Stream.WriteInteger(FTurbo);
  for I := 0 to 3 do
    Stream.WriteBoolean(HasTuneUp(I));
end;

// FUNCTION: MENU 0x0046cc14
procedure TCharResult.ClearTuneUps;
var
  I: TTuneUpIndex;
begin
  for I := 0 to 3 do
    FTuneUps[I] := False;
end;

end.
