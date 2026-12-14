# lan.ps1: A maakt een LAN-spel, B zoekt en doet mee
param([string]$steam="")
& C:\DEV\GamesDev\flatout-2\work\start.ps1 -steam $steam; Start-Sleep 2
Remove-Item C:\DEV\GamesDev\flatout-2\work\run-?\shot*.bmp -ErrorAction SilentlyContinue
$nav="wait 9000;key 0D;wait 5000;key 0D;wait 3500;key 27;wait 800;key 0D;wait 3000;key 27;wait 800;key 27;wait 800;key 0D;wait 3000;"
[IO.File]::WriteAllText('C:\DEV\GamesDev\flatout-2\work\run-a\cmd.txt',($nav+'key 27;wait 800;key 0D;wait 3500;key 0D;wait 3500;key 0D;wait 4000;shot').Replace(';',"`n"))
[IO.File]::WriteAllText('C:\DEV\GamesDev\flatout-2\work\run-b\cmd.txt',($nav+"wait 22000;key 0D;wait 5000;shot;key 0D;wait 8000;shot").Replace(';',"`n")); Start-Sleep 72
