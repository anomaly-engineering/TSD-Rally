# Draws the program's icon: a stopwatch whose hand is a road. Writes Build/Windows/Application.ico; -look saves a sheet of all sizes to judge it by.
param([string]$look = '')
Add-Type -AssemblyName System.Drawing; $root = [IO.Path]::GetFullPath("$PSScriptRoot\..\..")
function Get-Color([string]$h) { [Drawing.ColorTranslator]::FromHtml($h) }
function New-Icon([int]$n) {
  # Drawn 8 times as large and made smaller. Small sizes are drawn bolder and without the fine parts.
  $k = if ($n -le 64) { 16 } else { 4 }; $z = $n * $k; $u = $z / 100.0; $small = $n -le 32; $b = [Drawing.Bitmap]::new($z, $z, 'Format32bppArgb'); $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.Clear([Drawing.Color]::Transparent)
  $r = 20 * $u; $a = 2 * $u; $w = $z - 2 * $a; $p = [Drawing.Drawing2D.GraphicsPath]::new(); $d = 2 * $r; $p.AddArc($a, $a, $d, $d, 180, 90); $p.AddArc($a + $w - $d, $a, $d, $d, 270, 90); $p.AddArc($a + $w - $d, $a + $w - $d, $d, $d, 0, 90); $p.AddArc($a, $a + $w - $d, $d, $d, 90, 90); $p.CloseFigure()
  $q = [Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.RectangleF]::new(0, 0, $z, $z), (Get-Color '#24344f'), (Get-Color '#0b111c'), 90.0); $g.FillPath($q, $p); $g.SetClip($p)
  $amber = [Drawing.SolidBrush]::new((Get-Color '#f8a01c')); $white = [Drawing.SolidBrush]::new((Get-Color '#f4f3ee')); $dark = [Drawing.SolidBrush]::new((Get-Color '#0b111c'))
  $F = { param($pts) [Drawing.PointF[]]@($pts | ForEach-Object { [Drawing.PointF]::new($_[0] * $u, $_[1] * $u) }) }
  $cx = 50; $cy = 56; $ro = 34; $th = if ($small) { 10 } else { 7.5 }
  # crown and side button
  $g.FillPolygon($white, (& $F @(@(43, 9), @(59, 9), @(57, 17), @(41, 17)))); $g.FillRectangle($white, 46.5 * $u, 15 * $u, 7 * $u, 9 * $u)
  $s = $g.Save(); $g.TranslateTransform($cx * $u, $cy * $u); $g.RotateTransform(42); $g.FillRectangle($amber, -5 * $u, -($ro + 8.5) * $u, 10 * $u, 8 * $u); $g.Restore($s)
  # face and rim
  $g.FillEllipse($dark, ($cx - $ro) * $u, ($cy - $ro) * $u, 2 * $ro * $u, 2 * $ro * $u); $pen = [Drawing.Pen]::new((Get-Color '#f4f3ee'), [single]($th * $u)); $i = $ro - $th / 2; $g.DrawEllipse($pen, ($cx - $i) * $u, ($cy - $i) * $u, 2 * $i * $u, 2 * $i * $u)
  if (-not $small) { for ($h = 0; $h -lt 12; $h++) { $s = $g.Save(); $g.TranslateTransform($cx * $u, $cy * $u); $g.RotateTransform($h * 30); $t = if ($h % 3) { 1.6 } else { 2.8 }; $g.FillRectangle($white, -$t / 2 * $u, -24 * $u, $t * $u, 4.5 * $u); $g.Restore($s) } }
  # the road: wide at the bottom of the face, running to a point on the rim at one o'clock
  $face = [Drawing.Drawing2D.GraphicsPath]::new(); $i = $ro - $th + .2; $face.AddEllipse(($cx - $i) * $u, ($cy - $i) * $u, 2 * $i * $u, 2 * $i * $u); $s = $g.Save(); $g.SetClip($face, 'Intersect')
  $road = [Drawing.Drawing2D.GraphicsPath]::new(); $wide = if ($small) { 1.25 } else { 1 }
  $road.AddBezier((50 - 21 * $wide) * $u, 92 * $u, 33 * $u, 68 * $u, 60 * $u, 60 * $u, (63 - .8 * $wide) * $u, 33 * $u); $road.AddLine((63 - .8 * $wide) * $u, 33 * $u, (63 + 1.6 * $wide) * $u, 33 * $u); $road.AddBezier((63 + 1.6 * $wide) * $u, 33 * $u, 68 * $u, 62 * $u, 60 * $u, 72 * $u, (50 + 21 * $wide) * $u, 92 * $u); $road.CloseFigure(); $g.FillPath($amber, $road)
  if ($n -ge 48) { # the broken line down its middle
    foreach ($e in @(.04, .20), @(.32, .46), @(.57, .68), @(.77, .85)) { $pts = @(); $at = { param($t, $o) $v = 1 - $t; $x1 = $v*$v*$v*29 + 3*$v*$v*$t*33 + 3*$v*$t*$t*60 + $t*$t*$t*62.2; $x2 = $v*$v*$v*71 + 3*$v*$v*$t*60 + 3*$v*$t*$t*68 + $t*$t*$t*64.6; $y1 = $v*$v*$v*92 + 3*$v*$v*$t*68 + 3*$v*$t*$t*60 + $t*$t*$t*33; $y2 = $v*$v*$v*92 + 3*$v*$v*$t*72 + 3*$v*$t*$t*62 + $t*$t*$t*33; $c = .5 + $o; @(($x1 + ($x2 - $x1) * $c), ($y1 + ($y2 - $y1) * $c)) }
      for ($j = 0; $j -le 8; $j++) { $pts += , (& $at ($e[0] + ($e[1] - $e[0]) * $j / 8) -.045) }; for ($j = 8; $j -ge 0; $j--) { $pts += , (& $at ($e[0] + ($e[1] - $e[0]) * $j / 8) .045) }; $g.FillPolygon($dark, (& $F $pts)) } }
  $g.Restore($s); $g.Dispose()
  $o = [Drawing.Bitmap]::new($n, $n, 'Format32bppArgb'); $g = [Drawing.Graphics]::FromImage($o); $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'; $at = [Drawing.Imaging.ImageAttributes]::new(); $at.SetWrapMode('TileFlipXY'); $g.DrawImage($b, [Drawing.Rectangle]::new(0, 0, $n, $n), 0, 0, $z, $z, 'Pixel', $at); $g.Dispose(); $b.Dispose(); $o }
$sizes = 16, 20, 24, 32, 40, 48, 64, 128, 256; $pics = foreach ($n in $sizes) { New-Icon $n }
$blobs = foreach ($p in $pics) { $s = [IO.MemoryStream]::new()
  if ($p.Width -eq 256) { $p.Save($s, [Drawing.Imaging.ImageFormat]::Png) } else { # the older form, which every program can read
    $n = $p.Width; $w = [IO.BinaryWriter]::new($s); $w.Write([int]40); $w.Write([int]$n); $w.Write([int](2 * $n)); $w.Write([int16]1); $w.Write([int16]32); 1..6 | ForEach-Object { $w.Write([int]0) }
    for ($y = $n - 1; $y -ge 0; $y--) { for ($x = 0; $x -lt $n; $x++) { $w.Write($p.GetPixel($x, $y).ToArgb()) } }; $w.Write([byte[]]::new([int][Math]::Ceiling($n / 32) * 4 * $n)); $w.Flush() }
  , $s.ToArray() }
$null = New-Item -ItemType Directory -Force "$root\Build\Windows"; $w = [IO.BinaryWriter]::new([IO.File]::Create("$root\Build\Windows\Application.ico")); $w.Write([int16]0); $w.Write([int16]1); $w.Write([int16]$sizes.Count); $off = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) { $n = $sizes[$i] % 256; $w.Write([byte]$n); $w.Write([byte]$n); $w.Write([int16]0); $w.Write([int16]1); $w.Write([int16]32); $w.Write([int]$blobs[$i].Length); $w.Write([int]$off); $off += $blobs[$i].Length }; foreach ($q in $blobs) { $w.Write([byte[]]$q) }; $w.Close()
if ($look) { $b = [Drawing.Bitmap]::new(1000, 560); $g = [Drawing.Graphics]::FromImage($b); $g.Clear((Get-Color '#e8e8e8')); $g.FillRectangle([Drawing.Brushes]::Black, 0, 280, 1000, 280); $g.InterpolationMode = 'NearestNeighbor'; $g.PixelOffsetMode = 'Half'; foreach ($y in 0, 280) { $x = 10; foreach ($p in $pics) { $g.DrawImage($p, $x, $y + 10, $p.Width, $p.Height); $x += $p.Width + 12 }; $g.DrawImage($pics[0], 700, $y + 20, 128, 128); $g.DrawImage($pics[3], 840, $y + 20, 128, 128) }; $b.Save($look) }
"icon: $((Get-Item "$root\Build\Windows\Application.ico").Length) bytes"
