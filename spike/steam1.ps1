# steam1.ps1: een kopie met echte Steam (Spacewar) maakt een spel met onzichtbare lobby (FO2_LOBBY=3); daarna stopt de kopie
$w='C:\DEV\GamesDev\flatout-2\work'; Get-Process run,FlatOut2 -ErrorAction SilentlyContinue | Where Path -like "$w\*" | Stop-Process -Force; Start-Sleep 1
$env:FO2_TEST='1'; $env:FO2_STEAM='1'; $env:FO2_LOBBY='3'; $env:FO2_LOOP=''
Start-Process $w\bin\run.exe -ArgumentList "$w\run-a $w\bin\hook.dll 90" -WindowStyle Hidden -RedirectStandardOutput $w\a.out; Start-Sleep 2
Remove-Item $w\run-a\shot*.bmp -ErrorAction SilentlyContinue
$t="wait 9000;key 0D;wait 5000;key 0D;wait 3500;key 27;wait 800;key 0D;wait 3000;key 27;wait 800;key 27;wait 800;key 0D;wait 3000;key 27;wait 800;key 0D;wait 3500;key 0D;wait 3500;key 0D;wait 15000;shot;key 1B;wait 2000;key 0D;wait 9000;shot"
[IO.File]::WriteAllText("$w\run-a\cmd.txt",$t.Replace(';',"`n")); Start-Sleep 76
$env:FO2_STEAM='';$env:FO2_LOBBY=''
Get-Process run,FlatOut2 -ErrorAction SilentlyContinue | Where Path -like "$w\*" | Stop-Process -Force
