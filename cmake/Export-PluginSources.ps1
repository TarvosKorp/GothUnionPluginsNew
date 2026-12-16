param(
    [Parameter(Mandatory = $true)]
    [string]$Plugin,

    [Parameter(Mandatory = $true)]
    [ValidateSet("G1", "G2A", "M2")]
    [string]$Engine,

    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory
)

$ErrorActionPreference = "Stop"
$pluginDirectory = Join-Path $PSScriptRoot "../src/Plugins/$Plugin"
$pluginEntry = Join-Path $pluginDirectory "Plugin.ipp"

if (-not (Test-Path -LiteralPath $pluginEntry)) {
    throw "Plugin entry point not found: $pluginEntry"
}

# Expand local plugin includes recursively. Framework/system headers stay as includes.
function Expand-PluginSource {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,
        [string[]]$IncludeStack = @()
    )

    $fullPath = [System.IO.Path]::GetFullPath($Path)
    if ($IncludeStack -contains $fullPath) {
        throw "Circular local include detected: $fullPath"
    }

    $lines = [System.IO.File]::ReadAllLines($fullPath)
    $result = [System.Collections.Generic.List[string]]::new()

    foreach ($line in $lines) {
        if ($line -match '^\s*#include\s+"([^"]+)"\s*$') {
            $includeName = $Matches[1]
            $includePath = Join-Path (Split-Path -Parent $fullPath) $includeName

            if (Test-Path -LiteralPath $includePath -PathType Leaf) {
                $result.Add("")
                $result.Add("// ============================================================================")
                $result.Add("// BEGIN LOCAL MODULE: $includeName")
                $result.Add("// ============================================================================")
                $expanded = Expand-PluginSource -Path $includePath -IncludeStack ($IncludeStack + $fullPath)
                foreach ($expandedLine in ($expanded -split "\n")) {
                    $result.Add($expandedLine.TrimEnd([char]13))
                }
                $result.Add("// ============================================================================")
                $result.Add("// END LOCAL MODULE: $includeName")
                $result.Add("// ============================================================================")
                $result.Add("")
                continue
            }
        }

        $result.Add($line)
    }

    return ($result -join [Environment]::NewLine)
}

$expandedPlugin = Expand-PluginSource -Path $pluginEntry
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null

$targets = if ($Engine -eq "M2") { @("G1", "G2A") } else { @($Engine) }

foreach ($targetEngine in $targets) {
    if ($targetEngine -eq "G1") {
        $namespace = "Gothic_I_Classic"
        $engineConstant = "Engine_G1"
        $activeMacro = "ENGINE_G1_ACTIVE"
        $engineMacro = "__G1"
    }
    else {
        $namespace = "Gothic_II_Addon"
        $engineConstant = "Engine_G2A"
        $activeMacro = "ENGINE_G2A_ACTIVE"
        $engineMacro = "__G2A"
    }

    # Keep the wrapper synchronized with src/IppFileTemplate.in.
    $source = @"
#include <Union/Hook.h>
#include <ZenGin/zGothicAPI.h>

#ifdef $engineMacro
#define GOTHIC_NAMESPACE $namespace
#define ENGINE $engineConstant
#define $activeMacro
HOOKSPACE($namespace, GetGameVersion() == ENGINE);

$expandedPlugin

#undef $activeMacro
#undef ENGINE
#undef GOTHIC_NAMESPACE
#endif

HOOKSPACE(Global, true);
"@

    $outputPath = Join-Path $OutputDirectory ($Plugin + "_" + $targetEngine + ".cpp")
    [System.IO.File]::WriteAllText(
        $outputPath,
        $source,
        [System.Text.UTF8Encoding]::new($false)
    )
    Write-Host "Exported $outputPath"
}
