{ Uses every Borland unit that Menu.exe lists in its PACKAGEINFO resource, so that its functions can
  be recognised in Menu.exe (inventory.py). Delphi leaves out classes that nothing uses. }
program borland;

uses
  Forms, Dialogs, ExtCtrls, StdCtrls, Contnrs, IniFiles, ComCtrls, MPlayer, Buttons, Registry, Classes,
  SysUtils, TypInfo, ActiveX, Controls, Math, Printers, Graphics, FlatSB, StdActns, Clipbrd, ActnList,
  Menus, ImgList, MultiMon, ShlObj, ComObj, ToolWin, DsgnIntf, RichEdit, UrlMon, WinInet, MMSystem,
  Consts, ComConst, ComStrs;

var
  Ini: TIniFile;
  Reg: TRegistry;
  List: TObjectList;
begin
  Application.Initialize;
  RegisterClasses([TButton, TEdit, TMemo, TLabel, TListBox, TComboBox, TCheckBox, TRadioButton, TGroupBox,
    TScrollBar, TStaticText, TImage, TTimer, TPanel, TShape, TBevel, TPaintBox, TRadioGroup, TSplitter,
    TSpeedButton, TBitBtn, TMediaPlayer, TPageControl, TTabSheet, TTabControl, TTrackBar, TProgressBar,
    TRichEdit, TUpDown, TListView, TTreeView, TStatusBar, TToolBar, TToolButton, TImageList, THeaderControl,
    TAnimate, TMainMenu, TPopupMenu, TActionList, TOpenDialog, TSaveDialog, TColorDialog, TFontDialog]);
  Ini := TIniFile.Create('');
  Ini.WriteString('', '', Ini.ReadString('', '', ''));
  Ini.UpdateFile;
  Reg := TRegistry.Create;
  Reg.OpenKey('', True);
  Reg.WriteString('', Reg.ReadString(''));
  List := TObjectList.Create;
  List.Add(Ini);
  ShowMessage(FloatToStr(Power(2, 3)));
  MessageDlg('', mtError, [mbOK], 0);
  Clipboard.Clear;
  Printer.BeginDoc;
  Application.Run;
end.
