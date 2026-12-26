// The display modes behind the display settings screen (FormDisplaySettings).
//
// The unit's name is in Menu.exe. The names of the routines, the record and the constant are ours.
// An assertion stores its line number, so the Assert below has to stay on line 70. The blank lines
// above it stand for lines of the original that we do not know.
unit DisplayModeUtils;

interface

type
  TDisplayModeInfo = record
    Width: Word;
    Height: Word;
    BitsPerPixel: Byte;
  end;

// The number of a mode, or -1 when it is not in the table
function FindDisplayMode(Width, Height: Word; BitsPerPixel: Byte): Integer;

// The mode with this number, 0 to 9
function GetDisplayMode(Index: Integer): TDisplayModeInfo;

// Does the mode have more than 256 colours?
function IsHighColor(Index: Integer): Boolean;

implementation

// Ten modes. Only the ones with a size are in use: that the others are unused is our guess. The names
// of the fields are ours too.
const
  DisplayModes: array[0..9] of TDisplayModeInfo = (
    (Width: 0; Height: 0; BitsPerPixel: 0),
    (Width: 0; Height: 0; BitsPerPixel: 0),
    (Width: 0; Height: 0; BitsPerPixel: 0),
    (Width: 640; Height: 480; BitsPerPixel: 16),
    (Width: 800; Height: 600; BitsPerPixel: 16),
    (Width: 0; Height: 0; BitsPerPixel: 0),
    (Width: 320; Height: 200; BitsPerPixel: 16),
    (Width: 1024; Height: 768; BitsPerPixel: 16),
    (Width: 1280; Height: 1024; BitsPerPixel: 16),
    (Width: 1600; Height: 1200; BitsPerPixel: 16));

// FUNCTION: MENU 0x0047ad6c
function FindDisplayMode(Width, Height: Word; BitsPerPixel: Byte): Integer;
var
  I: Integer;
begin
  Result := -1;
  for I := 0 to 9 do
    if (DisplayModes[I].Width = Width) and (DisplayModes[I].Height = Height) and
      (DisplayModes[I].BitsPerPixel = BitsPerPixel) then
    begin
      Result := I;
      Break;
    end;
end;






















// FUNCTION: MENU 0x0047ae10
function GetDisplayMode(Index: Integer): TDisplayModeInfo;
begin
  Assert(Index in [0..9]);
  Result := DisplayModes[Index];
end;

// FUNCTION: MENU 0x0047aeb4
function IsHighColor(Index: Integer): Boolean;
begin
  Result := GetDisplayMode(Index).BitsPerPixel > 8;
end;

end.
