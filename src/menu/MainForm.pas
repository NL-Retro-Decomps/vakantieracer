// The window behind all screens. It decides which screen comes first: the intro, or after a race the results
// (or the choice of a track, when the player did not finish). The names of the unit, the class and the event
// handlers are in Menu.exe, and so are ShowIntro, BackFromIntro, LoadCurrentPlayer, AskForNewPlayer,
// InitDSoundAndStartMusic, FillRaceResultsQR, FillRaceResultsVR, FlowQR and FlowVR. The others are ours.
unit MainForm;

interface

uses
  Windows, Forms;

type
  TfrmMain = class(TForm)
    procedure FormCreate(Sender: TObject);
    procedure FormActivate(Sender: TObject);
    procedure FormDestroy(Sender: TObject);
    procedure FormShow(Sender: TObject);
  private
    FProgman: HWND;
    FTaskBar: HWND;
    procedure ShowIntro;
    procedure LoadCurrentPlayer;
    procedure InitDSoundAndStartMusic;
    procedure FillRaceResultsQR;
    procedure FillRaceResultsVR;
    procedure FlowQR;
    procedure FlowVR;
    function IntroFound: Boolean;
    function FindIntro: string;
    procedure AskForCd;
  public
    procedure BackFromIntro;
    procedure AskForNewPlayer;
  end;

var
  frmMain: TfrmMain;

implementation

uses
  SysUtils, Controls, Dialogs, CoolBug, MenuData, MenuStrings, MenuSoundUtils, DirectSound, DataGameCharacter,
  SingletonForm, FormIntro, FormMainScreen, FormPlayerName, FormResults, FormQuickRace, FormTrack, FormNoCd;

const
  ProgmanClass: PChar = 'Progman';
  TaskBarClass: PChar = 'Shell_TrayWnd';

// Covers the whole screen and hides the desktop and the task bar.
// FUNCTION: MENU 0x0048d89c
procedure TfrmMain.FormCreate(Sender: TObject);
begin
  Debug.InProc('TfrmMain.FormCreate', []);
  SetBounds(0, 0, Screen.Width, Screen.Height);
  Caption := Application.Title;
  FProgman := FindWindow(ProgmanClass, nil);
  FTaskBar := FindWindow(TaskBarClass, nil);
  ShowWindow(FProgman, SW_HIDE);
  ShowWindow(FTaskBar, SW_HIDE);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048d9ac
procedure TfrmMain.FormDestroy(Sender: TObject);
begin
  Debug.InProc('TfrmMain.FormDestroy', []);
  ShowWindow(FProgman, SW_RESTORE);
  ShowWindow(FTaskBar, SW_RESTORE);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048da24
procedure TfrmMain.FormShow(Sender: TObject);
begin
  Debug.InProc('TfrmMain.FormShow', []);
  Height := GetSystemMetrics(SM_CYSCREEN);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048da84
procedure TfrmMain.FormActivate(Sender: TObject);
begin
  Debug.InProc('TfrmMain.FormActivate', []);
  Update;
  AskForCd;
  case Data.MenuIni.PrevState of
    0:
      begin
        Data.State := psNone;
        ShowIntro;
      end;
    2:
      begin
        Data.State := psVakantieRace;
        InitDSoundAndStartMusic;
        LoadCurrentPlayer;
        FillRaceResultsVR;
        FlowVR;
      end;
    1:
      begin
        Data.State := psQuickRace;
        InitDSoundAndStartMusic;
        LoadCurrentPlayer;
        FillRaceResultsQR;
        FlowQR;
      end;
  else
    Debug.WriteString('illegal value of Previous : ' + IntToStr(Data.MenuIni.PrevState));
  end;
  Debug.ExitProc;
end;

// Bug of the original: FileName never gets a value, so the message does not say which file is missing.
// FUNCTION: MENU 0x0048dc18
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.ShowIntro;
var
  FileName: string;
begin
  Debug.InProc('TfrmMain.ShowIntro', []);
  if IntroFound then
  begin
    (GetSingletonForm(TfrmIntro) as TfrmIntro).FileName := FindIntro;
    (GetSingletonForm(TfrmIntro) as TfrmIntro).Enter;
  end
  else
  begin
    Debug.WriteString('final search: intro not found : ' + FileName);
    BackFromIntro;
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048dd44
procedure TfrmMain.BackFromIntro;
begin
  Debug.InProc('TfrmMain.BackFromIntro', []);
  InitDSoundAndStartMusic;
  if Data.MenuIni.CurrentPlayer >= 0 then
    try
      Data.LoadPlayer(Data.MenuIni.CurrentPlayer);
    except
      AskForNewPlayer;
    end
  else
    AskForNewPlayer;
  (GetSingletonForm(TfrmMainScreen) as TfrmMainScreen).Enter;
  Debug.ExitProc;
end;

// Bug of the original: after an error there is no player, but FormActivate goes on with the routines that
// use it.
// FUNCTION: MENU 0x0048de20
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.LoadCurrentPlayer;
begin
  Debug.InProc('TfrmMain.LoadCurrentPlayer', []);
  try
    Data.LoadPlayer(Data.MenuIni.CurrentPlayer);
  except
    ShowMessage(Strings[24]);
    Data.Player := nil;
    Exit;
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048ded8
procedure TfrmMain.AskForNewPlayer;
begin
  Debug.InProc('TfrmMain.AskForNewPlayer', []);
  frmPlayerName.Picture := 'POP_SPLR';
  frmPlayerName.lblEnterName.Caption := Strings[7];
  frmPlayerName.btnCancel.Visible := False;
  frmPlayerName.btnOk.Left := (frmPlayerName.Width - frmPlayerName.btnOk.Width) div 2;
  frmPlayerName.txtPlayerName.Text := Strings[8];
  frmPlayerName.txtPlayerName.SelectAll;
  repeat
    frmPlayerName.ShowModal;
  until frmPlayerName.txtPlayerName.Text <> '';
  Data.CreateNewPlayer(frmPlayerName.txtPlayerName.Text);
  Debug.WriteString(Data.Player.DumpToString);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048e09c
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.InitDSoundAndStartMusic;
begin
  Debug.InProc(ClassName + '.' + 'InitDSoundAndStartMusic', []);
  InitDirectSound(frmMain);
  PlayMusic;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048e17c
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.FillRaceResultsQR;
var
  I: Integer;
begin
  Debug.InProc(ClassName + '.' + 'FillRaceResultsQR', []);
  if Data.GameIni.Finished then
  begin
    Data.FillRankResults;
    for I := 0 to Data.Static.Tracks[Data.Player.TrackToDrive].NrLaps - 1 do
      if Data.GameIni.LapTimes[I] < Data.MenuIni.HighScores[Data.Player.TrackToDrive].Score then
      begin
        Include(Data.RaceResults, RR_BESTLAP);
        Data.MenuIni.HighScores[Data.Player.TrackToDrive].Score := Data.GameIni.LapTimes[I];
        Debug.WriteString('including RR_BESTLAP');
      end;
  end;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048e374
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.FillRaceResultsVR;
var
  I: Integer;
  WonAll: Boolean;
  Character: TCharacterIndex;
  Track: Integer;
begin
  Debug.InProc(ClassName + '.' + 'FillRaceResultsVR', []);
  Track := Data.Player.TrackToDrive;
  if Data.GameIni.Finished then
  begin
    Data.Player.CurrentResult.ClearTuneUps;
    Data.Player.CurrentResult.Points := Data.GameIni.Money;
    Data.Player.CurrentResult.Turbo := Data.GameIni.TurboAmount;
    Data.Player.CurrentResult.Damage := Data.GameIni.Damage;
    Debug.WriteString('playerdump: ' + Data.Player.DumpToString);
    Data.FillRankResults;
    for I := 0 to Data.Static.Tracks[Track].NrLaps - 1 do
      if Data.GameIni.LapTimes[I] < Data.MenuIni.HighScores[Track].Score then
      begin
        Include(Data.RaceResults, RR_BESTLAP);
        Data.MenuIni.HighScores[Track].Score := Data.GameIni.LapTimes[I];
        Debug.WriteString('including RR_BESTLAP');
      end;
    if Data.PlayerPos = 0 then
      if Data.Static.TrackCount - 1 = Track then
      begin
        Include(Data.RaceResults, RR_WINRACE);
        Debug.WriteString('including RR_WINRACE');
        Data.Player.CurrentResult.HasWon := True;
        if Data.Player.CurrentResult.NextUndrivenTrack = Track then
        begin
          WonAll := True;
          for Character := 0 to 4 do
            if not Data.Player.Results[Character].HasWon then
              WonAll := False;
          if WonAll then
          begin
            Include(Data.RaceResults, RR_WINALL);
            Debug.WriteString('including RR_WINALL');
          end;
        end;
      end
      else
      begin
        Include(Data.RaceResults, RR_FORTUNE);
        Debug.WriteString('including RR_FORTUNE');
      end;
    Debug.WriteString('playerpos: ' + IntToStr(Data.PlayerPos));
    Debug.WriteString('QualifyPos: ' +
      IntToStr(Data.Static.Tracks[Track].QualifyPositions[Data.Player.Settings.Difficulty]));
    if Data.PlayerPos <= Data.Static.Tracks[Track].QualifyPositions[Data.Player.Settings.Difficulty] then
    begin
      Include(Data.RaceResults, RR_QUALIFY);
      Debug.WriteString('including RR_QUALIFY');
      Data.Player.CurrentResult.NextUndrivenTrack := Track + 1;
      if Data.Player.CurrentResult.NextUndrivenTrack = Data.Static.TrackCount then
        Data.Player.CurrentResult.NextUndrivenTrack := 0;
    end;
  end;
  Debug.WriteString('currentcharresult:');
  Debug.WriteString(Data.Player.CurrentResult.DumpToString);
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048e9d0
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.FlowQR;
begin
  Debug.InProc(ClassName + '.' + 'FlowQR', []);
  if Data.GameIni.Finished then
    (GetSingletonForm(TfrmResults) as TfrmResults).Enter
  else
    (GetSingletonForm(TfrmQuickRace) as TfrmQuickRace).Enter;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048eae0
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.FlowVR;
begin
  Debug.InProc(ClassName + '.' + 'FlowVR', []);
  if Data.GameIni.Finished then
    (GetSingletonForm(TfrmResults) as TfrmResults).Enter
  else
    (GetSingletonForm(TfrmTrack) as TfrmTrack).Enter;
  Debug.ExitProc;
end;

// FUNCTION: MENU 0x0048ebf0
// KEEP: TfrmMain.Create(nil);
function TfrmMain.IntroFound: Boolean;
begin
  Result := FindIntro <> '';
end;

// Looks for the video of the intro on all drives from C to Z.
// Bug of the original: after the loop, Drive is the character after 'z', so the log shows a wrong drive.
// FUNCTION: MENU 0x0048ec44
// KEEP: TfrmMain.Create(nil);
function TfrmMain.FindIntro: string;
var
  FileName: string;
  Found: Boolean;
  Drive: Char;
begin
  Result := '';
  for Drive := 'c' to 'z' do
  begin
    FileName := Drive + ':\' + Data.MenuIni.IntroAvi;
    Found := FileExists(FileName);
    if Found then
    begin
      Result := FileName;
      Break;
    end;
  end;
  if not Found then
    Debug.WriteString('search on cd: intro not found - ' + Drive + ':\' + Data.MenuIni.IntroAvi);
end;

// Asks for the CD until the intro is found. The player can also stop the menu or go on without the CD.
// FUNCTION: MENU 0x0048ed78
// KEEP: TfrmMain.Create(nil);
procedure TfrmMain.AskForCd;
var
  Done: Boolean;
  Form: TfrmNoCd;
begin
  if not IntroFound then
  begin
    Done := False;
    while not Done do
    begin
      Form := TfrmNoCd.Create(nil);
      Form.ShowModal;
      if Form.ModalResult = mrNo then
      begin
        Application.Terminate;
        Done := True;
      end
      else if Form.ModalResult = mrIgnore then
        Done := True
      else if IntroFound then
        Done := True;
      Form.Free;
    end;
  end;
end;

end.
