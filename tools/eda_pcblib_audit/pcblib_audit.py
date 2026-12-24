# SPDX-License-Identifier: Apache-2.0
"""MCP adapter for a single read-only PcbLib capture and immutable pages."""

import hashlib
import json
import ntpath
import time
import uuid


_MASK_LAYERS = {"topsolder", "bottomsolder", "toppaste", "bottompaste"}


def _failure(code, detail):
    return {"ok": False, "error": code, "detail": detail, "complete": False}


def _path_key(path):
    return ntpath.normcase(ntpath.normpath(path))


def _value(row, field):
    return row.get(field, {}).get("value")


class Snapshots:
    """Bounded per-server cache. Pages never read Altium a second time."""

    def __init__(self, clock=time.monotonic):
        self.clock = clock
        self.entries = {}

    def page(self, identity, token, offset, limit, captured=None):
        now = self.clock()
        self.entries = {key: val for key, val in self.entries.items() if val[0] > now}
        if captured is not None:
            while len(self.entries) >= 4:
                del self.entries[next(iter(self.entries))]
            raw = json.dumps(captured, sort_keys=True, ensure_ascii=False, allow_nan=False)
            digest = hashlib.sha256(raw.encode("utf-8")).hexdigest()
            token = uuid.uuid4().hex + ":" + digest
            self.entries[token] = (now + 180, identity, raw)
        if token not in self.entries or self.entries[token][1] != identity:
            return _failure("INVALID_SNAPSHOT", "Snapshot expired or belongs to a different request")
        data = json.loads(self.entries[token][2])
        rows = data.pop("rows")
        if offset > len(rows):
            return _failure("INVALID_OFFSET", "Offset exceeds the snapshot size")
        end = min(offset + limit, len(rows))
        return {
            **data,
            "snapshot": token,
            "page": {"offset": offset, "returned": end - offset, "total": len(rows),
                     "next_offset": end if end < len(rows) else None},
            "rows": rows[offset:end],
        }


def register_pcblib_audit(mcp, get_bridge):
    cache = Snapshots()

    async def read(action, library_path, footprint_name, offset, limit, snapshot):
        drive, _ = ntpath.splitdrive(library_path)
        if (not drive or not ntpath.isabs(library_path)
                or not library_path.lower().endswith(".pcblib")):
            return _failure("INVALID_PATH", "Use an absolute .PcbLib path")
        if offset < 0 or not 1 <= limit <= 100 or (offset and not snapshot):
            return _failure("INVALID_PAGE", "Use limit 1–100 and a snapshot for subsequent offsets")
        key = (action, _path_key(library_path), footprint_name)
        if snapshot:
            return cache.page(key, snapshot, offset, limit)

        payload = await get_bridge().send_command_async(
            "library." + action,
            {"library_path": ntpath.normpath(library_path), "footprint_name": footprint_name},
        )
        if not isinstance(payload, dict) or not isinstance(payload.get("rows"), list):
            return _failure("BRIDGE_READ_FAILED", payload)
        if _path_key(payload.get("library_path", "")) != key[1]:
            return _failure("DOCUMENT_MISMATCH", "Actual library path differs from the request")
        if payload.get("footprint_name") != footprint_name:
            return _failure("FOOTPRINT_MISMATCH", "Bridge returned a different footprint")
        rows = payload["rows"]
        if len(rows) != payload.get("count") or not isinstance(payload.get("skipped"), int):
            return _failure("INCOMPLETE_RESPONSE", "Missing or inconsistent bridge counters")
        unsupported = 0
        for index, row in enumerate(rows):
            row["ordinal"] = index
            kind = _value(row, "kind")
            unsupported += kind == "unsupported"
            layer = _value(row, "layer") or ""
            norm_layer = layer.lower().replace(" ", "").replace("_", "")
            if norm_layer in _MASK_LAYERS:
                row["explicit_mask_layer"] = norm_layer
            if kind == "region":
                row["geometry_scope"] = "outer_segments_only"
                row["inner_contours"] = {"status": "unavailable", "value": None,
                                         "reason": "P1"}
        payload["unsupported"] = unsupported
        payload["unreadable_fields"] = sum(
            isinstance(value, dict) and value.get("status") == "unavailable"
            for row in rows for value in row.values()
        )
        payload["complete"] = not (payload["skipped"] or unsupported or payload["unreadable_fields"])
        payload["document_state"] = {
            "modified_flag": payload.pop("modified_flag", None),
            "saved_confirmed": False,
            "reason": "Modified can miss unsaved PcbLib edits; this is a live editor capture",
        }
        payload["aperture_result"] = {
            "status": "unavailable", "value": None,
            "reason": "No verified API for combined apertures and target-board rules",
        }
        payload["schema_version"] = 1
        payload["ok"] = True
        return cache.page(key, "", offset, limit, payload)

    @mcp.tool()
    async def lib_list_pcblib(library_path: str = "", offset: int = 0,
                             limit: int = 50, snapshot: str = "") -> dict:
        """Discover open PCB libraries, or page the focused library's footprints."""
        if not library_path:
            if snapshot or offset:
                return _failure("INVALID_PAGE", "Specify a library path for paging")
            result = await get_bridge().send_command_async("application.get_open_documents")
            documents = result.get("documents") if isinstance(result, dict) else result
            if not isinstance(documents, list):
                return _failure("DISCOVERY_FAILED", "Bridge did not return a document list")
            return {
                "ok": True, "discovery_complete": False,
                "discovery_scope": "workspace documents reported by Altium",
                "documents": [
                    doc for doc in documents if doc.get("loaded") is True
                    and str(doc.get("file_path", "")).lower().endswith(".pcblib")
                ],
            }
        return await read("get_pcblib_audit_index", library_path, "", offset, limit, snapshot)

    @mcp.tool()
    async def lib_read_footprint_audit(library_path: str, footprint_name: str,
                                       offset: int = 0, limit: int = 50,
                                       snapshot: str = "") -> dict:
        """Read an exact footprint from the already active PcbLib, without editing."""
        if not footprint_name.strip():
            return _failure("MISSING_FOOTPRINT", "Specify the exact footprint name")
        return await read("get_pcblib_audit_geometry", library_path, footprint_name,
                          offset, limit, snapshot)
