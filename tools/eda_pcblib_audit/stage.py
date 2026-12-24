# SPDX-License-Identifier: Apache-2.0
"""Build an isolated EDA Agent 0.8.6 source overlay. Does not launch Altium."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil


HERE = Path(__file__).resolve().parent
VERSION = "0.8.6"
DISPATCH = "Function HandleLibraryCommand(Action : String; Params : String; RequestId : String) : String;"


def insert_once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise ValueError(f"Unexpected upstream anchor count: {anchor}")
    return text.replace(anchor, replacement)


def bridge_source(upstream, extension):
    dispatcher = DISPATCH + "\nVar"
    text = insert_once(upstream, dispatcher, extension + "\n\n" + dispatcher)
    dispatch_start = text.index(dispatcher)
    body = text[dispatch_start:]
    first = "\nBegin\n"
    index = body.index(first) + len(first)
    routes = """    If Action = 'get_pcblib_audit_index' Then
    Begin
        Result := AuditReadPcbLib(Params, RequestId, False);
        Exit;
    End;
    If Action = 'get_pcblib_audit_geometry' Then
    Begin
        Result := AuditReadPcbLib(Params, RequestId, True);
        Exit;
    End;

"""
    return text[:dispatch_start] + body[:index] + routes + body[index:]


def stage(source, destination):
    source, destination = source.resolve(), destination.resolve()
    if destination.exists() or source in destination.parents:
        raise ValueError("Use a new destination outside the installed package")
    metadata = source.parent / f"eda_agent-{VERSION}.dist-info"
    if not metadata.is_dir() or source.name != "eda_agent":
        raise ValueError(f"Expected installed eda_agent {VERSION} package")
    script = source / "scripts" / "Library.pas"
    library = source / "tools" / "library.py"
    bulk = source / "tools" / "bulk.py"
    # Validate all patch locations before writing the candidate.
    patched_script = bridge_source(
        script.read_text(encoding="utf-8-sig"), (HERE / "audit_bridge.pas.inc").read_text(encoding="utf-8")
    )
    signature = "def register_library_tools(mcp):\n"
    patched_library = insert_once(
        library.read_text(encoding="utf-8-sig"), signature,
        signature + "    from .pcblib_audit import register_pcblib_audit\n"
        + "    register_pcblib_audit(mcp, get_bridge)\n\n",
    )
    patched_bulk = insert_once(
        bulk.read_text(encoding="utf-8-sig"), "NO_BULK = frozenset({\n",
        'NO_BULK = frozenset({\n    "lib_list_pcblib", "lib_read_footprint_audit",\n',
    )
    target = destination / "eda_agent"
    shutil.copytree(source, target, ignore=shutil.ignore_patterns("__pycache__", "*.pyc"))
    shutil.copytree(metadata, destination / metadata.name)
    (target / "scripts" / "Library.pas").write_text(patched_script, encoding="utf-8")
    (target / "tools" / "library.py").write_text(patched_library, encoding="utf-8")
    (target / "tools" / "bulk.py").write_text(patched_bulk, encoding="utf-8")
    shutil.copyfile(HERE / "pcblib_audit.py", target / "tools" / "pcblib_audit.py")
    files = [target / "scripts" / "Library.pas", target / "tools" / "library.py",
             target / "tools" / "bulk.py", target / "tools" / "pcblib_audit.py"]
    manifest = {
        "base_version": VERSION,
        "overlay_version": "0.8.6+arina.audit1",
        "modified_upstream_files": ["scripts/Library.pas", "tools/library.py", "tools/bulk.py"],
        "sha256": {file.relative_to(destination).as_posix(): hashlib.sha256(file.read_bytes()).hexdigest()
                   for file in files},
    }
    (destination / "audit-manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    print(json.dumps(stage(args.source, args.destination), indent=2))
