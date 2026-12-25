"""Stage an isolated EDA Agent 0.8.6 placement profile without starting it."""

import argparse
import ast
from hashlib import sha256
import json
from pathlib import Path
import runpy
import shutil

from placement_profile import BRIDGE_READS, MOVE_COMMAND, PROFILE_TOOLS


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
ARINA_BOARD = ROOT / "project" / "MainBoard.PcbDoc"


def insert_once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise ValueError(f"Unexpected upstream anchor count for {anchor!r}")
    return text.replace(anchor, replacement)


def read(path):
    return path.read_text(encoding="utf-8-sig")


def patch_pcb(source, test_board):
    start = source.index("Function PCB_BatchMoveComponents(Params")
    stop = source.index("{..............................................................................}", start)
    if "Comp.MoveByXY" not in source[start:stop] or "Comp.Rotation := NewRot" not in source[start:stop]:
        raise ValueError("Unexpected legacy placement handler")
    handler = read(HERE / "move_bridge.pas.inc").replace("@TEST_BOARD@", test_board.replace("'", "''"))
    source = source[:start] + handler.rstrip() + "\n\n" + source[stop:]
    start = source.index("Function PCB_GetComponents(Params")
    stop = source.index("{..............................................................................}", start)
    original = source[start:stop]
    anchor = """            + '"source_designator":"'"""
    patched = insert_once(original, anchor, """            + JsonBool('locked', Not Comp.Moveable) + ','
""" + anchor)
    return source[:start] + patched + source[stop:]


def patch_status(source):
    reads = "\n        Or ".join(f"(Command = '{name}')" for name in sorted(BRIDGE_READS))
    guard = f"""Function PlacementProfileRead(Command : String) : Boolean;
Begin
    Result := {reads};
End;

"""
    anchor = """Function SettingRefusal(Command : String; Params : String; RequestId : String) : String;
Begin
    Result := '';
"""
    source = insert_once(source, anchor, guard + anchor + f"""    If Command = '{MOVE_COMMAND}' Then
    Begin
        If ExtractJsonValue(Params, 'bulk_count') <> '' Then
        Begin
            Result := BuildErrorResponse(RequestId, 'PLACEMENT_PROFILE', 'Use one validated placement packet');
            Exit;
        End;
        If ExtractJsonValue(Params, 'dry_run') = 'true' Then Exit;
    End
    Else If Not PlacementProfileRead(Command) Then
    Begin
        Result := BuildErrorResponse(RequestId, 'PLACEMENT_PROFILE', 'Command is outside this profile');
        Exit;
    End;
""")
    source = insert_once(source,
        "    SessionNote := SessionFocus(ExtractJsonValue(RequestContent, 'session_doc_path'));",
        f"""    SessionNote := '';
    If (Command <> '{MOVE_COMMAND}') And PlacementProfileRead(Command) Then
        SessionNote := SessionFocus(ExtractJsonValue(RequestContent, 'session_doc_path'));""")
    source = insert_once(source,
        "        EnsureOut := EnsureTarget(Command, Params, RequestId);",
        f"""        If (Command <> '{MOVE_COMMAND}') And PlacementProfileRead(Command) Then
            EnsureOut := EnsureTarget(Command, Params, RequestId);""")
    source = insert_once(source,
        "    Writes := ExtractJsonValue(RequestContent, 'writes') = '1';",
        f"""    Writes := ExtractJsonValue(RequestContent, 'writes') = '1';
    If (Command = '{MOVE_COMMAND}') And (ExtractJsonValue(Params, 'dry_run') = 'true') Then
        Writes := False;""")
    return insert_once(source,
        "        If Not CommandIsReadOnly(Command) Then InvalidateCompileCache(0);",
        f"""        If Not CommandIsReadOnly(Command)
            And Not ((Command = '{MOVE_COMMAND}') And (ExtractJsonValue(Params, 'dry_run') = 'true')) Then
            InvalidateCompileCache(0);""")


def patch_safety(source):
    anchor = '    if command_is_read_only(command):\n        return None\n    if _flag(READONLY_ENV):'
    return insert_once(source, anchor, '''    from .placement_profile import BRIDGE_READS, MOVE_COMMAND, allow_move

    if command == MOVE_COMMAND:
        if not allow_move(params):
            return "The placement packet is outside the isolated profile."
        if params.get("dry_run") is True:
            return None
        if _panel_read_only():
            return "Altium's bridge panel has edits set to read-only."
        return None
    if command not in BRIDGE_READS:
        return "The bridge command is outside the isolated placement profile."
''' + anchor)


def stage(package, bridge_pcb, output, test_board=None):
    package, output = package.resolve(strict=True), output.resolve()
    metadata = package.parent / "eda_agent-0.8.6.dist-info"
    if package.name != "eda_agent" or not metadata.is_dir():
        raise ValueError("Expected installed eda_agent 0.8.6")
    if output.exists() or package in output.parents or output in package.parents:
        raise ValueError("Output must be an unused directory outside the installed package")
    python = package.parents[2] / "Scripts" / "python.exe"
    if not python.is_file():
        raise ValueError("Expected the existing EDA Agent virtual environment interpreter")
    if test_board is not None:
        test_board = test_board.resolve(strict=True)
        if (not test_board.is_file() or test_board.suffix.lower() != ".pcbdoc"
                or test_board.is_relative_to(ROOT) or test_board.samefile(ARINA_BOARD)):
            raise ValueError("Write test requires a separate .PcbDoc outside the ARINA workspace")
    board = str(test_board or "")
    reader = read(bridge_pcb)
    if "Detail reads require rule_name and the full board_path" not in reader:
        raise ValueError("Use the deployed ARINA PCB.pas with detailed rule reads")
    stamp_module = runpy.run_path(str(package / "script_stamps.py"))
    stamp = stamp_module["stamp_source"]
    tool = read(package / "tools" / "pcb.py")
    start = tool.index("    async def pcb_move_components(")
    stop = tool.index("    @mcp.tool()", start)
    tool = tool[:start] + read(HERE / "move_tool.py.inc").rstrip() + "\n\n" + tool[stop:]
    bulk = read(package / "tools" / "bulk.py")
    bulk = insert_once(bulk, "NO_BULK = frozenset({\n", 'NO_BULK = frozenset({\n    "pcb_move_components",\n')
    server = insert_once(read(package / "server.py"),
        "        return await super().list_tools()",
        """        from .placement_profile import PROFILE_TOOLS
        return [tool for tool in await super().list_tools() if tool.name in PROFILE_TOOLS]""")
    server = insert_once(server,
        '        logger.info("Tool call: %s", name)',
        '''        from .placement_profile import PROFILE_TOOLS
        if name not in PROFILE_TOOLS:
            raise ValueError("Tool is outside the isolated placement profile")
        logger.info("Tool call: %s", name)''')
    server = insert_once(server,
        "        if lengths.inside():\n            plan = None\n        else:",
        """        if name == "pcb_move_components":
            # This tool validates its own explicit path and units.
            if (arguments or {}).keys() & {"target_document", "target_project", "length_units"}:
                raise ValueError("Use board_path and units for pcb_move_components")
            plan = None
        elif lengths.inside():
            plan = None
        else:""")
    patches = {
        "scripts/PCB.pas": stamp(patch_pcb(reader, board)),
        "scripts/StatusForm.pas": stamp(patch_status(read(package / "scripts" / "StatusForm.pas"))),
        "tools/pcb.py": tool, "tools/bulk.py": bulk, "server.py": server,
        "safety.py": patch_safety(read(package / "safety.py")),
        "placement_profile.py": insert_once(read(HERE / "placement_profile.py"),
            'TEST_BOARD = ""', f"TEST_BOARD = {board!r}"),
    }
    for unit in stamp_module["STAMPED_UNITS"]:
        name = f"scripts/{unit}.pas"
        if name not in patches:
            patches[name] = stamp(read(package / name))
    for name, source in patches.items():
        if name.endswith(".py"):
            ast.parse(source, filename=name)

    target = output / "eda_agent"
    shutil.copytree(package, target, ignore=shutil.ignore_patterns("__pycache__", "*.pyc"))
    shutil.copytree(metadata, output / metadata.name)
    for name, source in patches.items():
        (target / name).write_text(source, encoding="utf-8", newline="\n")

    launcher = output / "run-placement.py"
    launcher.write_text(
        "from eda_agent.server import main\n\nif __name__ == '__main__':\n    raise SystemExit(main())\n",
        encoding="utf-8",
    )
    config = (
        "[mcp_servers.eda_agent_placement]\n"
        f"command = {json.dumps(str(python))}\n"
        f"args = [{json.dumps(str(launcher))}]\n"
        "enabled = false\nstartup_timeout_sec = 30\ntool_timeout_sec = 120\n"
        f"enabled_tools = {json.dumps(PROFILE_TOOLS)}\n\n"
        "[mcp_servers.eda_agent_placement.env]\n"
        'EDA_AGENT_READONLY = "1"\nEDA_AGENT_UI_AUTOMATION = "0"\n'
        'EDA_AGENT_DISABLE_DASHBOARD = "1"\nEDA_AGENT_UPDATE_CHECK = "0"\n'
        f"EDA_AGENT_WORKSPACE = {json.dumps(str(output / 'ipc'))}\n"
    )
    (output / "codex-placement.toml").write_text(config, encoding="utf-8")
    manifest = {
        "base": "eda-agent 0.8.6",
        "test_board": board or None,
        "sha256": {name: sha256((target / name).read_bytes()).hexdigest() for name in patches},
    }
    (output / "placement-manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--bridge-pcb", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--test-board", type=Path)
    args = parser.parse_args()
    print(json.dumps(stage(args.package, args.bridge_pcb, args.output, args.test_board), indent=2))
