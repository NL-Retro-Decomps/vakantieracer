// DECLARATIONS ONLY: this unit is DelphiX's and is not written here. It has what the finished units need from it.
// The names are DelphiX's, except the two of the transparent color: the releases that we compared do not have those
// fields. They work as in TBitmap, so they have the names of TBitmap.
unit DIB;

interface

uses
  Windows, Graphics;

type
  TDIBPixelFormat = record
    RBitMask, GBitMask, BBitMask: DWORD;
    RBitCount, GBitCount, BBitCount: DWORD;
    RShift, GShift, BShift: DWORD;
    RBitCount2, GBitCount2, BBitCount2: DWORD;
  end;

  TDIB = class(TGraphic)
  private
    FCanvas: TCanvas;
    FImage: TSharedImage; // in DelphiX its own TDIBSharedImage
    FProgressName: string;
    FProgressOldY: DWORD;
    FProgressOldTime: DWORD;
    FProgressOld: DWORD;
    FProgressY: DWORD;
    FBitCount: Integer;
    FHeight: Integer;
    FNextLine: Integer;
    FNowPixelFormat: TDIBPixelFormat;
    FPBits: Pointer;
    FSize: Integer;
    FTopPBits: Pointer;
    FTransparentColor: TColor;
    FTransparentMode: TTransparentMode;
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
