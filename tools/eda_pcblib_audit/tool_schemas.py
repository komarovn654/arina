# SPDX-License-Identifier: Apache-2.0
"""Dump MCP schemas through registration without launching the server."""

import asyncio
import json
from pathlib import Path
import sys

from eda_agent.server import mcp
from eda_agent.safety import refuse_command


async def main():
    tools = await mcp.list_tools()
    result = {
        "schemas": {tool.name: tool.inputSchema for tool in tools},
        "readonly": {
            command: refuse_command(command)
            for command in (
                "library.get_pcblib_audit_index", "library.get_pcblib_audit_geometry",
                "library.add_footprint_pad", "library.set_pad_geometry",
                "application.save_document",
            )
        },
    }
    Path(sys.argv[1]).write_text(json.dumps(result, indent=2), encoding="utf-8")


if __name__ == "__main__":
    asyncio.run(main())
