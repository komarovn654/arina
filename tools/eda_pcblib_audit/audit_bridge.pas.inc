{ SPDX-License-Identifier: Apache-2.0 }
{ ARINA audit extension. Injected before HandleLibraryCommand in an isolated build. }
Function AuditQuote(S : String) : String;
Begin
    Result := '"' + EscapeJsonString(S) + '"';
End;

Procedure AuditField(Var S : String; Key, Value : String);
Begin
    If S <> '' Then S := S + ',';
    S := S + AuditQuote(Key) + ':';
    If (Value = '') Or (Value = 'null') Then
        S := S + '{"status":"unavailable","value":null,"reason":"reader returned no value"}'
    Else S := S + '{"status":"read","value":' + Value + '}';
End;

Function AuditPrimitive(Prim : IPCB_Primitive; Board : IPCB_Board; Ox, Oy : TCoord) : String;
Var
    S, Settings : String;
    Pad : IPCB_Pad;
    Via : IPCB_Via;
    Track : IPCB_Track;
    Arc : IPCB_Arc;
    Fill : IPCB_Fill;
    Region : IPCB_Region;
    Txt : IPCB_Text;
    Cache : TPadCache;
    HasArc : Boolean;
Begin
    S := '';
    Try AuditField(S, 'layer', AuditQuote(ResolveLayerName(Board, Prim.Layer))); Except AuditField(S, 'layer', ''); End;
    Try AuditField(S, 'layer_id', IntToStr(Ord(Prim.Layer))); Except AuditField(S, 'layer_id', ''); End;
    AuditField(S, 'object_id', IntToStr(Ord(Prim.ObjectId)));
    Case Prim.ObjectId Of
    ePadObject:
    Begin
        AuditField(S, 'kind', '"pad"');
        Pad := Prim;
        Try AuditField(S, 'name', AuditQuote(Pad.Name)); Except AuditField(S, 'name', ''); End;
        Try AuditField(S, 'x', FloatToJsonStr(CoordToMM(Pad.X - Ox))); Except AuditField(S, 'x', ''); End;
        Try AuditField(S, 'y', FloatToJsonStr(CoordToMM(Pad.Y - Oy))); Except AuditField(S, 'y', ''); End;
        Try AuditField(S, 'rotation', FloatToJsonStr(Pad.Rotation)); Except AuditField(S, 'rotation', ''); End;
        Try AuditField(S, 'top_x', FloatToJsonStr(CoordToMM(Pad.TopXSize))); Except AuditField(S, 'top_x', ''); End;
        Try AuditField(S, 'top_y', FloatToJsonStr(CoordToMM(Pad.TopYSize))); Except AuditField(S, 'top_y', ''); End;
        Try AuditField(S, 'mid_x', FloatToJsonStr(CoordToMM(Pad.MidXSize))); Except AuditField(S, 'mid_x', ''); End;
        Try AuditField(S, 'mid_y', FloatToJsonStr(CoordToMM(Pad.MidYSize))); Except AuditField(S, 'mid_y', ''); End;
        Try AuditField(S, 'bottom_x', FloatToJsonStr(CoordToMM(Pad.BotXSize))); Except AuditField(S, 'bottom_x', ''); End;
        Try AuditField(S, 'bottom_y', FloatToJsonStr(CoordToMM(Pad.BotYSize))); Except AuditField(S, 'bottom_y', ''); End;
        Try AuditField(S, 'top_shape', IntToStr(Ord(Pad.TopShape))); Except AuditField(S, 'top_shape', ''); End;
        Try AuditField(S, 'corner_percent', IntToStr(Ord(Pad.CRPercentage[eTopLayer]))); Except AuditField(S, 'corner_percent', ''); End;
        Try AuditField(S, 'stack_mode', IntToStr(Ord(Pad.Mode))); Except AuditField(S, 'stack_mode', ''); End;
        Try AuditField(S, 'hole', FloatToJsonStr(CoordToMM(Pad.HoleSize))); Except AuditField(S, 'hole', ''); End;
        Try AuditField(S, 'hole_kind', IntToStr(Ord(Pad.HoleType))); Except AuditField(S, 'hole_kind', ''); End;
        Try AuditField(S, 'hole_width', FloatToJsonStr(CoordToMM(Pad.HoleWidth))); Except AuditField(S, 'hole_width', ''); End;
        Try AuditField(S, 'hole_rotation', FloatToJsonStr(Pad.HoleRotation)); Except AuditField(S, 'hole_rotation', ''); End;
        Try AuditField(S, 'plated', BoolToJsonStr(Pad.Plated)); Except AuditField(S, 'plated', ''); End;
        Try AuditField(S, 'paste_cache_state', IntToStr(Ord(Pad.Cache.PasteMaskExpansionValid))); Except AuditField(S, 'paste_cache_state', ''); End;
        Try AuditField(S, 'paste_manual', BoolToJsonStr(Pad.Cache.PasteMaskExpansionValid = eCacheManual)); Except AuditField(S, 'paste_manual', ''); End;
        Try AuditField(S, 'paste_stored', FloatToJsonStr(CoordToMM(Pad.Cache.PasteMaskExpansion))); Except AuditField(S, 'paste_stored', ''); End;
        Try AuditField(S, 'paste_top_enabled', PadPasteTopJson(Pad)); Except AuditField(S, 'paste_top_enabled', ''); End;
        Try
            Cache := Pad.GetState_Cache;
        Try AuditField(S, 'mask_cache_state', IntToStr(Ord(Cache.SolderMaskExpansionValid))); Except AuditField(S, 'mask_cache_state', ''); End;
        Try AuditField(S, 'mask_manual', BoolToJsonStr(Cache.SolderMaskExpansionValid = eCacheManual)); Except AuditField(S, 'mask_manual', ''); End;
        Try AuditField(S, 'mask_top_stored', FloatToJsonStr(CoordToMM(Cache.SolderMaskExpansion))); Except AuditField(S, 'mask_top_stored', ''); End;
        Try AuditField(S, 'mask_bottom_stored', FloatToJsonStr(CoordToMM(Cache.SolderMaskBottomExpansion))); Except AuditField(S, 'mask_bottom_stored', ''); End;
        Try AuditField(S, 'mask_separate', BoolToJsonStr(Cache.UseSeparateExpansions)); Except AuditField(S, 'mask_separate', ''); End;
        Except AuditField(S, 'mask_cache', ''); End;
        Try AuditField(S, 'mask_from_hole_edge', BoolToJsonStr(Pad.SolderMaskExpansionFromHoleEdge)); Except AuditField(S, 'mask_from_hole_edge', ''); End;
        Try AuditField(S, 'tented_top', BoolToJsonStr(Pad.IsTenting_Top)); Except AuditField(S, 'tented_top', ''); End;
        Try AuditField(S, 'tented_bottom', BoolToJsonStr(Pad.IsTenting_Bottom)); Except AuditField(S, 'tented_bottom', ''); End;
    End;
    eViaObject:
    Begin
        AuditField(S, 'kind', '"via"');
        Via := Prim;
        Try AuditField(S, 'x', FloatToJsonStr(CoordToMM(Via.X - Ox))); Except AuditField(S, 'x', ''); End;
        Try AuditField(S, 'y', FloatToJsonStr(CoordToMM(Via.Y - Oy))); Except AuditField(S, 'y', ''); End;
        Try AuditField(S, 'diameter', FloatToJsonStr(CoordToMM(Via.Size))); Except AuditField(S, 'diameter', ''); End;
        Try AuditField(S, 'hole', FloatToJsonStr(CoordToMM(Via.HoleSize))); Except AuditField(S, 'hole', ''); End;
        Try AuditField(S, 'start_layer', IntToStr(Ord(Via.LowLayer))); Except AuditField(S, 'start_layer', ''); End;
        Try AuditField(S, 'stop_layer', IntToStr(Ord(Via.HighLayer))); Except AuditField(S, 'stop_layer', ''); End;
        Try AuditField(S, 'stack_mode', IntToStr(Ord(Via.Mode))); Except AuditField(S, 'stack_mode', ''); End;
        Try AuditField(S, 'top_diameter', FloatToJsonStr(CoordToMM(Via.SizeOnLayer(eTopLayer)))); Except AuditField(S, 'top_diameter', ''); End;
        Try AuditField(S, 'mid_diameter', FloatToJsonStr(CoordToMM(Via.SizeOnLayer(eMidLayers)))); Except AuditField(S, 'mid_diameter', ''); End;
        Try AuditField(S, 'bottom_diameter', FloatToJsonStr(CoordToMM(Via.SizeOnLayer(eBottomLayer)))); Except AuditField(S, 'bottom_diameter', ''); End;
        Try
            Cache := Via.GetState_Cache;
        Try AuditField(S, 'mask_cache_state', IntToStr(Ord(Cache.SolderMaskExpansionValid))); Except AuditField(S, 'mask_cache_state', ''); End;
        Try AuditField(S, 'mask_manual', BoolToJsonStr(Cache.SolderMaskExpansionValid = eCacheManual)); Except AuditField(S, 'mask_manual', ''); End;
        Try AuditField(S, 'mask_top_stored', FloatToJsonStr(CoordToMM(Cache.SolderMaskExpansion))); Except AuditField(S, 'mask_top_stored', ''); End;
        Try AuditField(S, 'mask_bottom_stored', FloatToJsonStr(CoordToMM(Cache.SolderMaskBottomExpansion))); Except AuditField(S, 'mask_bottom_stored', ''); End;
        Try AuditField(S, 'mask_separate', BoolToJsonStr(Cache.UseSeparateExpansions)); Except AuditField(S, 'mask_separate', ''); End;
        Except AuditField(S, 'mask_cache', ''); End;
        Try AuditField(S, 'mask_from_hole_edge', BoolToJsonStr(Via.SolderMaskExpansionFromHoleEdge)); Except AuditField(S, 'mask_from_hole_edge', ''); End;
        Try AuditField(S, 'tented_top', BoolToJsonStr(Via.IsTenting_Top)); Except AuditField(S, 'tented_top', ''); End;
        Try AuditField(S, 'tented_bottom', BoolToJsonStr(Via.IsTenting_Bottom)); Except AuditField(S, 'tented_bottom', ''); End;
    End;
    eTrackObject:
    Begin
        AuditField(S, 'kind', '"track"');
        Track := Prim;
        Try AuditField(S, 'x1', FloatToJsonStr(CoordToMM(Track.X1 - Ox))); Except AuditField(S, 'x1', ''); End;
        Try AuditField(S, 'y1', FloatToJsonStr(CoordToMM(Track.Y1 - Oy))); Except AuditField(S, 'y1', ''); End;
        Try AuditField(S, 'x2', FloatToJsonStr(CoordToMM(Track.X2 - Ox))); Except AuditField(S, 'x2', ''); End;
        Try AuditField(S, 'y2', FloatToJsonStr(CoordToMM(Track.Y2 - Oy))); Except AuditField(S, 'y2', ''); End;
        Try AuditField(S, 'width', FloatToJsonStr(CoordToMM(Track.Width))); Except AuditField(S, 'width', ''); End;
    End;
    eArcObject:
    Begin
        AuditField(S, 'kind', '"arc"');
        Arc := Prim;
        Try AuditField(S, 'x', FloatToJsonStr(CoordToMM(Arc.XCenter - Ox))); Except AuditField(S, 'x', ''); End;
        Try AuditField(S, 'y', FloatToJsonStr(CoordToMM(Arc.YCenter - Oy))); Except AuditField(S, 'y', ''); End;
        Try AuditField(S, 'radius', FloatToJsonStr(CoordToMM(Arc.Radius))); Except AuditField(S, 'radius', ''); End;
        Try AuditField(S, 'start_angle', FloatToJsonStr(Arc.StartAngle)); Except AuditField(S, 'start_angle', ''); End;
        Try AuditField(S, 'end_angle', FloatToJsonStr(Arc.EndAngle)); Except AuditField(S, 'end_angle', ''); End;
        Try AuditField(S, 'width', FloatToJsonStr(CoordToMM(Arc.LineWidth))); Except AuditField(S, 'width', ''); End;
    End;
    eFillObject:
    Begin
        AuditField(S, 'kind', '"fill"');
        Fill := Prim;
        Try AuditField(S, 'x1', FloatToJsonStr(CoordToMM(Fill.X1Location - Ox))); Except AuditField(S, 'x1', ''); End;
        Try AuditField(S, 'y1', FloatToJsonStr(CoordToMM(Fill.Y1Location - Oy))); Except AuditField(S, 'y1', ''); End;
        Try AuditField(S, 'x2', FloatToJsonStr(CoordToMM(Fill.X2Location - Ox))); Except AuditField(S, 'x2', ''); End;
        Try AuditField(S, 'y2', FloatToJsonStr(CoordToMM(Fill.Y2Location - Oy))); Except AuditField(S, 'y2', ''); End;
        Try AuditField(S, 'rotation', FloatToJsonStr(Fill.Rotation)); Except AuditField(S, 'rotation', ''); End;
    End;
    eRegionObject:
    Begin
        AuditField(S, 'kind', '"region"');
        Region := Prim;
        Try AuditField(S, 'region_kind', IntToStr(Ord(Region.Kind))); Except AuditField(S, 'region_kind', ''); End;
        Try AuditField(S, 'hole_count', IntToStr(Ord(Region.HoleCount))); Except AuditField(S, 'hole_count', ''); End;
        Try AuditField(S, 'outer_segments', RegionShapeJson(Region, 10000000.0 / 25.4, Ox, Oy, HasArc)); Except AuditField(S, 'outer_segments', ''); End;
    End;
    eTextObject:
    Begin
        AuditField(S, 'kind', '"text"');
        Txt := Prim;
        Try AuditField(S, 'text', AuditQuote(Txt.UnderlyingString)); Except AuditField(S, 'text', ''); End;
        Try AuditField(S, 'x', FloatToJsonStr(CoordToMM(Txt.XLocation - Ox))); Except AuditField(S, 'x', ''); End;
        Try AuditField(S, 'y', FloatToJsonStr(CoordToMM(Txt.YLocation - Oy))); Except AuditField(S, 'y', ''); End;
        Try AuditField(S, 'size', FloatToJsonStr(CoordToMM(Txt.Size))); Except AuditField(S, 'size', ''); End;
        Try AuditField(S, 'rotation', FloatToJsonStr(Txt.Rotation)); Except AuditField(S, 'rotation', ''); End;
    End;
    Else AuditField(S, 'kind', '"unsupported"');
    End;
    If (Prim.ObjectId = eFillObject) Or (Prim.ObjectId = eRegionObject) Then
    Begin
        Settings := FillMaskFieldsJson(Prim, True);
        If Settings <> '' Then Settings := '{' + Copy(Settings, 2, Length(Settings)) + '}';
        AuditField(S, 'mask_paste_settings', Settings);
    End;
    Result := '{' + S + '}';
End;

Function AuditReadPcbLib(Params, RequestId : String; ReadGeometry : Boolean) : String;
Var
    Path, Wanted, Focus, Entries, Entry, AddressKey, Dirty : String;
    Lib : IPCB_Library;
    Doc : IServerDocument;
    LibraryIter : IPCB_LibraryIterator;
    GroupIter : IPCB_GroupIterator;
    Fp, Found : IPCB_LibComponent;
    Prim : IPCB_Primitive;
    Seen : TStringList;
    Matches, Count, Skipped, Duplicates : Integer;
    Ox, Oy : TCoord;
    Frame : String;
Begin
    Path := CanonicalPathValue('path', ExtractJsonValue(Params, 'library_path'));
    Focus := CurrentFocusedDocPath(0);
    If (Path = '') Or (UpperCase(Path) <> UpperCase(Focus)) Then
    Begin
        Result := BuildErrorResponse(RequestId, 'LIBRARY_NOT_ACTIVE', 'Focus the requested open PcbLib before reading');
        Exit;
    End;
    If UpperCase(ExtractFileExt(Focus)) <> '.PCBLIB' Then
    Begin
        Result := BuildErrorResponse(RequestId, 'NO_PCBLIB', 'This document is not a PcbLib');
        Exit;
    End;
    Lib := PCBServer.GetCurrentPCBLibrary;
    If Lib = Nil Then
    Begin
        Result := BuildErrorResponse(RequestId, 'NO_PCBLIB', 'PCBServer returned no active library');
        Exit;
    End;
    Dirty := 'null';
    Try
        Doc := Client.GetDocumentByPath(Focus);
        If Doc <> Nil Then Dirty := BoolToJsonStr(Doc.Modified);
    Except Dirty := 'null'; End;

    Wanted := ExtractJsonValue(Params, 'footprint_name');
    Found := Nil;
    Matches := 0;
    Count := 0;
    Skipped := 0;
    Duplicates := 0;
    Entries := '';
    Frame := 'null';
    LibraryIter := Lib.LibraryIterator_Create;
    Try
        LibraryIter.SetState_FilterAll;
        Fp := LibraryIter.FirstPCBObject;
        While Fp <> Nil Do
        Begin
            If ReadGeometry Then
            Begin
                If Fp.Name = Wanted Then
                Begin
                    Found := Fp;
                    Inc(Matches);
                End;
            End
            Else
            Begin
                Entry := '';
                AuditField(Entry, 'name', AuditQuote(Fp.Name));
                Try AuditField(Entry, 'description', AuditQuote(Fp.Description)); Except AuditField(Entry, 'description', ''); End;
                If Entries <> '' Then Entries := Entries + ',';
                Entries := Entries + '{' + Entry + '}';
                Inc(Count);
            End;
            Fp := LibraryIter.NextPCBObject;
        End;
    Finally
        Lib.LibraryIterator_Destroy(LibraryIter);
    End;

    If ReadGeometry Then
    Begin
        If Matches <> 1 Then
        Begin
            If Matches = 0 Then Result := BuildErrorResponse(RequestId, 'FOOTPRINT_NOT_FOUND', 'No exact footprint name')
            Else Result := BuildErrorResponse(RequestId, 'AMBIGUOUS_FOOTPRINT', 'More than one exact footprint name');
            Exit;
        End;
        Ox := Found.X;
        Oy := Found.Y;
        Frame := '{"units":"mm","angles":"deg","origin_raw":[' + IntToStr(Ox) + ',' + IntToStr(Oy) + '],"coord_per_mil":10000}';
        Seen := TStringList.Create;
        Try
            GroupIter := Found.GroupIterator_Create;
            Try
                Prim := GroupIter.FirstPCBObject;
                While Prim <> Nil Do
                Begin
                    AddressKey := '';
                    Try AddressKey := IntToStr(Prim.I_ObjectAddress); Except End;
                    If (AddressKey <> '') And (Seen.IndexOf(AddressKey) >= 0) Then Inc(Duplicates)
                    Else
                    Begin
                        If AddressKey <> '' Then Seen.Add(AddressKey);
                        Entry := '';
                        Try Entry := AuditPrimitive(Prim, Lib.Board, Ox, Oy); Except End;
                        If Entry = '' Then Inc(Skipped)
                        Else
                        Begin
                            If Entries <> '' Then Entries := Entries + ',';
                            Entries := Entries + Entry;
                            Inc(Count);
                        End;
                    End;
                    If (Length(Entries) > 4000000) Or (Count + Skipped > 10000) Then
                    Begin
                        Result := BuildErrorResponse(RequestId, 'AUDIT_LIMIT', 'Snapshot limit exceeded');
                        Exit;
                    End;
                    Prim := GroupIter.NextPCBObject;
                End;
            Finally
                Found.GroupIterator_Destroy(GroupIter);
            End;
        Finally
            Seen.Free;
        End;
    End;
    If UpperCase(CurrentFocusedDocPath(0)) <> UpperCase(Focus) Then
    Begin
        Result := BuildErrorResponse(RequestId, 'FOCUS_CHANGED', 'Library changed during reading');
        Exit;
    End;
    Result := BuildSuccessResponse(RequestId, '{"library_path":' + AuditQuote(Focus)
        + ',"modified_flag":' + Dirty + ',"footprint_name":' + AuditQuote(Wanted)
        + ',"frame":' + Frame + ',"count":' + IntToStr(Count)
        + ',"skipped":' + IntToStr(Skipped) + ',"duplicates_removed":' + IntToStr(Duplicates)
        + ',"rows":[' + Entries + ']}');
End;
