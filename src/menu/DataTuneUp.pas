// A part for the car that the garage sells. The names of the unit, the class, FPrice, FDeltaSpeed and
// FDeltaAcceleration are in Menu.exe. The other fields are named after the comment in STATIC.INI:
// specs = name, price, dspeed, dacc, dbrakes, dhandl
unit DataTuneUp;

interface

uses
  SysUtils, Classes, BaseData, IniStuff;

type
  TTuneUpIndex = 0..3;

  TTuneUp = class(TDataObject)
  private
    FName: TDataName;
    FText: string;
    FPrice: Integer;
    FDeltaSpeed: Integer;
    FDeltaAcceleration: Integer;
    FDeltaBrakes: Integer;
    FDeltaHandling: Integer;
  public
    function DumpToString: string; override;
    procedure LoadFromIniFile(Ini: TSafeIniFile; Index: TTuneUpIndex);
  end;

implementation

// FUNCTION: MENU 0x00466078
function TTuneUp.DumpToString: string;
var
  S: string;
begin
  S := #13'Name : ' + FName + #13;
  S := S + 'FPrice : ' + IntToStr(FPrice) + #13;
  S := S + 'FDeltaSpeed : ' + IntToStr(FDeltaSpeed) + #13;
  S := S + 'FDeltaAcceleration : ' + IntToStr(FDeltaAcceleration) + #13;
  Result := S;
end;

// FUNCTION: MENU 0x00466204
procedure TTuneUp.LoadFromIniFile(Ini: TSafeIniFile; Index: TTuneUpIndex);
var
  List: TStringList;
  Line, Ident, Section: string;
begin
  List := TStringList.Create;
  Section := 'TUNEUPS';
  Ident := 'specs' + IntToStr(Index);
  Line := Ini.ReadList(Section, Ident, List);
  FName := List[0];
  FPrice := StrToInt(List[1]);
  FDeltaSpeed := StrToInt(List[2]);
  FDeltaAcceleration := StrToInt(List[3]);
  FDeltaBrakes := StrToInt(List[4]);
  FDeltaHandling := StrToInt(List[5]);
  Ident := 'text' + IntToStr(Index);
  FText := Ini.ReadString(Section, Ident, '...');
  List.Free;
end;

end.
