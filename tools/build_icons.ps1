param([Parameter(Mandatory)][string]$Game)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$vr=(Get-ChildItem .dev/vr -Filter vicerpf.exe -Recurse).FullName
$map=Get-Content .dev/armory-059/icons.json -Raw|ConvertFrom-Json -AsHashtable
$target=New-Item -ItemType Directory -Force .dev/icons059
$stores=Get-ChildItem $Game -Recurse -Filter ttdb_ui.ttpf|Sort-Object Length -Descending
foreach($id in '362C337E','A4C51AAE'){
    $hash=$map[$id]
    $file="$pwd/.dev/art-png/ttdb_ui.ttpf/$hash.png"
    foreach($store in $stores){
        if(Test-Path $file){break}
        & $vr convert "$($store.FullName)/$hash.png" -o .dev/art-png --exe "$Game/game_scarlett_master.exe" *> .dev/convert-icon.log
    }
    if(!(Test-Path $file)){Write-Warning "no sprite $id";continue}
    $sprite=[Drawing.Bitmap]::FromFile($file)
    $pair=[Drawing.Bitmap]::new(256,256)
    $surface=[Drawing.Graphics]::FromImage($pair)
    try {
        $surface.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $surface.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        # Keep both native silhouettes inside the original square, with the lower one in front.
        $surface.DrawImage($sprite,52,12,204,204)
        $surface.DrawImage($sprite,0,40,204,204)
        $pair.Save("$($target.FullName)/$id.png",[Drawing.Imaging.ImageFormat]::Png)
    } finally { $surface.Dispose();$pair.Dispose();$sprite.Dispose() }
}
foreach($id in '362C337E','A4C51AAE'){
    if(!(Test-Path "$target/$id.png")){throw "missing $id"}
}
(Get-ChildItem $target -File).Count
