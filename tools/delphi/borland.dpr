// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
{ Uses every Borland unit that Menu.exe lists in its PACKAGEINFO resource, so that its functions can
  be recognised in Menu.exe (inventory.py). Delphi leaves out classes that nothing uses. }
program borland;

uses
  Windows, Forms, Dialogs, ExtCtrls, StdCtrls, Contnrs, IniFiles, ComCtrls, MPlayer, Buttons, Registry, Classes,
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
  T := S + IntToStr(A[I]) + IntToHex(I, 8) + '.';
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

{ What Davilex's code calls and what nothing above uses.
  SetBitmap, SetIcon and SetMetafile of TPicture have the same code, and Menu.exe has it once. It is SetBitmap:
  its only caller, ShowMenuDialog, gives it a TBitmap. So do not use Picture.Icon or Picture.Metafile here. }
procedure MoreCalls(const S: string; Control: TWinControl; Image: TImage; Player: TMediaPlayer);
var
  Search: TSearchRec;
  List: TObjectList;
  Form: TForm;
begin
  if (FindFirst(S, faAnyFile, Search) = 0) and (FindNext(Search) = 0) then
    FindClose(Search);
  RenameFile(S, ExtractFileDir(S));
  Beep;
  List := TObjectList.Create(True);
  List.Add(List[0]);
  Control.Hide;
  Control.Show;
  (Control as TComboBox).ItemIndex := (Control as TPageControl).ActivePageIndex;
  Image.Canvas.Brush.Color := RGB(0, 0, 0);
  Image.Canvas.DrawFocusRect(Image.ClientRect);
  Image.Picture.Bitmap := Image.Picture.Bitmap;
  Player.Notify := True;
  Player.DisplayRect := Image.ClientRect;
  Application.Title := S;
  Application.CreateForm(TForm, Form);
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
  List.Sort(nil);
  TPicture.Create.LoadFromFile('');
  TDataModule.Create(nil).Free;
  Clipboard.Clear;
  Printer.BeginDoc;
  Checks(ParamCount, ParamStr(0), Ini);
  MoreCalls('', nil, nil, nil);
  Application.Run;
end.
