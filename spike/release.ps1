# release.ps1: maakt de bestanden voor de GitHub-release. Alleen eigen code: de starter zonder spelicoon en hook.dll.
param([Parameter(Mandatory)][string]$Bin,[Parameter(Mandatory)][string]$Out,[string]$SignTool = "C:\DEV\GamesDev\twofly\tools\sign.ps1")
$ErrorActionPreference='Stop'; $v=[regex]::Match((Get-Content "$PSScriptRoot\version.h" -Raw),'"(\d+\.\d+\.\d+)"').Groups[1].Value; if(!$v){ throw 'geen versie' }
# Our own program is signed before anything is packed or hashed: every byte written to it later breaks the signature.
if((Get-AuthenticodeSignature -LiteralPath "$Bin\hook.dll").Status -ne 'Valid'){
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File $SignTool "$Bin\hook.dll"
if ($LASTEXITCODE) { throw "signing failed or is not set up (exit $LASTEXITCODE): no release without signatures" }
}
$s=[IO.File]::ReadAllBytes("$Bin\start-plain.exe"); $h=[IO.File]::ReadAllBytes("$Bin\hook.dll"); if($s.Length -gt 1800000 -or $h.Length -gt 1048512){ throw 'te groot voor de reserveplek' }
foreach($b in $s,$h){ if([Text.Encoding]::ASCII.GetString($b).IndexOf($v) -lt 0){ throw "versie $v zit niet in de bouw: bouw opnieuw" } }
New-Item -ItemType Directory -Force $Out | Out-Null; $f=[IO.File]::Create("$Out\FlatOut2Online-update.bin"); foreach($b in [Text.Encoding]::ASCII.GetBytes('FO2UPD01'),[BitConverter]::GetBytes($s.Length),[BitConverter]::GetBytes($h.Length),$s,$h){ $f.Write($b,0,$b.Length) }; $f.Close()
[IO.File]::WriteAllText("$Out\FlatOut2Online-update.txt","$v "+(Get-FileHash "$Out\FlatOut2Online-update.bin").Hash.ToLower()+"`n")
$names=@('FlatOut2Online-update.bin','FlatOut2Online-update.txt'); $tj=Join-Path $PSScriptRoot '..\twofly.json'
if(Test-Path $tj){ Copy-Item $tj "$Out\twofly.json" -Force; $tjv=[regex]::Match((Get-Content "$Out\twofly.json" -Raw),'"version"\s*:\s*"([^"]+)"').Groups[1].Value; if($tjv -ne $v){ throw "twofly.json heeft versie $tjv, verwacht $v" }; $names+='twofly.json' }
$lines=foreach($n in $names){ (Get-FileHash "$Out\$n" -Algorithm SHA256).Hash.ToLower()+" *$n" }
[IO.File]::WriteAllText("$Out\checksums.txt",($lines -join "`n")+"`n")
Get-ChildItem $Out | Select-Object Name,Length
