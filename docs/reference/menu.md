# MenuData/Menu.exe — the front end

Menu.exe is a Delphi (Borland, 1999 runtime) VCL application, not the
MSVC/winlib program A2 Racer II used. VRacer.exe runs it and reads
`menu.ini [GENERAL] EXITCODE` afterwards to decide whether to start spel.dat
(CONFIRMED, session 2).

## Approach

Delphi binaries keep a lot of structure that MSVC ones do not:

- **DFM form resources** (`RT_RCDATA` named after the form class, e.g.
  `TFRMNOCD`) describe every form, its controls, their positions, captions,
  images and the names of the event handlers. Extracting and decoding them
  (binary DFM → text) should give most of the layout without disassembly.
- **RTTI and VMTs**: class names, published methods and fields, so handlers
  named in the DFMs map to code addresses.
- The VCL and RTL are standard library code and can be recognised and skipped.

Both are built (session 4); see "Forms and handlers" below.

## Forms and handlers (session 4)

- CONFIRMED: `tools/research/dfm.py` converts all 30 `TPF0` forms in RCDATA to Delphi's
  text layout, each consumed byte-exactly. Output in
  `.work/menu_forms/<FORM>.txt`; embedded bitmaps are summarised by size.
- CONFIRMED: the 191 event bindings in the forms (152 distinct form/handler
  pairs) all resolve to code addresses through each class's VMT method table
  (VMT found by its self-pointer at +76; class name at -44, method table at
  -52, parent at -36; parents walked for inherited handlers). Table:
  `data/menu_handlers.tsv`. 196 classes have VMTs.
- Most screen classes derive from `TGameMenuScreen`. Controls are Davilex's
  own (`TDaviGraphicButton`, `TDaviGraphicDef`, `TDaviGraphicGrid`,
  `TDaviImage`, `TDaviWavPlayer`) next to stock `TImage`, `TLabel`, `TTimer`.
- Captions in the forms are placeholders (`lblTrackName`, `btnOk`, ...); the
  shown texts come from the INI files at run time (LIKELY `MenuCaps.ini` and
  `menu.ini`; not traced).
- Examples: `TfrmQuickRace` (VMT 0x47f6fc): btnOkClick, btnPrev/NextTrackClick,
  btnPrev/NextCharClick, FormShow, FormCreate. `TfrmMainScreen` (0x485310):
  btnQuickRaceClick, btnVacRaceClick, btnPlayerClick, btnOptionsClick,
  btnExitClick. `TfrmWheelOfFortune` (0x48b9ec): btnStartWheelClick,
  btnStopWheelClick.
- `TfrmGarage` has tune-up buttons `btnTUMotor`, `btnTUGears`, `btnTUTires`,
  `btnTUABS`, plus `btnOil` and `btnRepair`. Motor, gearbox and tyres are the
  three upgrade tiers of PhysN.dat: spel.dat reads game.ini `[PLAYER] motor`,
  `banden` and `versnellingsbak` into the tier globals 0x54d0a0, 0x54d0a4 and
  0x54d0b0 (0x4367c0, CONFIRMED). That the garage writes those keys is LIKELY
  (A2's menu does; not traced in Menu.exe).
- The `EXITCODE` write (string at 0x46ed28, referenced at 0x46eb69/0x46eb82)
  sits in `TData` code that no form binds, so it is not a published handler.

## Assets (from file names; screens not yet matched to forms)

| group | files |
|---|---|
| full screens (800×600×24) | MAINSCRE, PLAYER, CHARACTE, DIFFICUL, GARAGE, HOST, OPTIONS, QUICKRAC, RESULTS, TRACK, TRACKINT, TRACKWIN, WINRACE, EMPTY |
| characters | HIPPIE, JOHNNY, OUDJES, SJAAK, SMAKSIE (+ `.avi` clips, Sjonnie.avi) |
| car pictures | CAR_HIP/JOH/OUD/SJA/SMA, PRE_*1/2, QR_*, RAD_*, RES_*, WIN_* |
| popups | POP_CHSP, GWIN, JOYS, KEYS, NOCD, REMP, ROND, SPLR, STD1, STD2, STRT, WHEE |
| upgrades and prices | PRY_000/010/025/100/150, PRY_BAND/MOTO/REM/TURB |
| options | OPT_DHIG, OPT_DLOW, OPT_MUZ1, OPT_SFX1, OPT_STE1, WHEELOFF |
| tracks | Track0..5, Track0r, track0..5_0..3, QR_TRC0..5 |
| list markers | L_blue, L_green, L_lblue, L_red (`menu.ini [BITMAPS]`) |
| sound | menumsc.wav (music), Applaus, buy, nexttrck, Wheel, StartRad/StopRad, character voice lines |

Readings of the names (SPECULATIVE until the forms are decoded): PRY = prijs
(price), BAND/MOTO/REM/TURB = banden (tyres), motor, remmen (brakes), turbo;
ROND = ronde (lap); SPLR = speler (player); REMP = remove player.

## menu.ini

`[GENERAL]` PREVSTATE, EXITCODE, CURRENTPLAYER, INTROAVI; `[ordinalnumbers]`;
`[FORMAT] TIME=%d:%.2d:%.2d`; `[LAYOUT] TITLEFONTSIZE`; `[BITMAPS]`;
`[HIGHSCORES]` (six score/name pairs); `[MENUSTRINGS]` (Dutch UI messages).
