# race.ps1: lan.ps1, daarna allebei een auto, B klaar, A start, A rijdt 8 s met gas
param([string]$steam="")
& C:\DEV\GamesDev\flatout-2\work\lan.ps1 -steam $steam
Select-String -Path C:\DEV\GamesDev\flatout-2\work\run-a\spike.log -Pattern 'toelating:' | % Line
$w='C:\DEV\GamesDev\flatout-2\work'; Remove-Item $w\run-?\shot*.bmp -ErrorAction SilentlyContinue
function Send($c,$t){ [IO.File]::WriteAllText("$w\run-$c\cmd.txt",$t.Replace(';',"`n")) }
$car='key 0D;wait 3500;key 0D;wait 3500;'; $r='key 27;wait 500;'
Send b ($car+$r*3+'key 0D;wait 1500;shot'); Send a ($car+'wait 5000;'+$r*4+'key 0D;wait 7000;key 0D;wait 9000;shot;down 26;wait 4000;shot;wait 4000;shot;up 26')
Start-Sleep 43; Send b 'shot'; Start-Sleep 3
