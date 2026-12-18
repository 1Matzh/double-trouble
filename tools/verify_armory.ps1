param([Parameter(Mandatory)][string]$Game,[string]$Mods='runtime-vodka/mods')
$ErrorActionPreference='Stop'
$cli=(Get-ChildItem .dev/vr -Filter vicerpf.exe -Recurse).FullName
$exe="$Game/game_scarlett_master.exe"
$src='.dev/armory-059/double-trouble'
$out=".dev/check-$([guid]::NewGuid())"
$manifest=Get-Content "$src/vicerpf-mod.json" -Raw | ConvertFrom-Json
if($manifest.files.Count -ne 5){throw 'Unexpected file count'}
& $cli verify "$Mods/rpf" --exe $exe
if($LASTEXITCODE){throw 'RPF verification'}
foreach($file in $manifest.files){
    if($file.EndsWith('.json')){
        $entry=$file.Substring(0,$file.Length-5)
        foreach($archive in 'stock','mod'){
            $base=if($archive -eq 'stock'){$Game}else{"$Mods/rpf"}
            & $cli convert "$base/$entry" -o "$out/$archive" --exe $exe
            if($LASTEXITCODE){throw $entry}
        }
        $expected=Get-Content "$out/stock/$file" -Raw|ConvertFrom-Json -AsHashtable
        $actual=Get-Content "$out/mod/$file" -Raw|ConvertFrom-Json -AsHashtable
        $add=Get-Content "$src/$file" -Raw|ConvertFrom-Json -AsHashtable
        if($add.Count -ne 2){throw $file}
        foreach($k in $add.Keys){$expected.Add($k,$add[$k])}
        if($actual.Count -ne $expected.Count){throw $file}
        foreach($k in $expected.Keys){
            if(!$actual.Contains($k) -or $expected[$k] -cne $actual[$k]){throw "$file $k"}
        }
    }else{
        & $cli extract "$Mods/rpf/$file" -o $out --exe $exe
        if($LASTEXITCODE){throw $file}
        if((Get-FileHash "$src/$file").Hash -ne (Get-FileHash "$out/$(Split-Path $file -Leaf)").Hash){throw $file}
    }
    "OK $file"
}
