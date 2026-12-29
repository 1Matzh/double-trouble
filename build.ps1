#requires -Version 7.0
# Double Trouble
# Copyright (c) 2026 1Matzh. All rights reserved.
# Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
# See LICENSE in the repository or the release package for the full terms.

param([string]$Runner=$env:VODKA_DIR)
$ErrorActionPreference='Stop'
$releaseVersion='0.1.0'
if (!$Runner) { throw 'Pass -Runner or set VODKA_DIR.' }
$profile=Join-Path (Resolve-Path -LiteralPath $Runner).Path 'profiles/natives.1.0.2.1.json'
Push-Location $PSScriptRoot
try {
    $releaseNotesPath="docs/releases/$releaseVersion.md"
    $releaseNotes=Get-Content -LiteralPath $releaseNotesPath -Raw
    if ($releaseNotes -notmatch '(?m)^## Requirements\s*$' -or $releaseNotes -notmatch "(?m)^## What's new\s*$") {
        throw "Add Requirements and What's new sections to $releaseNotesPath."
    }
    $scriptFile='scripts/double_trouble.luau'
    $variantFile='scripts/lib/shortarm_variants.luau'
    & .dev/bin/luau-compile.exe --null $scriptFile $variantFile
    if ($LASTEXITCODE) { throw 'Luau compilation failed.' }
    python .dev/VISE-HEAD/scripts/validate-luau-scripts.py --strict --natives $profile $scriptFile
    if ($LASTEXITCODE) { throw 'VISE native validation failed.' }
    $test=Get-Content tests/vise_test.luau -Raw
    $test.Replace('-- VARIANTS --',(Get-Content $variantFile -Raw)).
        Replace('-- SCRIPT --',(Get-Content $scriptFile -Raw)) | Set-Content .dev/vise_test.luau -Encoding utf8NoBOM
    & .dev/bin/luau.exe .dev/vise_test.luau
    if ($LASTEXITCODE) { throw 'VISE mock tests failed.' }
    & .dev/bin/luau-compile.exe --null tools/measure_shortarm_grips.luau
    if ($LASTEXITCODE) { throw 'Grip calibration script compilation failed.' }
    $test=Get-Content tests/measure_shortarm_grips_test.luau -Raw
    $calibrator=Get-Content tools/measure_shortarm_grips.luau -Raw
    $test.Replace('-- SCRIPT --',"do`n$calibrator`nend") | Set-Content .dev/measure_shortarm_grips_test.luau -Encoding utf8NoBOM
    & .dev/bin/luau.exe .dev/measure_shortarm_grips_test.luau
    if ($LASTEXITCODE) { throw 'Grip calibration mock tests failed.' }
    & ./native/build.cmd
    if ($LASTEXITCODE) { throw 'Pose tests or plugin build failed.' }

    $files=[ordered]@{
        'scripts/double_trouble.luau' = $scriptFile
        'scripts/lib/shortarm_variants.luau' = $variantFile
        'plugins/double_trouble_pose.asi' = 'dist/double_trouble_pose.asi'
        'README.md' = 'README.md'
        'docs/ROADMAP.md' = 'docs/ROADMAP.md'
        $releaseNotesPath = $releaseNotesPath
        'LICENSE' = 'LICENSE'
        'LICENSE-VISE.txt' = 'LICENSE-VISE.txt'
    }
    $out=Join-Path $PSScriptRoot "dist/double-trouble-$releaseVersion-vise.zip"
    $stream=[IO.File]::Create($out)
    try {
        $zip=[IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create)
        try {
            foreach ($file in $files.GetEnumerator()) {
                [IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                    $zip,(Join-Path $PSScriptRoot $file.Value),$file.Key) | Out-Null
            }
        } finally { $zip.Dispose() }
    } finally { $stream.Dispose() }
    Get-FileHash $out
} finally { Pop-Location }
