#requires -Version 7.0
param([string]$Runner=$env:VODKA_DIR)
$ErrorActionPreference='Stop'
if (!$Runner) { throw 'Pass -Runner or set VODKA_DIR.' }
$profile=Join-Path (Resolve-Path -LiteralPath $Runner).Path 'profiles/natives.1.0.2.1.json'
Push-Location $PSScriptRoot
try {
    $scriptFile='scripts/double_trouble.luau'
    & .dev/bin/luau-compile.exe --null $scriptFile
    if ($LASTEXITCODE) { throw 'Luau compilation failed.' }
    python .dev/VISE-HEAD/scripts/validate-luau-scripts.py --strict --natives $profile $scriptFile
    if ($LASTEXITCODE) { throw 'VISE native validation failed.' }
    $test=Get-Content tests/vise_test.luau -Raw
    $test.Replace('-- SCRIPT --',(Get-Content $scriptFile -Raw)) | Set-Content .dev/vise_test.luau -Encoding utf8NoBOM
    & .dev/bin/luau.exe .dev/vise_test.luau
    if ($LASTEXITCODE) { throw 'VISE mock tests failed.' }
    $test=Get-Content tests/measure_shortarm_grips_test.luau -Raw
    $calibrator=Get-Content tools/measure_shortarm_grips.luau -Raw
    $test.Replace('-- SCRIPT --',"do`n$calibrator`nend") | Set-Content .dev/measure_shortarm_grips_test.luau -Encoding utf8NoBOM
    & .dev/bin/luau.exe .dev/measure_shortarm_grips_test.luau
    if ($LASTEXITCODE) { throw 'Grip calibration mock tests failed.' }
    & ./native/build.cmd
    if ($LASTEXITCODE) { throw 'Pose tests or plugin build failed.' }

    $files=[ordered]@{
        'scripts/double_trouble.luau' = $scriptFile
        'plugins/double_trouble_pose.asi' = 'dist/double_trouble_pose.asi'
        'README.md' = 'README.md'
        'docs/ROADMAP.md' = 'docs/ROADMAP.md'
        'LICENSE' = 'LICENSE'
        'LICENSE-VISE.txt' = 'LICENSE-VISE.txt'
    }
    $out=Join-Path $PSScriptRoot 'dist/double-trouble-0.7.0-dev-vise.zip'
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
