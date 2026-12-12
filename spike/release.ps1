# release.ps1: maakt de twee bestanden voor de GitHub-release. Alleen eigen code: de starter zonder spelicoon en hook.dll.
param([Parameter(Mandatory)][string]$Bin,[Parameter(Mandatory)][string]$Out)
$ErrorActionPreference='Stop'; $v=[regex]::Match((Get-Content "$PSScriptRoot\version.h" -Raw),'"(\d+\.\d+\.\d+)"').Groups[1].Value; if(!$v){ throw 'geen versie' }
$s=[IO.File]::ReadAllBytes("$Bin\start-plain.exe"); $h=[IO.File]::ReadAllBytes("$Bin\hook.dll"); if($s.Length -gt 1800000 -or $h.Length -gt 1048512){ throw 'te groot voor de reserveplek' }
foreach($b in $s,$h){ if([Text.Encoding]::ASCII.GetString($b).IndexOf($v) -lt 0){ throw "versie $v zit niet in de bouw: bouw opnieuw" } }
New-Item -ItemType Directory -Force $Out | Out-Null; $f=[IO.File]::Create("$Out\FlatOut2Online-update.bin"); foreach($b in [Text.Encoding]::ASCII.GetBytes('FO2UPD01'),[BitConverter]::GetBytes($s.Length),[BitConverter]::GetBytes($h.Length),$s,$h){ $f.Write($b,0,$b.Length) }; $f.Close()
[IO.File]::WriteAllText("$Out\FlatOut2Online-update.txt","$v "+(Get-FileHash "$Out\FlatOut2Online-update.bin").Hash.ToLower()+"`n"); Get-ChildItem $Out | Select-Object Name,Length
