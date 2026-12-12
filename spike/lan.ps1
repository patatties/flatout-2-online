# lan.ps1: A maakt een LAN-spel, B zoekt en doet mee
& C:\flatout2work\start.ps1; Start-Sleep 11
Remove-Item C:\flatout2work\run-?\shot*.bmp -ErrorAction SilentlyContinue
$nav="key 0D;wait 4000;key 0D;wait 3500;key 27;wait 800;key 0D;wait 3000;key 27;wait 800;key 27;wait 800;key 0D;wait 3000;"
[IO.File]::WriteAllText('C:\flatout2work\run-a\cmd.txt',($nav+'key 27;wait 800;key 0D;wait 3500;key 0D;wait 3500;key 0D;wait 4000;shot').Replace(';',"`n")); Start-Sleep 35
[IO.File]::WriteAllText('C:\flatout2work\run-b\cmd.txt',($nav+'key 0D;wait 5000;shot;key 0D;wait 8000;shot').Replace(';',"`n")); Start-Sleep 38
