// The base of the menu's data: objects that can be copied, dumped as text and kept in a file, and
// lists of them. The names of the unit, the classes, Assign and DumpToString are in Menu.exe, and
// LoadFromStream in units that use this one; the others are ours.
unit BaseData;

interface

uses
  SysUtils, Classes;

type
  TDataName = string[32];

  TDataStream = class(TFileStream)
  public
    procedure ReadInteger(var Value: Integer);
    procedure ReadName(var Value: TDataName);
    procedure ReadBoolean(var Value: Boolean);
    procedure WriteInteger(Value: Integer);
    procedure WriteName(const Value: TDataName);
    procedure WriteBoolean(Value: Boolean);
  end;

  TDataObject = class
  public
    constructor Create; virtual;
    destructor Destroy; override;
    function DumpToString: string; virtual; abstract;
    procedure Assign(Source: TDataObject); virtual;
    procedure SaveToStream(Stream: TDataStream); virtual;
    procedure LoadFromStream(Stream: TDataStream); virtual;
  end;

  TDataObjectClass = class of TDataObject;

  TDataList = class(TDataObject)
  private
    FItemClass: TDataObjectClass;
    FItems: TList;
  public
    constructor Create(AItemClass: TDataObjectClass); reintroduce; virtual;
    destructor Destroy; override;
    procedure Assign(Source: TDataObject); override;
    function GetItem(Index: Integer): TDataObject;
    procedure SaveToStream(Stream: TDataStream); override;
    procedure LoadFromStream(Stream: TDataStream); override;
    function Add(Item: TDataObject): Integer;
    procedure Clear;
    function Count: Integer;
    function DumpToString: string; override;
    property Items[Index: Integer]: TDataObject read GetItem; default;
  end;

  TIntegerList = class(TDataObject)
  private
    FItems: TList;
  public
    constructor Create; override;
    destructor Destroy; override;
    procedure Assign(Source: TDataObject); override;
    function GetItem(Index: Integer): Integer;
    procedure SaveToStream(Stream: TDataStream); override;
    procedure LoadFromStream(Stream: TDataStream); override;
    function Add(Value: Integer): Integer;
    procedure Clear;
    function Count: Integer;
    function DumpToString: string; override;
    property Items[Index: Integer]: Integer read GetItem; default;
  end;

implementation

{ TDataStream }

// FUNCTION: MENU 0x00463518
procedure TDataStream.ReadInteger(var Value: Integer);
begin
  ReadBuffer(Value, SizeOf(Value));
end;

// FUNCTION: MENU 0x00463538
procedure TDataStream.ReadName(var Value: TDataName);
begin
  ReadBuffer(Value, SizeOf(Value));
end;

// FUNCTION: MENU 0x00463558
procedure TDataStream.ReadBoolean(var Value: Boolean);
begin
  ReadBuffer(Value, SizeOf(Value));
end;

// FUNCTION: MENU 0x00463578
procedure TDataStream.WriteInteger(Value: Integer);
begin
  WriteBuffer(Value, SizeOf(Value));
end;

// FUNCTION: MENU 0x00463598
procedure TDataStream.WriteName(const Value: TDataName);
begin
  WriteBuffer(Value, SizeOf(Value));
end;

// FUNCTION: MENU 0x004635b8
procedure TDataStream.WriteBoolean(Value: Boolean);
begin
  WriteBuffer(Value, SizeOf(Value));
end;

{ TDataObject }

// FUNCTION: MENU 0x004635d8
constructor TDataObject.Create;
begin
  inherited Create;
end;

// FUNCTION: MENU 0x0046361c
destructor TDataObject.Destroy;
begin
  inherited Destroy;
end;




































































































// FUNCTION: MENU 0x00463650
procedure TDataObject.Assign(Source: TDataObject);
begin
  Assert(Source.ClassType = ClassType, ClassName + '.Assign: Incompatible classtype');
end;

{ TDataList }

// FUNCTION: MENU 0x00463734
constructor TDataList.Create(AItemClass: TDataObjectClass);
begin
  inherited Create;
  FItems := TList.Create;
  FItemClass := AItemClass;
end;

// FUNCTION: MENU 0x00463794
destructor TDataList.Destroy;
begin
  Clear;
  FItems.Free;
  FItems := nil;
  inherited Destroy;
end;

// FUNCTION: MENU 0x004637e0
procedure TDataList.Assign(Source: TDataObject);
var
  I: Integer;
  Item: TDataObject;
begin
  inherited Assign(Source);
  Clear;
  for I := 0 to (Source as TDataList).Count - 1 do
  begin
    Item := FItemClass.Create;
    Item.Assign((Source as TDataList)[I]);
    Add(Item);
  end;
end;


// FUNCTION: MENU 0x00463870
function TDataList.GetItem(Index: Integer): TDataObject;
begin
  Assert((Index >= 0) and (Index < Count), Format('Index [%d] out of range.', [Index]));
  Result := FItems[Index];
end;

// FUNCTION: MENU 0x00463950
procedure TDataList.SaveToStream(Stream: TDataStream);
var
  N, I: Integer;
  Item: TDataObject;
begin
  N := Count;
  Stream.WriteInteger(N);
  for I := 0 to N - 1 do
  begin
    Item := Items[I];
    Item.SaveToStream(Stream);
  end;
end;

// FUNCTION: MENU 0x004639b4
procedure TDataList.LoadFromStream(Stream: TDataStream);
var
  N, I: Integer;
  Item: TDataObject;
begin
  Clear;
  Stream.ReadInteger(N);
  for I := 0 to N - 1 do
  begin
    Item := FItemClass.Create;
    Item.LoadFromStream(Stream);
    Add(Item);
  end;
end;









// FUNCTION: MENU 0x00463a20
function TDataList.Add(Item: TDataObject): Integer;
begin
  Assert(Item is FItemClass);
  Result := FItems.Add(Item);
end;

// FUNCTION: MENU 0x00463aac
procedure TDataList.Clear;
var
  I: Integer;
begin
  for I := 0 to FItems.Count - 1 do
    Items[I].Free;
  FItems.Clear;
end;

// FUNCTION: MENU 0x00463b00
function TDataList.Count: Integer;
begin
  Result := FItems.Count;
end;

{ TIntegerList }

// FUNCTION: MENU 0x00463b1c
constructor TIntegerList.Create;
begin
  inherited Create;
  FItems := TList.Create;
end;

// FUNCTION: MENU 0x00463b70
destructor TIntegerList.Destroy;
begin
  FItems.Free;
  inherited Destroy;
end;

// FUNCTION: MENU 0x00463bac
procedure TIntegerList.Assign(Source: TDataObject);
var
  I: Integer;
begin
  inherited Assign(Source);
  Clear;
  for I := 0 to (Source as TIntegerList).Count - 1 do
    Add((Source as TIntegerList)[I]);
end;













































// FUNCTION: MENU 0x00463c24
function TIntegerList.GetItem(Index: Integer): Integer;
begin
  Assert((Index >= 0) and (Index < Count), Format('Index [%d] out of range.', [Index]));
  Result := Integer(FItems[Index]);
end;

// FUNCTION: MENU 0x00463d04
procedure TIntegerList.SaveToStream(Stream: TDataStream);
var
  N, I, Value: Integer;
begin
  N := Count;
  Stream.WriteInteger(N);
  for I := 0 to Count - 1 do
  begin
    Value := Items[I];
    Stream.WriteInteger(Value);
  end;
end;

// FUNCTION: MENU 0x00463d6c
procedure TIntegerList.LoadFromStream(Stream: TDataStream);
var
  N, I, Value: Integer;
begin
  Clear;
  Stream.ReadInteger(N);
  for I := 0 to N - 1 do
  begin
    Stream.ReadInteger(Value);
    Add(Value);
  end;
end;

// FUNCTION: MENU 0x00463dcc
function TIntegerList.Add(Value: Integer): Integer;
begin
  Result := FItems.Add(Pointer(Value));
end;

// FUNCTION: MENU 0x00463df0
procedure TIntegerList.Clear;
begin
  FItems.Clear;
end;

// FUNCTION: MENU 0x00463e08
function TIntegerList.Count: Integer;
begin
  Result := FItems.Count;
end;

// FUNCTION: MENU 0x00463e24
function TDataList.DumpToString: string;
var
  I: Integer;
  S: string;
begin
  S := #10#13'DataList of : ' + FItemClass.ClassName + #10#13;
  for I := 0 to Count - 1 do
    S := S + ' / ' + Items[I].DumpToString;
  Result := S;
end;

// FUNCTION: MENU 0x00463f58
function TIntegerList.DumpToString: string;
begin
end;

// FUNCTION: MENU 0x00463f68
procedure TDataObject.LoadFromStream(Stream: TDataStream);
begin
end;

// FUNCTION: MENU 0x00463f78
procedure TDataObject.SaveToStream(Stream: TDataStream);
begin
end;

end.
