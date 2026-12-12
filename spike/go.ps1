param([string]$x,[int]$w,[string]$c,[int]$cols=2)
$r="C:\flatout2work\run-$x"; Remove-Item "$r\shot*.bmp" -ErrorAction SilentlyContinue
[IO.File]::WriteAllText("$r\cmd.tmp",($c -replace ';',"`n")); Move-Item "$r\cmd.tmp" "$r\cmd.txt" -Force
Start-Sleep $w; & C:\flatout2work\sheet.ps1 $r 640 $cols
Copy-Item C:\flatout2work\sheet.png "C:\flatout2work\sheet-$x.png" -Force
Get-Content "$r\spike.log" | Where {$_ -notmatch 'cmd:|schermafdruk|frames'} | Select -Last 12
