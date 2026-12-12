# start.ps1: stop eigen testkopieen en start A en B buiten beeld
param([int]$sec=1800,[string]$steam="")
$env:FO2_TEST="1"; $env:FO2_STEAM=$steam
Get-Process run,FlatOut2 -ErrorAction SilentlyContinue | Where Path -like 'C:\flatout2work\*' | Stop-Process -Force; Start-Sleep 1
$i=1; foreach($x in 'a','b'){ $i++; $env:FO2_LOOP=$i; Start-Process C:\flatout2work\bin\run.exe -ArgumentList "C:\flatout2work\run-$x C:\flatout2work\bin\hook.dll $sec" -WindowStyle Hidden -RedirectStandardOutput "C:\flatout2work\$x.out" }

