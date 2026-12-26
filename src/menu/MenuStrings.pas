// The texts in MENU.INI. The names of the unit and of the sections are in Menu.exe; the arrays are named
// after the sections, and the other names are ours.
unit MenuStrings;

interface

var
  Strings: array[1..40] of string;
  OrdinalWords: array[1..7] of string;
  OrdinalNumbers: array[1..7] of string;

implementation

uses
  SysUtils, Forms, IniFiles;

var
  Ini: TIniFile;
  I: Integer;

// FUNCTION: MENU 0x00469e48
initialization
  Ini := TIniFile.Create(ExtractFilePath(Application.ExeName) + 'menu.ini');
  try
    for I := 1 to 40 do
      Strings[I] := Ini.ReadString('MenuStrings', IntToStr(I), '');
    for I := 1 to 7 do
      OrdinalWords[I] := Ini.ReadString('OrdinalWords', IntToStr(I), '');
    for I := 1 to 7 do
      OrdinalNumbers[I] := Ini.ReadString('OrdinalNumbers', IntToStr(I), '');
  finally
    Ini.Free;
  end;
// Delphi writes this one: it frees the strings.
// FUNCTION: MENU 0x00469dd8
finalization
end.
