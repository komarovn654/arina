$ErrorActionPreference = 'Stop'

$candidate = Join-Path ([IO.Path]::GetTempPath()) 'arina-eda-audit-2f674da2d99e47c1a2e51c417dc1bd48'
if (-not (Test-Path -LiteralPath (Join-Path $candidate 'audit-manifest.json'))) {
    throw "Candidate package was not found: $candidate"
}

$auditTools = @(
    'app_ping', 'proj_list_documents', 'proj_get_bom',
    'pcb_get_board_outline', 'pcb_get_components', 'pcb_get_component_pads',
    'pcb_get_copper', 'pcb_get_layer_stackup', 'pcb_get_net_classes',
    'pcb_get_design_rules', 'pcb_find_dominant_rule',
    'pcb_get_clearance_violations', 'pcb_get_trace_lengths', 'pcb_get_xsignals',
    'lib_list_pcblib', 'lib_read_footprint_audit'
)
$allowlist = '[' + (($auditTools | ForEach-Object { "'$_'" }) -join ', ') + ']'
$codexCommand = (Get-Command codex.exe -ErrorAction Stop).Source

Push-Location (Resolve-Path (Join-Path $PSScriptRoot '..\..'))
try {
    & $codexCommand -c "mcp_servers.eda_agent.env.PYTHONPATH='$candidate'" `
        -c "mcp_servers.eda_agent.enabled_tools=$allowlist"
} finally {
    Pop-Location
}
