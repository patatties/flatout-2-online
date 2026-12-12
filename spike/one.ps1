# one.ps1: twee kopieen uit de ene .exe rijden samen een race (nep-Steam), elk met een eigen FO2_HOME. Stil en buiten beeld.
$w='C:\flatout2work'; function Stop-Own { Get-Process run,FlatOut2 -ErrorAction SilentlyContinue | Where Path -like "$w\*" | Stop-Process -Force }
Stop-Own; Start-Sleep 1; Remove-Item $w\home-?\shot*.bmp,$w\home-?\cmd.txt,$w\home-?\*.mem -ErrorAction SilentlyContinue
$nav='wait 9000;dump titel;key 0D;wait 5000;key 0D;wait 3500;shot;dump menu1;key 27;wait 800;key 0D;wait 3000;key 27;wait 800;key 27;wait 800;key 0D;wait 3000;dump lan;'
$car='key 0D;wait 3500;dump auto;key 0D;wait 3500;'; $r='key 27;wait 500;'
$t=@{ a=$nav+'key 27;wait 800;key 0D;wait 3500;key 0D;wait 3500;key 0D;wait 4000;shot;dump lobby;wait 40000;'+$car+'wait 5000;'+$r*4+'key 0D;wait 7000;key 0D;wait 9000;shot;dump race1;down 26;wait 4000;shot;dump race2;wait 4000;up 26;shot;key 1B;wait 3000;shot;key 27;wait 500;key 27;wait 500;key 0D;wait 3000;shot;key 0D;wait 12000;shot'
      b=$nav+'wait 22000;key 0D;wait 5000;shot;key 0D;wait 8000;shot;'+$car+$r*3+'key 0D;wait 40000;shot;dump raceb' }
$i=1; foreach($x in 'a','b'){ $i++; [IO.File]::WriteAllText("$w\home-$x\cmd.txt",$t[$x].Replace(';',"`n")); $env:FO2_TEST='1'; $env:FO2_LOOP=$i; $env:FO2_STEAM='fake'; $env:FO2_HOME="$w\home-$x"
  $s=[Diagnostics.Stopwatch]::StartNew(); $p=Start-Process "$w\one\FlatOut 2 Online.exe" -PassThru; $null=$p.Handle; $p.WaitForExit(); "$x starter code $($p.ExitCode) na $($s.ElapsedMilliseconds) ms" }
Start-Sleep 150; Stop-Own
