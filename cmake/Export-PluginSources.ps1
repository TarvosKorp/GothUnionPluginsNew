param(
    [Parameter(Mandatory = $true)][string]$Plugin,
    [Parameter(Mandatory = $true)][ValidateSet("G1", "G2A", "M2")][string]$Engine,
    [Parameter(Mandatory = $true)][string]$OutputDirectory
)
$ErrorActionPreference = "Stop"
$pluginDirectory = Join-Path $PSScriptRoot "../src/Plugins/$Plugin"
$pluginEntry = Join-Path $pluginDirectory "Plugin.ipp"
if (-not (Test-Path -LiteralPath $pluginEntry)) { throw "Plugin entry point not found: $pluginEntry" }

function Expand-PluginSource {
    param([Parameter(Mandatory = $true)][string]$Path, [string[]]$IncludeStack = @())
    $fullPath = [System.IO.Path]::GetFullPath($Path)
    if ($IncludeStack -contains $fullPath) { throw "Circular local include detected: $fullPath" }
    $relativePath = [System.IO.Path]::GetRelativePath((Get-Location).Path, $fullPath).Replace([char]92, [char]47)
    $content = Get-Content -LiteralPath $fullPath -Raw
    $pattern = '(?m)^[ \t]*#include[ \t]+"([^"]+)"[ \t]*$'
    $evaluator = [System.Text.RegularExpressions.MatchEvaluator]{
        param($match)
        $includeName = $match.Groups[1].Value
        $includePath = Join-Path (Split-Path -Parent $fullPath) $includeName
        if (Test-Path -LiteralPath $includePath) {
            $expanded = Expand-PluginSource -Path $includePath -IncludeStack ($IncludeStack + $fullPath)
            return ([Environment]::NewLine + "// ---- BEGIN $includeName ----" + [Environment]::NewLine + $expanded + [Environment]::NewLine + "// ---- END $includeName ----" + [Environment]::NewLine)
        }
        return $match.Value
    }
    $expandedContent = [System.Text.RegularExpressions.Regex]::Replace($content, $pattern, $evaluator)
    return ("// ---- SOURCE: $relativePath ----" + [Environment]::NewLine + "#line 1 `"$relativePath`"" + [Environment]::NewLine + $expandedContent + [Environment]::NewLine)
}

$expandedPlugin = Expand-PluginSource -Path $pluginEntry
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$targets = if ($Engine -eq "M2") { @("G1", "G2A") } else { @($Engine) }
foreach ($targetEngine in $targets) {
    if ($targetEngine -eq "G1") {
        $namespace = "Gothic_I_Classic"; $engineConstant = "Engine_G1"; $activeMacro = "ENGINE_G1_ACTIVE"
    } else {
        $namespace = "Gothic_II_Addon"; $engineConstant = "Engine_G2A"; $activeMacro = "ENGINE_G2A_ACTIVE"
    }
    $source = @"
#include <Union/Hook.h>
#include <ZenGin/zGothicAPI.h>
#define GOTHIC_NAMESPACE $namespace
#define ENGINE $engineConstant
#define $activeMacro
HOOKSPACE($namespace, GetGameVersion() == ENGINE);
$expandedPlugin
#undef $activeMacro
#undef ENGINE
#undef GOTHIC_NAMESPACE
HOOKSPACE(Global, true);
"@
    $outputPath = Join-Path $OutputDirectory ($Plugin + "_" + $targetEngine + ".cpp")
    [System.IO.File]::WriteAllText($outputPath, $source, [System.Text.UTF8Encoding]::new($false))
    Write-Host "Exported $outputPath"
}
