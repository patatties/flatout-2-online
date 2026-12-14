# start.ps1: stop eigen testkopieen en start A en B buiten beeld
param([int]$sec=1800,[string]$steam="")
$env:FO2_TEST="1"; $env:FO2_STEAM=$steam
Get-Process run,FlatOut2 -ErrorAction SilentlyContinue | Where Path -like 'C:\DEV\GamesDev\flatout-2\work\*' | Stop-Process -Force; Start-Sleep 1
$i=1; foreach($x in 'a','b'){ $i++; $env:FO2_LOOP=$i; Start-Process C:\DEV\GamesDev\flatout-2\work\bin\run.exe -ArgumentList "C:\DEV\GamesDev\flatout-2\work\run-$x C:\DEV\GamesDev\flatout-2\work\bin\hook.dll $sec" -WindowStyle Hidden -RedirectStandardOutput "C:\DEV\GamesDev\flatout-2\work\$x.out" }

