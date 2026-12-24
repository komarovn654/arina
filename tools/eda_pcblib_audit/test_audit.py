# SPDX-License-Identifier: Apache-2.0
"""Offline contract checks. Altium and the bridge are not started."""

import unittest

from pcblib_audit import Snapshots, register_pcblib_audit
from stage import bridge_source


class ToolRegistry:
    def __init__(self):
        self.tools = {}

    def tool(self):
        def remember(func):
            self.tools[func.__name__] = func
            return func
        return remember


class FakeBridge:
    calls = 0

    async def send_command_async(self, command, arguments):
        self.calls += 1
        return {
            **arguments, "count": 2, "skipped": 0, "rows": [
                {"kind": {"status": "read", "value": "pad"},
                 "hole": {"status": "read", "value": 0},
                 "plated": {"status": "read", "value": False}},
                {"kind": {"status": "read", "value": "region"},
                 "layer": {"status": "read", "value": "Top Paste"},
                 "outer_segments": {"status": "unavailable", "value": None}},
            ],
        }


class AuditTools(unittest.IsolatedAsyncioTestCase):
    def setUp(self):
        registry = ToolRegistry()
        self.bridge = FakeBridge()
        register_pcblib_audit(registry, lambda: self.bridge)
        self.audit = registry.tools["lib_read_footprint_audit"]
        self.path = r"C:\audit\lib.PcbLib"

    async def test_pages_are_one_capture(self):
        first = await self.audit(self.path, "PCM3168A", limit=1)
        second = await self.audit(self.path, "PCM3168A", offset=1, snapshot=first["snapshot"])
        self.assertEqual(self.bridge.calls, 1)
        self.assertEqual(first["snapshot"], second["snapshot"])
        self.assertEqual(first["rows"][0]["hole"]["value"], 0)
        self.assertIs(first["rows"][0]["plated"]["value"], False)
        self.assertEqual(second["rows"][0]["explicit_mask_layer"], "toppaste")
        self.assertIsNone(second["rows"][0]["outer_segments"]["value"])
        self.assertFalse(second["complete"])

    async def test_snapshot_cannot_be_reused_for_another_library_or_footprint(self):
        first = await self.audit(self.path, "PCM3168A")
        other = await self.audit(self.path, "LM74800", snapshot=first["snapshot"])
        self.assertEqual(other["error"], "INVALID_SNAPSHOT")
        self.assertEqual(self.bridge.calls, 1)

    async def test_invalid_page_and_relative_path_never_touch_bridge(self):
        for result in (await self.audit("lib.PcbLib", "PCM3168A"),
                       await self.audit(self.path, "PCM3168A", offset=1),
                       await self.audit(self.path, " ")):
            self.assertFalse(result["ok"])
        self.assertEqual(self.bridge.calls, 0)

    async def test_expiry(self):
        now = [0]
        store = Snapshots(lambda: now[0])
        first = store.page("id", "", 0, 1, {"rows": [1]})
        now[0] = 181
        self.assertEqual(store.page("id", first["snapshot"], 0, 1)["error"], "INVALID_SNAPSHOT")


class BuildOverlay(unittest.TestCase):
    def test_strict_dispatch_precedes_legacy_side_effects(self):
        source = (
            "Function HandleLibraryCommand(Action : String; Params : String; RequestId : String) : String;\n"
            "Var\n  N : Integer;\nBegin\n  RunLegacy;\nEnd;\n"
        )
        patched = bridge_source(source, "{ strict code }")
        self.assertLess(patched.index("get_pcblib_audit_geometry"), patched.index("RunLegacy"))
        self.assertEqual(patched.count("RunLegacy"), 1)


if __name__ == "__main__":
    unittest.main()
