"""Parameter validation for the isolated ARINA EDA Agent profile."""

from decimal import Decimal
import math
import os
from pathlib import PureWindowsPath


MOVE_COMMAND = "pcb.batch_move_components"
TEST_BOARD = ""  # Set by stage.py for the isolated build.
PROFILE_TOOLS = (
    "app_ping", "proj_list_documents", "proj_get_bom", "pcb_get_board_outline",
    "pcb_get_components", "pcb_get_component_pads", "pcb_get_copper", "pcb_get_layer_stackup",
    "pcb_get_net_classes", "pcb_get_design_rules", "pcb_find_dominant_rule",
    "pcb_get_clearance_violations", "pcb_get_trace_lengths", "pcb_get_xsignals",
    "lib_get_footprint_primitives", "lib_get_pad_geometry", "pcb_move_components",
)
BRIDGE_READS = frozenset({
    "application.ping", "application.get_unit_stamps",
    "project.get_documents", "project.get_bom", "project.get_variants",
    "pcb.get_board_outline", "pcb.get_components", "pcb.get_component_pads",
    "pcb.get_layout_model", "pcb.get_layer_stackup", "pcb.get_net_classes",
    "pcb.get_design_rules", "pcb.find_dominant_rule", "pcb.get_clearance_violations",
    "pcb.get_trace_lengths", "pcb.get_xsignals",
    "library.get_footprint_primitives", "library.get_pad_geometry",
})


def allow_move(params):
    """Only explicit dry runs or writes to the staged test board."""
    if not params or "bulk_count" in params:
        return False
    if params.get("dry_run") is True:
        return True
    return bool(TEST_BOARD and params.get("dry_run") is False
                and os.path.normcase(params.get("board_path", "")) == os.path.normcase(TEST_BOARD))


def encode_coord(value, name, scale, limit):
    if (type(value) not in (int, float) or (type(value) is float and not math.isfinite(value))
            or abs(value) > limit):
        raise ValueError(f"{name} must be a finite number in range")
    return str(int(round(Decimal(str(value)) * scale)))


def encode_rotation(value):
    if type(value) not in (int, float) or value not in (0, 90, 180, 270):
        raise ValueError("rotation must be 0, 90, 180 or 270 degrees")
    return str(int(value))


def move_parameters(board_path, moves, units, dry_run):
    path = PureWindowsPath(board_path)
    if (not path.is_absolute() or path.suffix.lower() != ".pcbdoc"
            or ".." in path.parts or any(ord(char) < 32 for char in board_path)):
        raise ValueError("board_path must be the full absolute path of the active .PcbDoc")
    if units not in ("mil", "mm") or type(dry_run) is not bool:
        raise ValueError("Specify units as mil or mm and a boolean dry_run")
    if not 1 <= len(moves) <= 64:
        raise ValueError("A request must contain 1 to 64 components")
    scale = Decimal(10_000) if units == "mil" else Decimal(10_000_000) / Decimal("25.4")
    coord_limit = Decimal(1_000_000_000) / scale
    operations = []
    seen = set()
    for item in moves:
        if not isinstance(item, dict) or item.keys() - {"designator", "x", "y", "rotation"}:
            raise ValueError("Move entries accept only designator, x, y, rotation")
        designator = item.get("designator")
        if (not isinstance(designator, str) or not designator or designator != designator.strip()
                or any(char in ",|" or ord(char) < 32 for char in designator)):
            raise ValueError("Each move requires an intact designator")
        key = designator.casefold()
        if key in seen:
            raise ValueError(f"Duplicate designator {designator}")
        seen.add(key)
        if not item.keys() & {"x", "y", "rotation"}:
            raise ValueError(f"{designator} must specify x, y or rotation")
        fields = [designator]
        for field in ("x", "y"):
            fields.append(encode_coord(item[field], field, scale, coord_limit) if field in item else "")
        fields.append(encode_rotation(item["rotation"]) if "rotation" in item else "")
        operations.append(",".join(fields))
    params = {"board_path": str(path), "moves": "|".join(operations),
              "units": units, "dry_run": dry_run}
    if not allow_move(params):
        raise ValueError("A real move is restricted to the staged test board")
    return params
