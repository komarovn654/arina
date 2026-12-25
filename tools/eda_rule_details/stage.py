"""Prepare an EDA Agent 0.8.6 read-only matrix experiment outside its installation."""

import argparse
import ast
from hashlib import sha256
from pathlib import Path
import runpy


DETAILS_HELP = """        With details=True, read one named rule on the specified active board.
        Returns its scopes and the available Clearance, Routing Layers or
        Board Outline matrix. Matrix lengths are raw internal coordinates.
"""
OLD_DETAILS_LIMITS = """        Null entries indicate read failures. Any supplied board_path must be
        the active PCB's full absolute path. The default call lists rules.
"""
DETAILS_LIMITS = """        Null entries indicate unavailable cells. In Clearance, Hole cells
        are null and hole_clearance_status is "unsupported". Detail reads
        require the active PCB's full absolute path. The default call lists rules.
"""


def replace_once(text: str, old: str, new: str) -> str:
    if text.count(old) != 1:
        raise ValueError(f"Expected one occurrence of {old!r}")
    return text.replace(old, new, 1)


def patch_bridge(bundled: str, readers: str) -> str:
    start = bundled.index("Function PCB_GetDesignRules(Params")
    stop = bundled.index("{..............................................................................}", start)
    original = bundled[start:stop]
    changed = replace_once(
        original,
        "    Kind : Integer;\nBegin",
        "    Kind : Integer;\n    RuleName, ExpectedPath : String;\nBegin",
    )
    changed = replace_once(
        changed,
        "    { The clearance-family gaps first, typed, because",
        """    If ExtractJsonValue(Params, 'details') = 'true' Then
    Begin
        RuleName := ExtractJsonValue(Params, 'rule_name');
        ExpectedPath := ExtractJsonValue(Params, 'board_path');
        If (RuleName = '') Or (ExpectedPath = '') Then
        Begin
            Result := BuildErrorResponse(RequestId, 'MISSING_PARAM',
                'Detail reads require rule_name and the full board_path');
            Exit;
        End;
        If LowerCase(Board.FileName) <> LowerCase(ExpectedPath) Then
        Begin
            Result := BuildErrorResponse(RequestId, 'BOARD_MISMATCH',
                'The active PCB is ' + Board.FileName);
            Exit;
        End;
        Rule := PCB_FindRuleByName(Board, RuleName);
        If Rule = Nil Then
        Begin
            Result := BuildErrorResponse(RequestId, 'NOT_FOUND', 'Rule not found: ' + RuleName);
            Exit;
        End;
        Kind := Rule.RuleKind;
        Result := BuildSuccessResponse(RequestId, JsonObj(
            JsonStr('board_path', Board.FileName) + ',' + JsonStr('name', Rule.Name) + ','
            + JsonInt('rule_kind', Kind) + ',' + JsonInt('priority', Rule.Priority) + ','
            + JsonBool('enabled', Rule.Enabled) + ',' + JsonBool('drc_enabled', Rule.DRCEnabled) + ','
            + JsonStr('scope_1', Rule.Scope1Expression) + ','
            + JsonStr('scope_2', Rule.Scope2Expression) + ','
            + JsonRaw('details', AuditRuleMatrix(Board, RuleName, Kind))));
        Exit;
    End;

    { The clearance-family gaps first, typed, because""",
    )
    output = replace_once(bundled, original, "")
    marker = "Function RuleExtrasFanout("
    return replace_once(output, marker, readers.rstrip() + "\n\n" + changed + marker)


def patch_tool(source: str) -> str:
    if DETAILS_HELP + DETAILS_LIMITS in source:
        return source
    if DETAILS_HELP + OLD_DETAILS_LIMITS in source:
        return replace_once(source, DETAILS_HELP + OLD_DETAILS_LIMITS, DETAILS_HELP + DETAILS_LIMITS)

    updated = replace_once(
        source,
        "    async def pcb_get_design_rules() -> dict[str, Any]:",
        """    async def pcb_get_design_rules(
        details: bool = False, rule_name: str = "", board_path: str = "",
    ) -> dict[str, Any]:""",
    )
    updated = replace_once(
        updated,
        '        bridge = get_bridge()\n'
        '        result = await bridge.send_command_async("pcb.get_design_rules", {})\n'
        '        return result\n\n    @mcp.tool()\n    async def pcb_drc_rules',
        '''        if details:
            if not rule_name.strip() or not board_path.strip():
                return {"ok": False, "reason": "Detail reads require rule_name and board_path"}
            return await get_bridge().send_command_async(
                "pcb.get_design_rules",
                {"details": True, "rule_name": rule_name.strip(),
                 "board_path": board_path.strip()},
            )
        return await get_bridge().send_command_async("pcb.get_design_rules", {})

    @mcp.tool()
    async def pcb_drc_rules''',
    )
    updated = replace_once(
        updated,
        "        Every rule kind. ``rule_kind`` is a raw enum ordinal that differs",
        DETAILS_HELP + DETAILS_LIMITS + "\n"
        "        Every rule kind. ``rule_kind`` is a raw enum ordinal that differs",
    )
    return updated


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    bundle_path = args.package / "scripts" / "PCB.pas"
    server_path = args.package / "tools" / "pcb.py"
    readers = Path(__file__).with_name("read_matrices.pas.inc").read_text(encoding="utf-8")
    stamp = runpy.run_path(str(args.package / "script_stamps.py"))["stamp_source"]
    bridge = stamp(patch_bridge(bundle_path.read_text(encoding="utf-8-sig"), readers))
    server = patch_tool(server_path.read_text(encoding="utf-8-sig"))
    ast.parse(server)
    args.output.mkdir(parents=True, exist_ok=True)
    for name, source in {"PCB.pas": bridge, "pcb.py": server}.items():
        target = args.output / name
        target.write_text(source, encoding="utf-8", newline="\n")
        print(f"{target}: {sha256(target.read_bytes()).hexdigest()}")


if __name__ == "__main__":
    main()
