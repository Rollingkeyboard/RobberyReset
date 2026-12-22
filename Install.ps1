param([switch]$Remove)
$ErrorActionPreference='Stop'
if(Get-Process -Name darner,game_scarlett_master -ErrorAction SilentlyContinue){throw 'Close Darner first.'}
$mods=Join-Path $env:USERPROFILE 'AppData\Local\darner\mods'
$src=Join-Path $PSScriptRoot 'RobberyReset.asi'
$dst=Join-Path $mods 'RobberyReset.asi'
$hash='9D7C22AF32AF5E7193327E16410866DBD5C9A1F9C4ED7F29946AC925B44A1A2C'
if(Test-Path -LiteralPath $dst){
 if((Get-FileHash -LiteralPath $dst).Hash -ne $hash){throw 'Different plugin already present. No changes.'}
 if($Remove){Remove-Item -LiteralPath $dst; 'Removed addon. Observation logs kept.'}else{'Already installed.'}
 return
}
if($Remove){'Already removed.';return}
if((Get-FileHash -LiteralPath $src).Hash -ne $hash){throw 'Unexpected build.'}
if((Get-Item -LiteralPath "$mods\Kerosene.asi").VersionInfo.ProductVersion -ne '0.14.2-alpha'){throw 'Expected Kerosene 0.14.2-alpha'}
foreach($item in @('ViceHook.dll','Kerosene\locations.txt')){
 if(!(Test-Path -LiteralPath "$mods\$item" -PathType Leaf)){throw "Missing $item"}
}
[IO.File]::Copy($src,$dst,$false)
if((Get-FileHash -LiteralPath $dst).Hash -ne $hash){throw 'Copy verification failed'}
'Installed Robbery Reset 0.1. Open F6 > Addons > Robbery Reset - Diagnostics.'
