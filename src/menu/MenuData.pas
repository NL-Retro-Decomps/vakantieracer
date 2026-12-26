// DECLARATIONS ONLY: this unit is not written yet. It has what the finished units need from it.
// The published fields are in Menu.exe, with their offsets. MenuFont1 and MenuFont2 are a
// TDaviEmbeddedFont, the def... fields a TDaviGraphicDef and the wav... fields a TDaviWave.
unit MenuData;

interface

uses
  Classes, Forms, DataPlayer, DataMenu, DataStatic;

type
  TPreviousState = (psNone, psQuickRace, psVakantieRace);

  TData = class(TDataModule)
    MenuFont1: TComponent;
    MenuFont2: TComponent;
    defSmallBtn: TComponent;
    wavMusic: TComponent;
    defRadio: TComponent;
    defCheckBox: TComponent;
    defSlider: TComponent;
    defMainMenuBtn: TComponent;
    defOkBtn: TComponent;
    defBtn: TComponent;
    defHelpBtn: TComponent;
    defSmallYellowBtn: TComponent;
    wavBtnDown: TComponent;
    wavReqClose: TComponent;
    wavRequest: TComponent;
    defNextOraBtn: TComponent;
    defPrevOraBtn: TComponent;
    defPrevYelBtn: TComponent;
    defNextYelBtn: TComponent;
    defBackBtn: TComponent;
  private
    FPlayerPos: Integer;
    FState: TPreviousState;
    FCurrentWav: string;
    FMusic: IUnknown;
    FSoundBuffers: TList;
    FUnkB4: Integer;
    FPath: string;
    FHelpFile: string;
    FPlayer: TSaveGame;
    FMenuIni: TMenuIni;
    FGameIni: TObject;
    FComputerIni: TObject;
    FStatic: TStatic;
    FUnkD4: Byte;
    FRankResults: TList;
    FExiting: Boolean;
  public
    property State: TPreviousState read FState write FState;
    property Path: string read FPath;
    property Player: TSaveGame read FPlayer;
    property MenuIni: TMenuIni read FMenuIni;
    property Static: TStatic read FStatic;
  end;

var
  Data: TData;

implementation

end.
