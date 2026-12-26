// File names of pictures that can start with (IMAGEBASE), which stands for an environment variable.
// All names except the unit's and the variable's are ours.
unit DIBUtils;

interface

uses
  Windows, SysUtils, Classes;

type
  TConvertPath = function(const Path: string): string;

var
  // Functions that change a path before it is used
  PathConverters: TList = nil;

function GetEnvironment(const Name: string): string;
function ReplaceText(const S: string; OldText, NewText: string): string;
function ExpandImagePath(const Path: string): string;
function CollapseImagePath(const Path: string): string;

implementation

// FUNCTION: MENU 0x0045f238
function GetEnvironment(const Name: string): string;
var
  Buffer: array[0..4095] of Char;
begin
  SetString(Result, Buffer, GetEnvironmentVariable(PChar(Name), Buffer, SizeOf(Buffer)));
end;

// FUNCTION: MENU 0x0045f27c
function ReplaceText(const S: string; OldText, NewText: string): string;
var
  P: Integer;
begin
  Result := S;
  P := Pos(UpperCase(OldText), UpperCase(Result));
  while P <> 0 do
  begin
    Result := Copy(Result, 1, P - 1) + NewText + Copy(Result, P + Length(OldText), Length(Result));
    P := Pos(UpperCase(OldText), UpperCase(Result));
  end;
end;

// FUNCTION: MENU 0x0045f3c4
function ExpandImagePath(const Path: string): string;
var
  I: Integer;
begin
  Result := Path;
  if PathConverters <> nil then
    for I := 0 to PathConverters.Count - 1 do
      Result := TConvertPath(PathConverters[I])(Result);
  if GetEnvironment('IMAGEBASE') <> '' then
    Result := ReplaceText(Result, '(IMAGEBASE)', GetEnvironment('IMAGEBASE'));
end;

// FUNCTION: MENU 0x0045f4e0
function CollapseImagePath(const Path: string): string;
begin
  Result := Path;
  if GetEnvironment('IMAGEBASE') <> '' then
    Result := ReplaceText(Result, GetEnvironment('IMAGEBASE'), '(IMAGEBASE)');
end;

initialization

// FUNCTION: MENU 0x0045f598
finalization
  FreeAndNil(PathConverters);
end.
