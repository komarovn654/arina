{ Protected test path compiled into this isolated bridge. }
Function PlacementWriteBoard(Dummy : Integer) : String;
Begin
    Result := '@TEST_BOARD@';
End;

Function PlacementToken(Var Fields : String; Separator : String) : String;
Var P : Integer;
Begin
    P := Pos(Separator, Fields);
    If P = 0 Then
    Begin
        Result := Fields;
        Fields := '';
    End
    Else
    Begin
        Result := Copy(Fields, 1, P - 1);
        Delete(Fields, 1, P);
    End;
End;

Function PlacementFind(Board : IPCB_Board; Name : String) : IPCB_Component;
Var Iterator : IPCB_BoardIterator; Comp : IPCB_Component;
Begin
    Result := Nil;
    Iterator := Board.BoardIterator_Create;
    Try
        Iterator.AddFilter_ObjectSet(MkSet(eComponentObject));
        Iterator.AddFilter_IPCB_LayerSet(LayerSet.AllLayers);
        Iterator.AddFilter_Method(eProcessAll);
        Comp := Iterator.FirstPCBObject;
        While Comp <> Nil Do
        Begin
            If UpperCase(Comp.Name.Text) = UpperCase(Name) Then
            Begin
                If Result <> Nil Then
                Begin
                    Result := Nil;
                    Exit;
                End;
                Result := Comp;
            End;
            Comp := Iterator.NextPCBObject;
        End;
    Finally
        Board.BoardIterator_Destroy(Iterator);
    End;
End;

Function PlacementReadCoord(Text : String; Var Value : Integer) : Boolean;
Var Digits : String;
Begin
    Result := False;
    If (Text <> Trim(Text)) Or Not IsIntStr(Text) Then Exit;
    Digits := Text;
    If Copy(Text, 1, 1) = '-' Then Digits := Copy(Text, 2, Length(Text));
    If (Length(Digits) > 10) Or ((Length(Digits) = 10) And (Digits <> '1000000000')) Then Exit;
    Value := StrToInt(Text);
    Result := IntToStr(Value) = Text;
End;

Function PlacementReadTurn(Text : String; Var Value : Double) : Boolean;
Begin
    Result := True;
    Case Text Of
        '0': Value := 0;
        '90': Value := 90;
        '180': Value := 180;
        '270': Value := 270;
    Else
        Result := False;
    End;
End;

Function PlacementAngleEqual(A, B : Double) : Boolean;
Begin
    Result := (Abs(A - B) <= 0.000001) Or (Abs(Abs(A - B) - 360) <= 0.000001);
End;

{ Only internally generated fields enter the plan. Validate both snapshots
  before the first edit. Use matching native float converters because the
  general bridge parser rejects signed exponents and expects a dot. }
Function PlacementAppendState(Plan : TStringList; X, Y : Integer; Angle : Double) : Boolean;
Var SX, SY, SA : String;
    RoundTrip : Double;
Begin
    Result := False;
    If FloatToJsonStr(Angle) = 'null' Then Exit;
    SX := IntToStr(X);
    SY := IntToStr(Y);
    SA := FloatToStr(Angle);
    Try
        RoundTrip := StrToFloat(SA);
        If (StrToInt(SX) <> X) Or (StrToInt(SY) <> Y)
            Or (FloatToStr(RoundTrip) <> SA)
            Or Not PlacementAngleEqual(RoundTrip, Angle) Then Exit;
    Except Exit; End;
    Plan.Add(SX);
    Plan.Add(SY);
    Plan.Add(SA);
    Result := True;
End;

Function PlacementMatches(Comp : IPCB_Component; X, Y : Integer; Angle : Double) : Boolean;
Begin
    Result := (Comp.x = X) And (Comp.y = Y) And PlacementAngleEqual(Comp.Rotation, Angle);
End;

{ Rotation first, then move the origin and owned primitives as in the original handler. }
Function PlacementSet(Comp : IPCB_Component; X, Y : Integer; Angle : Double) : Boolean;
Var DX, DY : Double;
Begin
    Result := True;
    If PlacementMatches(Comp, X, Y, Angle) Then Exit;
    Result := False;
    PCBServer.SendMessageToRobots(Comp.I_ObjectAddress, c_Broadcast,
        PCBM_BeginModify, c_NoEventData);
    Try
        If Not PlacementAngleEqual(Comp.Rotation, Angle) Then Comp.Rotation := Angle;
        DX := 1.0 * X - Comp.x;
        DY := 1.0 * Y - Comp.y;
        If (Abs(DX) > 2147483647) Or (Abs(DY) > 2147483647) Then Exit;
        If (DX <> 0) Or (DY <> 0) Then Comp.MoveByXY(Round(DX), Round(DY));
        Result := PlacementMatches(Comp, X, Y, Angle);
    Finally
        PCBServer.SendMessageToRobots(Comp.I_ObjectAddress, c_Broadcast,
            PCBM_EndModify, c_NoEventData);
    End;
End;

Function PlacementState(X, Y : Integer; Angle : Double; Units : String) : String;
Begin
    Result := JsonObj(JsonFloat('x', CoordToUnits(X, Units)) + ','
        + JsonFloat('y', CoordToUnits(Y, Units)) + ',' + JsonFloat('rotation', Angle));
End;

Function PlacementRejectedRows(Board : IPCB_Board; Packet, Units : String) : String;
Var Fields, Name, State : String; Comp : IPCB_Component; Count : Integer;
Begin
    Result := '';
    Count := 0;
    While (Packet <> '') And (Count < 64) Do
    Begin
        Inc(Count);
        Fields := PlacementToken(Packet, '|');
        Name := PlacementToken(Fields, ',');
        State := 'null';
        Try
            Comp := PlacementFind(Board, Name);
            If Comp <> Nil Then
                State := PlacementState(Comp.x, Comp.y, Comp.Rotation, Units);
        Except End;
        If Result <> '' Then Result := Result + ',';
        Result := Result + JsonObj(JsonStr('designator', Name) + ','
            + JsonStr('status', 'validation_rejected') + ','
            + JsonRaw('before', State) + ',' + JsonRaw('after', State));
    End;
    Result := '[' + Result + ']';
End;

Procedure PlacementNets(Comp : IPCB_Component; Nets : TStringList);
Var Iterator : IPCB_GroupIterator; Pad : IPCB_Pad;
Begin
    Iterator := Comp.GroupIterator_Create;
    Try
        Iterator.AddFilter_ObjectSet(MkSet(ePadObject));
        Pad := Iterator.FirstPCBObject;
        While Pad <> Nil Do
        Begin
            If Pad.Net <> Nil Then
                If Nets.IndexOf(Pad.Net.Name) < 0 Then Nets.Add(Pad.Net.Name);
            Pad := Iterator.NextPCBObject;
        End;
    Finally
        Comp.GroupIterator_Destroy(Iterator);
    End;
End;

Function PCB_BatchMoveComponents(Params : String; RequestId : String) : String;
Var
    Board : IPCB_Board;
    Comp : IPCB_Component;
    NetObj : IPCB_Net;
    Names, Plan, Nets : TStringList;
    Path, Units, DryText, Moves, Packet, Entry, Fields, Name, XText, YText, AText : String;
    Items, ItemStatus, Before, Target, After, Failure, Rollback : String;
    X, Y, OriginalX, OriginalY, I, K, Attempted, Count, Changed : Integer;
    Angle, OriginalAngle : Double;
    Dry, Valid, RestoreVerified, RefreshOK, RestoreCompleted, NeedsEdit : Boolean;
Begin
    Path := CanonicalPathValue('board_path', ExtractJsonValue(Params, 'board_path'));
    Units := ExtractJsonValue(Params, 'units');
    DryText := ExtractJsonValue(Params, 'dry_run');
    Dry := DryText = 'true';
    If (Path = '') Or ((DryText <> 'true') And (DryText <> 'false'))
        Or ((Units <> 'mil') And (Units <> 'mm')) Then
    Begin
        Result := BuildErrorResponse(RequestId, 'INVALID_MOVE', 'Explicit path, units and dry_run required');
        Exit;
    End;
    If Not Dry Then
        If (PlacementWriteBoard(0) = '') Or (UpperCase(Path) <> UpperCase(PlacementWriteBoard(0))) Then
        Begin
            Result := BuildErrorResponse(RequestId, 'TEST_BOARD_REQUIRED', 'Write is restricted to the staged test board');
            Exit;
        End;
    If UpperCase(CurrentFocusedDocPath(0)) <> UpperCase(Path) Then
    Begin
        Result := BuildErrorResponse(RequestId, 'BOARD_MISMATCH', 'The requested PCB must be the active document');
        Exit;
    End;
    Board := PCBServer.GetCurrentPCBBoard;
    If Board = Nil Then
    Begin
        Result := BuildErrorResponse(RequestId, 'NO_PCB', 'No active PCB');
        Exit;
    End;
    If UpperCase(Board.FileName) <> UpperCase(Path) Then
    Begin
        Result := BuildErrorResponse(RequestId, 'BOARD_MISMATCH', Board.FileName);
        Exit;
    End;

    Moves := ExtractJsonValue(Params, 'moves');
    Packet := Moves;
    Names := TStringList.Create;
    Plan := TStringList.Create;
    Nets := TStringList.Create;
    Try
        Failure := '';
        NeedsEdit := False;
        If Moves = '' Then Failure := 'At least one component is required';
        While (Moves <> '') And (Failure = '') Do
        Begin
            Entry := PlacementToken(Moves, '|');
            Fields := Entry;
            Name := PlacementToken(Fields, ',');
            XText := PlacementToken(Fields, ',');
            YText := PlacementToken(Fields, ',');
            AText := PlacementToken(Fields, ',');
            If (Name = '') Or (Entry <> Name + ',' + XText + ',' + YText + ',' + AText)
                Or (Fields <> '') Or (Names.Count >= 64)
                Or ((XText = '') And (YText = '') And (AText = ''))
                Or (Names.IndexOf(UpperCase(Name)) >= 0) Then
                Failure := 'Invalid or duplicate component in packet: ' + Name
            Else
            Begin
                Comp := PlacementFind(Board, Name);
                If Comp = Nil Then Failure := 'Component missing or ambiguous: ' + Name
                Else If Not Comp.Moveable Then Failure := 'Component is Locked: ' + Name
                Else
                Begin
                    OriginalX := Comp.x;
                    OriginalY := Comp.y;
                    OriginalAngle := Comp.Rotation;
                    X := OriginalX;
                    Y := OriginalY;
                    Angle := OriginalAngle;
                    If (XText <> '') And Not PlacementReadCoord(XText, X) Then
                        Failure := 'Invalid X coordinate: ' + Name
                    Else If (YText <> '') And Not PlacementReadCoord(YText, Y) Then
                        Failure := 'Invalid Y coordinate: ' + Name
                    Else If (AText <> '') And Not PlacementReadTurn(AText, Angle) Then
                        Failure := 'Rotation must be 0, 90, 180 or 270 degrees: ' + Name
                    Else If (Abs(1.0 * X - OriginalX) > 2147483647)
                        Or (Abs(1.0 * Y - OriginalY) > 2147483647) Then
                        Failure := 'Invalid position: ' + Name
                    Else If Not PlacementAppendState(Plan, OriginalX, OriginalY, OriginalAngle) Then
                        Failure := 'Original placement cannot be represented: ' + Name
                    Else If Not PlacementAppendState(Plan, X, Y, Angle) Then
                        Failure := 'Target placement cannot be represented: ' + Name
                    Else
                    Begin
                        Names.Add(UpperCase(Name));
                        If Not PlacementMatches(Comp, X, Y, Angle) Then NeedsEdit := True;
                    End;
                End;
            End;
        End;
        If Failure <> '' Then
        Begin
            Result := BuildSuccessResponse(RequestId, JsonObj(JsonBool('ok', False) + ','
                + JsonStr('code', 'VALIDATION_FAILED') + ',' + JsonStr('reason', Failure) + ','
                + JsonStr('board_path', Path) + ',' + JsonStr('units', Units) + ','
                + JsonStr('rotation_units', 'degrees') + ',' + JsonBool('dry_run', Dry) + ','
                + JsonInt('moves_applied', 0) + ',' + JsonStr('rollback', 'not_needed') + ','
                + JsonRaw('components', PlacementRejectedRows(Board, Packet, Units))));
            Exit;
        End;

        Count := Names.Count;
        Attempted := -1;
        Changed := 0;
        Rollback := 'not_needed';
        RefreshOK := True;
        If (Not Dry) And NeedsEdit Then
        Begin
            Try
                PcbBeginEdit(0);
                Try
                    For I := 0 To Count - 1 Do
                    Begin
                        Comp := PlacementFind(Board, Names[I]);
                        If Comp = Nil Then
                        Begin
                            Failure := 'Component no longer resolves: ' + Names[I];
                            Break;
                        End;
                        K := I * 6;
                        If (Not Comp.Moveable) Or Not PlacementMatches(Comp, StrToInt(Plan[K]),
                            StrToInt(Plan[K+1]), StrToFloat(Plan[K+2])) Then
                        Begin
                            Failure := 'Component state changed since validation: ' + Names[I];
                            Break;
                        End;
                        X := StrToInt(Plan[K+3]);
                        Y := StrToInt(Plan[K+4]);
                        Angle := StrToFloat(Plan[K+5]);
                        If Not PlacementMatches(Comp, X, Y, Angle) Then
                        Begin
                            PlacementNets(Comp, Nets);
                            Attempted := I;
                            If Not PlacementSet(Comp, X, Y, Angle) Then
                            Begin
                                Failure := 'Placement readback failed: ' + Names[I];
                                Break;
                            End;
                            Inc(Changed);
                        End;
                    End;
                Finally
                    PcbEndEdit(0);
                End;
                For I := 0 To Count - 1 Do
                Begin
                    If Failure <> '' Then Break;
                    K := I * 6;
                    Comp := PlacementFind(Board, Names[I]);
                    If Comp = Nil Then Failure := 'Component missing after edit: ' + Names[I]
                    Else If Not PlacementMatches(Comp, StrToInt(Plan[K+3]), StrToInt(Plan[K+4]),
                        StrToFloat(Plan[K+5])) Then Failure := 'Final readback differs: ' + Names[I];
                End;
            Except
                Failure := 'Edit or readback failed. See component results and rollback status';
            End;
            If (Failure <> '') And (Attempted >= 0) Then
            Begin
                RestoreCompleted := True;
                Try
                    PcbBeginEdit(0);
                    Try
                        For I := Attempted Downto 0 Do
                        Begin
                            Try
                                Comp := PlacementFind(Board, Names[I]);
                                If Comp = Nil Then RestoreCompleted := False
                                Else
                                Begin
                                    K := I * 6;
                                    If Not PlacementSet(Comp, StrToInt(Plan[K]), StrToInt(Plan[K+1]),
                                        StrToFloat(Plan[K+2])) Then RestoreCompleted := False;
                                End;
                            Except RestoreCompleted := False; End;
                        End;
                    Finally
                        PcbEndEdit(0);
                    End;
                Except RestoreCompleted := False; End;
                If RestoreCompleted Then Rollback := 'pending_readback'
                Else Rollback := 'unverified';
            End;
            If Attempted >= 0 Then
            Begin
                For I := 0 To Nets.Count - 1 Do
                Begin
                    Try
                        NetObj := FindNetByName(Board, Nets[I]);
                        If NetObj <> Nil Then Board.AnalyzeNet(NetObj);
                    Except RefreshOK := False; End;
                End;
                Try MarkDocDirtyByPath(Board.FileName); Except RefreshOK := False; End;
            End;
        End;

        Items := '';
        RestoreVerified := True;
        For I := 0 To Count - 1 Do
        Begin
            K := I * 6;
            Before := PlacementState(StrToInt(Plan[K]), StrToInt(Plan[K+1]),
                StrToFloat(Plan[K+2]), Units);
            Target := PlacementState(StrToInt(Plan[K+3]), StrToInt(Plan[K+4]),
                StrToFloat(Plan[K+5]), Units);
            After := 'null';
            Valid := False;
            Name := Names[I];
            Try
                Comp := PlacementFind(Board, Name);
                If Comp <> Nil Then
                Begin
                    Name := Comp.Name.Text;
                    After := PlacementState(Comp.x, Comp.y, Comp.Rotation, Units);
                    Valid := PlacementMatches(Comp, StrToInt(Plan[K]), StrToInt(Plan[K+1]),
                        StrToFloat(Plan[K+2]));
                End;
            Except End;
            If Not Valid Then RestoreVerified := False;
            If Dry Then ItemStatus := 'validated'
            Else If After = 'null' Then ItemStatus := 'unverified'
            Else If Failure = '' Then
            Begin
                If Valid Then ItemStatus := 'unchanged' Else ItemStatus := 'moved';
            End
            Else If Valid Then ItemStatus := 'original_position_observed'
            Else ItemStatus := 'differs_from_original';
            If Items <> '' Then Items := Items + ',';
            Items := Items + JsonObj(JsonStr('designator', Name) + ',' + JsonStr('status', ItemStatus)
                + ',' + JsonRaw('before', Before) + ',' + JsonRaw('target', Target)
                + ',' + JsonRaw('after', After));
        End;
        If Rollback = 'pending_readback' Then
            If RestoreVerified Then Rollback := 'verified' Else Rollback := 'unverified';
        If Rollback = 'unverified' Then
            Target := JsonRaw('moves_applied', 'null')
        Else If Failure <> '' Then Target := JsonInt('moves_applied', 0)
        Else Target := JsonInt('moves_applied', Changed);
        Result := BuildSuccessResponse(RequestId, JsonObj(JsonBool('ok', Failure = '') + ','
            + JsonStr('board_path', Path) + ',' + JsonStr('units', Units) + ','
            + JsonStr('rotation_units', 'degrees') + ',' + JsonBool('dry_run', Dry) + ','
            + Target + ',' + JsonStr('rollback', Rollback) + ','
            + JsonBool('refresh_ok', RefreshOK) + ',' + JsonStr('reason', Failure) + ','
            + JsonRaw('components', '[' + Items + ']')));
    Finally
        Nets.Free;
        Plan.Free;
        Names.Free;
    End;
End;
