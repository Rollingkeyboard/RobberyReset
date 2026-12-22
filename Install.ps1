param([switch]$Remove)
$ErrorActionPreference='Stop'
if(Get-Process -Name darner,game_scarlett_master -ErrorAction SilentlyContinue){throw 'Close Darner first.'}
$mods=Join-Path $env:USERPROFILE 'AppData\Local\darner\mods'
$src=Join-Path $PSScriptRoot 'RobberyReset.asi'
$dst=Join-Path $mods 'RobberyReset.asi'
$old='9D7C22AF32AF5E7193327E16410866DBD5C9A1F9C4ED7F29946AC925B44A1A2C'
$v02='67997F56C05DD5CD4FE56E344B0970B9109B510D2FB57648AB7353BAE4155A29'
$v021='43F0AABFB65EBBF1115C3372D007ED24B2139540DAC1078F78CC19387E4E0139'
$v030='55110EE4FE313774D46B0A6E5AC62BB68DF9A63AF683344650148C8A4E280A01'
$v031='134723A6E4738939AE1419E3C1EFE4DF64574E1F811D8ED156FDAB3B816C766B'
$hash='334AAFF1EE911FAC589ED7CD554A34AA0595455311DFF15FCCF4036FF889988E'
$upgrade=$false
if(Test-Path -LiteralPath $dst){
 $current=(Get-FileHash -LiteralPath $dst).Hash
 if(!$Remove -and $current -in @($old,$v02,$v021,$v030,$v031)){$upgrade=$true}
 else{
 if((Get-FileHash -LiteralPath $dst).Hash -ne $hash){throw 'Different plugin already present. No changes.'}
 if($Remove){Remove-Item -LiteralPath $dst; 'Removed addon. Observation logs kept.'}else{'Already installed.'}
 return
 }
}
if($Remove){'Already removed.';return}
if((Get-FileHash -LiteralPath $src).Hash -ne $hash){throw 'Unexpected build.'}
if((Get-Item -LiteralPath "$mods\Kerosene.asi").VersionInfo.ProductVersion -ne '0.14.2-alpha'){throw 'Expected Kerosene 0.14.2-alpha'}
foreach($item in @('ViceHook.dll')){
 if(!(Test-Path -LiteralPath "$mods\$item" -PathType Leaf)){throw "Missing $item"}
}
if($upgrade){
 $tmp=Join-Path $mods ('RobberyReset-'+[guid]::NewGuid().ToString('N')+'.tmp')
 [IO.File]::Copy($src,$tmp,$false)
 if((Get-FileHash -LiteralPath $tmp).Hash -ne $hash){throw 'Staging failed'}
 [IO.File]::Replace($tmp,$dst,$tmp+'.bak')
 Write-Output "Old plugin retained at $tmp.bak"
}else{[IO.File]::Copy($src,$dst,$false)}
if((Get-FileHash -LiteralPath $dst).Hash -ne $hash){throw 'Copy verification failed'}
'Installed Robbery Reset 0.4.0 experimental timers. Open F6 > Addons > Illegal Operations.'
