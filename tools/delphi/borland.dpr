{ Uses every Borland unit that Menu.exe lists in its PACKAGEINFO resource, so that its functions can
  be recognised in Menu.exe (inventory.py). Delphi leaves out classes that nothing uses. }
program borland;

uses
  Forms, Dialogs, ExtCtrls, StdCtrls, Contnrs, IniFiles, ComCtrls, MPlayer, Buttons, Registry, Classes,
  SysUtils, TypInfo, ActiveX, Controls, Math, Printers, Graphics, FlatSB, StdActns, Clipbrd, ActnList,
  Menus, ImgList, MultiMon, ShlObj, ComObj, ToolWin, DsgnIntf, RichEdit, UrlMon, WinInet, MMSystem,
  Consts, ComConst, ComStrs;

{ Davilex compiled with these checks on, so its code calls the routines behind them. }
{$R+,Q+,C+,I+}
procedure Checks(I: Integer; const S: string; Item: TObject);
var
  Short: string[32];
  A: array[0..9] of Integer;
  T: string;
  F: TextFile;
begin
  A[I] := I + 1;
  Assert(I in [0..9]);
  Assert(I > 0, 'text');
  T := S + IntToStr(A[I]) + '.';
  SetLength(T, I);
  T[I] := 'x';
  if T = S then
    T := Copy(T, 1, I) + Format('%d', [Pos(S, T)]);
  Delete(T, 1, I);
  Insert(S, T, I);
  (Item as TIniFile).Free;
  AssignFile(F, T);
  if FileExists(T) then
    Append(F);
  Rewrite(F);
  Writeln(F, T);
  CloseFile(F);
  Short := T;
  Short := Copy(Short, 1, 18);
  Randomize;
  if FileGetAttr(T) and FileSetAttr(T, I) <> 0 then
    DeleteFile(ExtractFilePath(Application.ExeName));
  T := 'a' + Short + 'b';
  T := T + DateTimeToStr(Now) + TimeToStr(Time) + DateToStr(Date) + FormatDateTime('hh', Now);
  if TIniFile(Item).SectionExists(T) and TIniFile(Item).ValueExists(T, T) then
    TIniFile(Item).WriteInteger(T, T, TIniFile(Item).ReadInteger(T, T, 0));
  I := Round(Random * Random(I));
  if I > 5 then
    raise Exception.Create(T);
end;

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
  ShowMessage(FloatToStr(Power(2, 3) + Log10(100)));
  MessageDlg('', mtError, [mbOK], 0);
  Clipboard.Clear;
  Printer.BeginDoc;
  Checks(ParamCount, ParamStr(0), Ini);
  Application.Run;
end.
