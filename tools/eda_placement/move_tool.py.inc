    async def pcb_move_components(
        board_path: str, moves: list[dict[str, Any]], units: str, dry_run: bool = True,
    ) -> dict[str, Any]:
        """Validate or move existing components on the active PCB.

        Specify mil or mm for X/Y. An explicit rotation must be 0, 90,
        180 or 270 degrees. Omit rotation to preserve the existing angle.
        Each entry requires a designator and at least one of x, y, rotation.
        The whole request is validated before an edit. dry_run defaults to
        true. Writes are available only for the test board named at staging.
        """
        from ..placement_profile import move_parameters

        try:
            params = move_parameters(board_path, moves, units, dry_run)
        except ValueError as exc:
            return {"ok": False, "code": "INVALID_MOVE", "reason": str(exc)}
        return await get_bridge().send_command_async(
            "pcb.batch_move_components", params, timeout=90.0,
        )

