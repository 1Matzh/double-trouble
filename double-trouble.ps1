#requires -Version 7.0
# Double Trouble
# Copyright (c) 2026 1Matzh. All rights reserved.
# Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
# See LICENSE in the repository or the release package for the full terms.

param(
    [ValidateSet('Enable','Disable','Status')][string]$Action='Status',
    [string]$Runner=$env:VODKA_DIR
)
$ErrorActionPreference='Stop'
if (!$Runner) { throw 'Pass -Runner or set VODKA_DIR.' }
$runnerRoot=(Resolve-Path -LiteralPath $Runner).Path
$files=@(
    (Join-Path $runnerRoot 'scripts/double_trouble.luau'),
    (Join-Path $runnerRoot 'plugins/double_trouble_pose.asi')
)
if ($Action -ne 'Status' -and (Get-Process -Name vodka,game_scarlett_master -ErrorAction SilentlyContinue)) {
    throw 'Close the game before changing the mod state.'
}

$changes=@()
foreach ($path in $files) {
    $active=Test-Path -LiteralPath $path -PathType Leaf
    $disabled=Test-Path -LiteralPath "$path.off" -PathType Leaf
    if ($Action -eq 'Status') {
        $state=if($active -and $disabled){'Conflict'}elseif($active){'Enabled'}elseif($disabled){'Disabled'}else{'Missing'}
        [pscustomobject]@{File=$path;State=$state}
        continue
    }
    if ($active -eq $disabled) { throw "Expected either the enabled or disabled file for $path." }
    if ($active -eq ($Action -eq 'Enable')) { continue }
    $changes+=if($active){@{From=$path;To="$path.off"}}else{@{From="$path.off";To=$path}}
}
$applied=@()
try {
    foreach ($file in $changes) {
        Rename-Item -LiteralPath $file.From -NewName (Split-Path $file.To -Leaf)
        $applied+=$file
    }
} catch {
    foreach ($file in $applied) {
        Rename-Item -LiteralPath $file.To -NewName (Split-Path $file.From -Leaf)
    }
    throw
}
