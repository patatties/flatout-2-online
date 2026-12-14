param($dir,[int]$w=640,[int]$cols=2)
Add-Type -AssemblyName System.Drawing
$f=@(Get-ChildItem $dir -Filter shot*.bmp | Sort Name); $h=[int]($w*0.8); $rows=[Math]::Ceiling($f.Count/$cols)
$o=New-Object Drawing.Bitmap ($w*$cols),([int]($h*$rows)); $g=[Drawing.Graphics]::FromImage($o); $g.InterpolationMode='HighQualityBicubic'
for($i=0;$i -lt $f.Count;$i++){ $b=[Drawing.Image]::FromFile($f[$i].FullName); $g.DrawImage($b,($i%$cols)*$w,[int][Math]::Floor($i/$cols)*$h,$w,$h); $b.Dispose() }
$o.Save('C:\DEV\GamesDev\flatout-2\work\sheet.png')
