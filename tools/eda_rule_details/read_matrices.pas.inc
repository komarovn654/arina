{ Audit-only readers for the rule details response. }
Function AuditClearanceObjectName(Id : Integer) : String;
Begin
    If Id = 0 Then Result := 'Arc'
    Else If Id = 1 Then Result := 'Track'
    Else If Id = 9 Then Result := 'Hole'
    Else Result := ClearanceKindName(Id);
End;

Function AuditOutlineEdgeName(Id : Integer) : String;
Begin
    Case Id Of
        10: Result := 'OutlineEdge';
        11: Result := 'CavityEdge';
        12: Result := 'CutoutEdge';
        13: Result := 'SplitBarrier';
        14: Result := 'SplitContinuation';
    End;
End;

Function AuditClearanceMatrix(R : IPCB_ClearanceConstraint) : String;
Var
    A, B, ProbeA, Value : Integer;
    Cells, NameA, NameB, Key, Scope : String;
Begin
    Cells := '';
    For A := 0 To 8 Do
    Begin
        NameA := AuditClearanceObjectName(A);
        ProbeA := ClearanceKindByName(NameA);
        For B := A To 9 Do
        Begin
            NameB := AuditClearanceObjectName(B);
            Key := NameA + '-' + NameB;
            If Cells <> '' Then Cells := Cells + ',';
            { The primitive reader has no Hole probe. A negative Want selects read only. }
            Value := -1;
            If B < 9 Then Value := ClearanceCellAt(R, ProbeA, ClearanceKindByName(NameB), -1);
            If Value < 0 Then Cells := Cells + JsonNull(Key)
            Else Cells := Cells + JsonInt(Key, Value);
        End;
    End;
    Scope := JsonNull('net_scope_id');
    Try Scope := JsonInt('net_scope_id', Ord(R.NetScope)); Except End;
    Result := JsonObj(JsonInt('coord_per_mil', 10000) + ',' + Scope + ','
        + JsonStr('hole_clearance_status', 'unsupported') + ','
        + JsonRaw('object_clearance_coord', JsonObj(Cells)));
End;

Function AuditRoutingLayerMatrix(Board : IPCB_Board; R : IPCB_RoutingLayersRule) : String;
Var
    LayerObj : IPCB_LayerObject_V7;
    L : TLayer;
    Rows, Allowed : String;
Begin
    Rows := '';
    LayerObj := Board.LayerStack_V7.FirstLayer;
    While LayerObj <> Nil Do
    Begin
        L := LayerObj.LayerID;
        If (L >= eTopLayer) And (L <= eBottomLayer) Then
        Begin
            Allowed := JsonNull('allowed');
            Try Allowed := JsonBool('allowed', R.RoutingLayers(L)); Except End;
            If Rows <> '' Then Rows := Rows + ',';
            Rows := Rows + JsonObj(JsonStr('name', LayerObj.Name) + ','
                + JsonInt('layer_id', Ord(L)) + ',' + Allowed);
        End;
        LayerObj := Board.LayerStack_V7.NextLayer(LayerObj);
    End;
    Result := JsonObj(JsonRaw('routing_layers', '[' + Rows + ']'));
End;

Function AuditBoardOutlineMatrix(R : IPCB_BoardOutlineClearanceConstraint) : String;
Var
    Obj, Edge, Value : Integer;
    Cells, Key : String;
Begin
    Cells := '';
    For Edge := 10 To 14 Do
        For Obj := 0 To 8 Do
        Begin
            Key := AuditClearanceObjectName(Obj) + '-' + AuditOutlineEdgeName(Edge);
            If Cells <> '' Then Cells := Cells + ',';
            Value := -1;
            Try Value := R.GetClearance(Obj, Edge); Except End;
            If Value < 0 Then Cells := Cells + JsonNull(Key)
            Else Cells := Cells + JsonInt(Key, Value);
        End;
    Result := JsonObj(JsonInt('coord_per_mil', 10000) + ','
        + JsonRaw('edge_clearance_coord', JsonObj(Cells)));
End;

Function AuditRuleMatrix(Board : IPCB_Board; RuleName : String; Kind : Integer) : String;
Var
    Iter : IPCB_BoardIterator;
    Clear : IPCB_ClearanceConstraint;
    Routes : IPCB_RoutingLayersRule;
    Outline : IPCB_BoardOutlineClearanceConstraint;
Begin
    Result := JsonObj(JsonStr('status', 'unsupported_rule_kind'));
    If (Kind <> eRule_Clearance) And (Kind <> 9) And (Kind <> 63) Then Exit;

    Result := JsonObj(JsonStr('status', 'rule_not_found'));
    Iter := Board.BoardIterator_Create;
    Try
        Iter.AddFilter_ObjectSet(MkSet(eRuleObject));
        Iter.AddFilter_IPCB_LayerSet(LayerSet.AllLayers);
        Iter.AddFilter_Method(eProcessAll);
        If Kind = eRule_Clearance Then
        Begin
            Clear := Iter.FirstPCBObject;
            While Clear <> Nil Do
            Begin
                If (Clear.RuleKind = Kind) And (Clear.Name = RuleName) Then
                Begin
                    Result := AuditClearanceMatrix(Clear);
                    Break;
                End;
                Clear := Iter.NextPCBObject;
            End;
        End
        Else If Kind = 9 Then
        Begin
            Routes := Iter.FirstPCBObject;
            While Routes <> Nil Do
            Begin
                If (Routes.RuleKind = Kind) And (Routes.Name = RuleName) Then
                Begin
                    Result := AuditRoutingLayerMatrix(Board, Routes);
                    Break;
                End;
                Routes := Iter.NextPCBObject;
            End;
        End
        Else
        Begin
            Outline := Iter.FirstPCBObject;
            While Outline <> Nil Do
            Begin
                If (Outline.RuleKind = Kind) And (Outline.Name = RuleName) Then
                Begin
                    Result := AuditBoardOutlineMatrix(Outline);
                    Break;
                End;
                Outline := Iter.NextPCBObject;
            End;
        End;
    Finally
        Board.BoardIterator_Destroy(Iter);
    End;
End;
