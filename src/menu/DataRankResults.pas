// One line of a result list. The names of the class and the unit are in Menu.exe; the others are ours.
unit DataRankResults;

interface

type
  TRankResults = class
  private
    FUnk4: Integer;
    FUnk8: Byte;
  public
    constructor Create(AUnk8: Byte; AUnk4: Integer);
  end;

implementation

// FUNCTION: MENU 0x004664c8
constructor TRankResults.Create(AUnk8: Byte; AUnk4: Integer);
begin
  FUnk8 := AUnk8;
  FUnk4 := AUnk4;
end;

end.
