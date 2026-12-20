param (
    [Parameter(Mandatory)]
    [ValidateSet('C64', 'VIC20', 'C264', 'ZX81', 'ZXSpectrum', 'MSX')]
    [string] $Machine
)

$ErrorActionPreference = 'Stop'
$setups = Split-Path -Parent $PSScriptRoot
$source = Join-Path (Split-Path -Parent $setups) "emulators\${Machine}Programs"
$package = Join-Path $setups $Machine
$output = Join-Path $package 'Examples'
$manifest = Join-Path $package 'Examples.lst'

# Validate all inputs before changing the previously prepared examples.
$copies = @{}
foreach ($line in Get-Content -LiteralPath $manifest -Encoding UTF8) {
    if ($line -notmatch '^([^|]+)\|((?:ZX8[01]\\)?[A-Z0-9]+)$') {
        throw "Invalid entry in ${manifest}: $line"
    }
    $relative = $Matches[1]
    $folder = $Matches[2]
    if ($relative -match '(^[\\/]|:|(^|[\\/])\.\.([\\/]|$))') {
        throw "Invalid source path: $relative"
    }
    $file = Join-Path $source $relative
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing example: $file"
    }
    $target = Join-Path (Join-Path $output $folder) (Split-Path -Leaf $file)
    if ($copies.ContainsKey($target)) {
        throw "Duplicate example destination: $target"
    }
    $copies[$target] = $file
}
if (!$copies.Count) { throw "Empty manifest: $manifest" }

$count = $copies.Count
$readme = Join-Path $package 'ExamplesREADME.txt'
if (-not (Test-Path -LiteralPath $readme -PathType Leaf)) {
    throw "Missing example guide: $readme"
}
$copies[(Join-Path $output 'README.txt')] = $readme

# Never follow a junction or symbolic link while synchronizing generated files.
function Get-ExampleFiles ([string] $Directory) {
    foreach ($entry in Get-ChildItem -LiteralPath $Directory -Force) {
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Unexpected link: $($entry.FullName)"
        }
        if ($entry.PSIsContainer) { Get-ExampleFiles $entry.FullName }
        else { $entry }
    }
}

$previous = @()
if (Test-Path -LiteralPath $output) {
    if ((Get-Item -LiteralPath $output -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Unexpected link: $output"
    }
    $previous = @(Get-ExampleFiles $output)
}
foreach ($target in $copies.Keys) {
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $target))
    Copy-Item -LiteralPath $copies[$target] -Destination $target -Force
}
foreach ($file in $previous) {
    if (!$copies.ContainsKey($file.FullName)) {
        Remove-Item -LiteralPath $file.FullName -Force
    }
}
Write-Host "${Machine}: $count examples and README.txt prepared."
