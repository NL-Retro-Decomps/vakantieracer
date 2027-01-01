// DECLARATIONS ONLY: this unit is DelphiX's and is not written here. It has what the finished units need from it.
// The names are DelphiX's, except those of the unknown fields.
unit DIB;

interface

uses
  Windows, Graphics;

type
  TDIB = class(TGraphic)
  private
    FUnk20: array[0..6] of Integer;
    FBitCount: Integer;
    FHeight: Integer;
    FUnk44: Integer;
    FUnk48: array[0..16] of Integer;
    FWidth: Integer;
    function GetCanvas: TCanvas;
    function GetPixel(X, Y: Integer): DWORD;
    procedure SetBitCount(Value: Integer);
  public
    constructor Create; override;
    procedure Clear;
    property BitCount: Integer read FBitCount write SetBitCount;
    property Canvas: TCanvas read GetCanvas;
    property Height: Integer read FHeight write SetHeight;
    property Pixels[X, Y: Integer]: DWORD read GetPixel;
    property Width: Integer read FWidth write SetWidth;
  end;

implementation

// STUB: MENU 0x0045d3c0
constructor TDIB.Create;
begin
end;

// STUB: MENU 0x0045da3c
procedure TDIB.Clear;
begin
end;

// STUB: MENU 0x0045dc58
// KEEP: TDIB(nil).Canvas;
function TDIB.GetCanvas: TCanvas;
begin
end;

// STUB: MENU 0x0045de8c
// KEEP: TDIB(nil).Pixels[0, 0];
function TDIB.GetPixel(X, Y: Integer): DWORD;
begin
end;

// STUB: MENU 0x0045e4ec
// KEEP: TDIB(nil).BitCount := 0;
procedure TDIB.SetBitCount(Value: Integer);
begin
end;

end.
