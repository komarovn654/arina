"""Offline tests. Point PYTHONPATH at the staged copy of eda_agent."""

import ast
import asyncio
import os
from pathlib import Path
import unittest
from unittest.mock import AsyncMock, patch

from mcp.server.fastmcp import FastMCP
from eda_agent import placement_profile, safety
from eda_agent.tools import pcb


BOARD = r"C:\Lab\Placement.PcbDoc"
WORKING = r"C:\Altium\ARINA-Main_board_rev.1.0\project\MainBoard.PcbDoc"
MOVES = [{"designator": "C75", "x": 25.4, "y": -2.54, "rotation": 90}]


class PlacementTests(unittest.TestCase):
    def test_explicit_units_and_wire_quantization(self):
        mil = placement_profile.move_parameters(BOARD, MOVES, "mil", True)
        mm = placement_profile.move_parameters(BOARD, MOVES, "mm", True)
        self.assertEqual(mil["moves"], "C75,254000,-25400,90")
        self.assertEqual(mm["moves"], "C75,10000000,-1000000,90")
        self.assertEqual(mm["units"], "mm")

    def test_invalid_inputs_never_form_a_bridge_packet(self):
        for moves in (
            [], [{"designator": "C75"}], [{"designator": "C75", "locked": False}],
            [{"designator": "C75", "x": True}], [{"designator": "C75", "x": float("nan")}],
            [{"designator": "C75", "y": 2**1000}], [{"designator": "C75", "rotation": 360}],
            [{"designator": "C75", "rotation": -1}], [{"designator": "C75", "rotation": 359.9999999}],
            [{"designator": "C75", "rotation": 0.000002}], [{"designator": "C75", "rotation": 45}],
            [{"designator": "C75", "rotation": False}], [{"designator": "C75", "rotation": "90"}],
            [MOVES[0], {"designator": "C76", "rotation": 0.000002}],
            [{"designator": "C75|R1", "x": 0}],
            [{"designator": "C75", "x": 0}, {"designator": "c75", "y": 0}],
        ):
            with self.subTest(moves=moves), self.assertRaises(ValueError):
                placement_profile.move_parameters(BOARD, moves, "mil", True)

    def test_allowed_turns_and_omission(self):
        for angle in (0, 90, 180, 270.0):
            with self.subTest(angle=angle):
                result = placement_profile.move_parameters(
                    BOARD, [{"designator": "C75", "rotation": angle}], "mil", True)
                self.assertEqual(result["moves"], f"C75,,,{int(angle)}")
        result = placement_profile.move_parameters(
            BOARD, [{"designator": "C75", "x": 0, "y": -100000}], "mil", True)
        self.assertEqual(result["moves"], "C75,0,-1000000000,")

    def test_path_and_units(self):
        for path, units in (("MainBoard.PcbDoc", "mm"), (r"C:\..\Lab.PcbDoc", "mil"),
                            (r"C:\Lab.SchDoc", "mil"), (BOARD, "in")):
            with self.subTest(path=path, units=units), self.assertRaises(ValueError):
                placement_profile.move_parameters(path, MOVES, units, True)

    def test_guard_does_not_open_other_write_routes(self):
        command = placement_profile.MOVE_COMMAND
        with patch.dict(os.environ, {"EDA_AGENT_READONLY": "1"}), \
                patch.object(placement_profile, "TEST_BOARD", BOARD), \
                patch.object(safety, "_panel", return_value=False), \
                patch.object(safety, "_panel_read_only", return_value=False):
            self.assertIsNone(safety.refuse_command(command, {"board_path": BOARD, "dry_run": False}))
            self.assertIsNone(safety.refuse_command(command, {"board_path": WORKING, "dry_run": True}))
            self.assertIsNotNone(safety.refuse_command(command, {"board_path": WORKING, "dry_run": False}))
            self.assertIsNotNone(safety.refuse_command(command, {"dry_run": True, "bulk_count": 1}))
            self.assertIsNotNone(safety.refuse_command(command, {"board_path": BOARD, "dry_run": "true"}))
            for other in ("pcb.move_component", "pcb.set_locked", "pcb.run_drc", "pcb.place_tracks",
                          "application.save", "application.ui", "project.execute_eco", "pcb.get_unknown"):
                with self.subTest(other=other):
                    self.assertIsNotNone(safety.refuse_command(other, {}))
            for read_command in placement_profile.BRIDGE_READS:
                with self.subTest(read_command=read_command):
                    self.assertIsNone(safety.refuse_command(read_command, {}))

    def test_altium_panel_readonly_still_vetoes_write(self):
        with patch.object(placement_profile, "TEST_BOARD", BOARD), \
                patch.object(safety, "_panel_read_only", return_value=True):
            self.assertIsNotNone(safety.refuse_command(placement_profile.MOVE_COMMAND,
                                                       {"board_path": BOARD, "dry_run": False}))
            self.assertIsNone(safety.refuse_command(placement_profile.MOVE_COMMAND,
                                                    {"board_path": BOARD, "dry_run": True}))

    def test_mcp_schema_and_simulated_dry_run(self):
        mcp = FastMCP("offline-placement-test")
        pcb.register_pcb_tools(mcp)
        schema = {item.name: item.inputSchema for item in asyncio.run(mcp.list_tools())}
        move_schema = schema["pcb_move_components"]
        self.assertEqual(set(move_schema["required"]), {"board_path", "moves", "units"})
        self.assertIs(move_schema["properties"]["dry_run"]["default"], True)
        self.assertEqual(schema["pcb_get_components"]["properties"]["body_heights"]["default"], "max")

        fake = AsyncMock()
        fake.send_command_async.return_value = {"dry_run": True, "ok": True}
        with patch.object(pcb, "get_bridge", return_value=fake):
            asyncio.run(mcp.call_tool("pcb_move_components",
                                      {"board_path": BOARD, "moves": MOVES, "units": "mm"}))
            fake.send_command_async.assert_awaited_once()
            command, data = fake.send_command_async.await_args.args
            self.assertEqual(command, placement_profile.MOVE_COMMAND)
            self.assertIs(data["dry_run"], True)
            fake.reset_mock()
            asyncio.run(mcp.call_tool("pcb_move_components",
                {"board_path": BOARD, "moves": [MOVES[0], {"designator": "C76", "rotation": 45}],
                 "units": "mil", "dry_run": False}))
            fake.send_command_async.assert_not_awaited()

    def test_server_filters_listing_and_rejects_direct_calls(self):
        from eda_agent import server

        mcp = server._CompactFastMCP("offline-profile")
        for name in (*placement_profile.PROFILE_TOOLS, "pcb_run_drc", "app_ui"):
            mcp.add_tool(lambda: {"ok": True}, name=name)
        with patch.object(server, "_tools_ready", new_callable=AsyncMock):
            names = {item.name for item in asyncio.run(mcp.list_tools())}
            self.assertEqual(names, set(placement_profile.PROFILE_TOOLS))
            with self.assertRaisesRegex(ValueError, "outside the isolated"):
                asyncio.run(mcp.call_tool("pcb_run_drc", {}))
            with self.assertRaisesRegex(ValueError, "Use board_path and units"):
                asyncio.run(mcp.call_tool("pcb_move_components", {"target_document": BOARD}))

    def test_allowed_tools_have_their_direct_ipc_routes(self):
        routes = set(placement_profile.BRIDGE_READS) | {placement_profile.MOVE_COMMAND}
        tools = Path(pcb.__file__).resolve().parent
        for module in ("application", "project", "pcb", "library"):
            tree = ast.parse((tools / f"{module}.py").read_text(encoding="utf-8-sig"))
            for fn in ast.walk(tree):
                if not isinstance(fn, ast.AsyncFunctionDef) or fn.name not in placement_profile.PROFILE_TOOLS:
                    continue
                for node in ast.walk(fn):
                    if (isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute)
                            and node.func.attr in {"send_command", "send_command_async"}
                            and node.args and isinstance(node.args[0], ast.Constant)):
                        self.assertIn(node.args[0].value, routes, fn.name)

    def test_staged_bridge_guards_and_order(self):
        scripts = Path(pcb.__file__).resolve().parents[1] / "scripts"
        implementation = (scripts / "PCB.pas").read_text(encoding="utf-8-sig")
        status = (scripts / "StatusForm.pas").read_text(encoding="utf-8-sig")
        handler = implementation.split("Function PCB_BatchMoveComponents", 1)[1].split(
            "{..............................................................................}", 1)[0]
        self.assertIn("JsonBool('locked', Not Comp.Moveable)", implementation)
        for check in ("CurrentFocusedDocPath", "Component missing or ambiguous",
                      "Not Comp.Moveable", "If (Not Dry) And NeedsEdit", "VALIDATION_FAILED",
                      "PlacementReadCoord(XText, X)", "PlacementReadCoord(YText, Y)",
                      "PlacementReadTurn(AText, Angle)",
                      "PlacementAppendState(Plan, OriginalX, OriginalY, OriginalAngle)",
                      "PlacementAppendState(Plan, X, Y, Angle)"):
            self.assertLess(handler.index(check), handler.index("PcbBeginEdit"))
        self.assertIn("For I := Attempted Downto 0", handler)
        self.assertIn("If RestoreVerified Then Rollback := 'verified'", handler)
        self.assertNotIn("SaveDocument", handler)
        self.assertIn("Else If Not PlacementProfileRead(Command) Then", status)
        for read_command in placement_profile.BRIDGE_READS:
            self.assertIn(f"(Command = '{read_command}')", status)

    def test_numeric_plan_and_rollback_use_strict_readback(self):
        source = (Path(pcb.__file__).resolve().parents[1] / "scripts" / "PCB.pas").read_text(
            encoding="utf-8-sig")
        bridge = source.split("Function PlacementReadCoord", 1)[1].split(
            "{..............................................................................}", 1)[0]
        turns = bridge.split("Function PlacementReadTurn", 1)[1].split("Function PlacementAngleEqual", 1)[0]
        self.assertEqual([line.split("'")[1] for line in turns.splitlines() if "Value :=" in line],
                         ["0", "90", "180", "270"])
        self.assertNotIn("StrToFloatDef", bridge)
        self.assertNotIn("StrToIntDef", bridge)
        self.assertNotIn("1.0e30", bridge)
        self.assertIn("RoundTrip := StrToFloat(SA)", bridge)
        self.assertIn("Angle := OriginalAngle", bridge)
        self.assertIn("StrToFloat(Plan[K+2])) Then RestoreCompleted := False", bridge)


if __name__ == "__main__":
    unittest.main()
