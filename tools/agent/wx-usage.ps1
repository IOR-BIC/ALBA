# Reports where wxWidgets is used in the ALBA sources, to track the work of
# confining wx to the albaGui project.
# Without parameters: for each top-level module, the number of source files,
# of files that use wx, of wx includes and of wx symbols, and the most used
# wx symbols outside Gui.
# -Module <name>[,<name>]: list, for the given modules, every file with its
#   wx symbols.
# -Csv <path>: also write one row per file and symbol to a CSV file.
# -Check: fail (exit code 1) if a module listed in wx-clean-modules.txt uses
#   wx, printing the offending lines.
# Only the git-tracked C/C++ sources outside Libs/ are considered; comments
# are ignored.
param(
    [string[]]$Module,
    [string]$Csv,
    [int]$Top = 40,
    [switch]$Check
)

. "$PSScriptRoot\common.ps1"

# With -File, "-Module A,B" arrives as one string
$Module = @($Module | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })

$srcExt = @('.h', '.hpp', '.hxx', '.txx', '.inl', '.c', '.cpp', '.cxx')
# wx symbols, and the wx translation macro _()
$symbolRegex = [regex]'\bwx[A-Z_][A-Za-z0-9_]*|(?<![\w.>:])_\((?=\s*["\w])'
$includeRegex = [regex]'^\s*#\s*include\s*[<"]wx/'

# Removes the comments of a source, keeping the line structure.
function Remove-Comments([string]$text) {
    $text = [regex]::Replace($text, '/\*.*?\*/', { param($m) $m.Value -replace '[^\n]', '' }, 'Singleline')
    return [regex]::Replace($text, '//[^\n]*', '')
}

$cleanFile = Join-Path $PSScriptRoot 'wx-clean-modules.txt'
$cleanModules = @()
if (Test-Path $cleanFile)
    { $cleanModules = @(Get-Content $cleanFile | ForEach-Object { ($_ -replace '#.*', '').Trim() } | Where-Object { $_ }) }

$files = @{}     # module -> number of source files
$usage = @{}     # module -> list of per-file records
$rows = New-Object System.Collections.Generic.List[object]
$violations = New-Object System.Collections.Generic.List[string]

foreach ($rel in (& git -C $SrcDir ls-files)) {
    if ($rel.StartsWith('Libs/') -or $srcExt -notcontains [IO.Path]::GetExtension($rel).ToLower())
        { continue }
    $mod = if ($rel.Contains('/')) { $rel.Substring(0, $rel.IndexOf('/')) } else { '.' }
    $files[$mod] = 1 + $files[$mod]
    $lines = (Remove-Comments ([IO.File]::ReadAllText((Join-Path $SrcDir $rel)))) -split "`n"
    $includes = 0
    $symbols = @{}
    for ($i = 0; $i -lt $lines.Count; $i++) {
        $found = $false
        if ($includeRegex.IsMatch($lines[$i]))
            { $includes++; $found = $true }
        foreach ($m in $symbolRegex.Matches($lines[$i]))
            { $symbols[$m.Value] = 1 + $symbols[$m.Value]; $found = $true }
        if ($found -and $Check -and $cleanModules -contains $mod)
            { $violations.Add("${rel}:$($i + 1): $($lines[$i].Trim())") }
    }
    if ($includes -eq 0 -and $symbols.Count -eq 0)
        { continue }
    if (-not $usage.ContainsKey($mod))
        { $usage[$mod] = New-Object System.Collections.Generic.List[object] }
    $usage[$mod].Add([pscustomobject]@{ File = $rel; Includes = $includes; Symbols = $symbols })
    foreach ($s in $symbols.Keys)
        { $rows.Add([pscustomobject]@{ Module = $mod; File = $rel; Symbol = $s; Count = $symbols[$s] }) }
}

if ($Check) {
    if ($cleanModules.Count -eq 0)
        { Write-Host "No module is listed in $cleanFile." }
    if ($violations.Count -gt 0) {
        Write-Host "wx is used in modules declared clean ($($cleanModules -join ', ')):"
        $violations | ForEach-Object { Write-Host "  $_" }
        exit 1
    }
    Write-Host "OK: no wx use in the clean modules ($($cleanModules -join ', '))."
    exit 0
}

if ($Module) {
    foreach ($mod in $Module) {
        Write-Host "== $mod"
        foreach ($f in ($usage[$mod] | Sort-Object File)) {
            $list = ($f.Symbols.GetEnumerator() | Sort-Object Value -Descending | ForEach-Object { "$($_.Key) x$($_.Value)" }) -join ', '
            Write-Host "$($f.File) [includes $($f.Includes)] $list"
        }
    }
} else {
    $summary = foreach ($mod in ($files.Keys | Sort-Object)) {
        $list = $usage[$mod]
        [pscustomobject]@{
            Module = $mod
            Files = $files[$mod]
            WxFiles = if ($list) { $list.Count } else { 0 }
            Includes = if ($list) { ($list | Measure-Object Includes -Sum).Sum } else { 0 }
            Symbols = if ($list) { ($list | ForEach-Object { ($_.Symbols.Values | Measure-Object -Sum).Sum } | Measure-Object -Sum).Sum } else { 0 }
            Clean = $cleanModules -contains $mod
        }
    }
    $summary | Format-Table -AutoSize | Out-String -Width 200 | Write-Host
    Write-Host "Most used wx symbols outside Gui:"
    $rows | Where-Object Module -ne 'Gui' | Group-Object Symbol | ForEach-Object { [pscustomobject]@{ Symbol = $_.Name; Count = ($_.Group | Measure-Object Count -Sum).Sum; Files = $_.Count } } |
        Sort-Object Count -Descending | Select-Object -First $Top | Format-Table -AutoSize | Out-String -Width 200 | Write-Host
}

if ($Csv) {
    $rows | Export-Csv -Path $Csv -NoTypeInformation -Encoding UTF8
    Write-Host "CSV written to $Csv"
}
