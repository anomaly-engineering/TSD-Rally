# Draws what is printed on the arches, banners, boards and flags of the start and finish. Run before props.py.
Add-Type -AssemblyName System.Drawing
$out = [IO.Path]::GetFullPath("$PSScriptRoot\..\..\Import\Event"); $null = New-Item -ItemType Directory -Force $out
$pf = [Drawing.Text.PrivateFontCollection]::new()
foreach ($f in 'BarlowCondensed-BoldItalic.ttf', 'BarlowCondensed-SemiBold.ttf') { $pf.AddFontFile([IO.Path]::GetFullPath("$PSScriptRoot\..\..\Content\Rally\Fonts\$f")) }
$fams = $pf.Families
function Get-Color([string]$h) { [Drawing.ColorTranslator]::FromHtml($h) }
$navy, $amber, $white, $red, $black, $yellow = '#131c2e', '#f39a1b', '#e9e8e3', '#b81f1c', '#141414', '#f0bd14' | ForEach-Object { Get-Color $_ }
function New-Canvas($w, $h) { $b = [Drawing.Bitmap]::new($w, $h); $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.TextRenderingHint = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $b, $g }
function Add-Box($g, $c, $x, $y, $w, $h) { $q = [Drawing.SolidBrush]::new($c); $g.FillRectangle($q, [single]$x, [single]$y, [single]$w, [single]$h); $q.Dispose() }
# Text of a given height in the middle of a place, squeezed to fit a width; stretch: pixels per metre along against across; turn in degrees.
function Add-Words($g, [string]$t, $c, $x, $y, $tall, $most, $stretch = 1.0, $turn = 0, $fam = $null, $style = 'Bold, Italic') {
  if (-not $fam) { $fam = $fams | Where-Object { $_.IsStyleAvailable([Drawing.FontStyle]'Bold, Italic') } | Select-Object -First 1 }
  $p = [Drawing.Drawing2D.GraphicsPath]::new(); $p.AddString($t, $fam, [int][Drawing.FontStyle]$style, 1000, [Drawing.PointF]::new(0, 0), [Drawing.StringFormat]::GenericTypographic)
  $r = $p.GetBounds(); $s = $tall / $r.Height; $k = $s * $stretch; if ($r.Width * $k -gt $most) { $k = $most / $r.Width }
  $m = [Drawing.Drawing2D.Matrix]::new(); $m.Translate($x, $y); $m.Rotate($turn); $m.Scale($k, $s); $m.Translate(-($r.X + $r.Width / 2), -($r.Y + $r.Height / 2)); $p.Transform($m)
  $q = [Drawing.SolidBrush]::new($c); $g.FillPath($q, $p); $q.Dispose(); $p.Dispose()
}
function Add-Checks($g, $x, $y, $w, $h, $nx, $ny, $a, $b) { for ($i = 0; $i -lt $nx; $i++) { for ($j = 0; $j -lt $ny; $j++) { Add-Box $g ((($i + $j) % 2) ? $a : $b) ($x + $i * $w / $nx) ($y + $j * $h / $ny) ($w / $nx + .6) ($h / $ny + .6) } } }

# ---- arches: along is the tube from the left foot to the right one, up is round it (front in the lower half, back in the upper half and turned over)
$W, $H = 8192, 1024; $st = ($W / 22.4) / ($H / 3.456)
foreach ($kind in 'Start', 'Finish') {
  $b, $g = New-Canvas $W $H; $leg = ($kind -eq 'Start') ? $navy : $red
  $g.Clear($leg); Add-Box $g $white ($W * .292) 0 ($W * .416) $H
  foreach ($e in .292, .708) {
    if ($kind -eq 'Start') { Add-Box $g $amber ($W * $e - 90) 0 180 $H; Add-Box $g $white ($W * $e + (($e -lt .5) ? -130 : 105)) 0 25 $H }
    else { Add-Checks $g ($W * $e - 105) 0 210 $H 3 14 $black $white }
  }
  foreach ($side in @(.75, 0), @(.25, 180)) { $y = $H * $side[0]; Add-Words $g $kind.ToUpper() (($kind -eq 'Start') ? $navy : $black) ($W * .5) $y 285 ($W * .34) $st $side[1]
    foreach ($x in .135, .865) { Add-Words $g 'TSD RALLY' $white ($W * $x) $y 175 ($W * .19) $st $side[1] } }
  $g.Dispose(); $b.Save("$out\T_Arch$kind.png"); $b.Dispose()
}

# ---- everything else on one sheet
$b, $g = New-Canvas 4096 4096; $g.Clear((Get-Color '#777777'))
$bw, $bh = 2000, 760; $at = @(24, 24), @(2072, 24), @(24, 824), @(2072, 824)
$x, $y = $at[0]; Add-Box $g $navy ($x - 12) ($y - 12) ($bw + 24) ($bh + 24); $q = [Drawing.SolidBrush]::new($amber); $g.FillPolygon($q, [Drawing.PointF[]]@([Drawing.PointF]::new($x + 60, $y + $bh), [Drawing.PointF]::new($x + 260, $y), [Drawing.PointF]::new($x + 330, $y), [Drawing.PointF]::new($x + 130, $y + $bh))); $g.FillPolygon($q, [Drawing.PointF[]]@([Drawing.PointF]::new($x + 170, $y + $bh), [Drawing.PointF]::new($x + 370, $y), [Drawing.PointF]::new($x + 395, $y), [Drawing.PointF]::new($x + 195, $y + $bh))); Add-Words $g 'TSD RALLY' $white ($x + 1180) ($y + 380) 400 1480
$x, $y = $at[1]; Add-Box $g $amber ($x - 12) ($y - 12) ($bw + 24) ($bh + 24); Add-Words $g 'TIME  SPEED  DISTANCE' $navy ($x + 1000) ($y + 350) 260 1800; Add-Box $g $navy ($x + 100) ($y + 560) 1800 16; Add-Words $g 'THE ART OF BEING ON TIME' $navy ($x + 1000) ($y + 645) 70 1500
$x, $y = $at[2]; Add-Box $g $white ($x - 12) ($y - 12) ($bw + 24) ($bh + 24); Add-Checks $g ($x - 12) ($y - 12) 420 ($bh + 24) 4 8 $black $white; Add-Words $g 'TSD RALLY' $black ($x + 1200) ($y + 330) 330 1400; Add-Words $g 'GRAVEL   TARMAC   SNOW' $red ($x + 1200) ($y + 610) 84 1300
$x, $y = $at[3]; Add-Box $g $red ($x - 12) ($y - 12) ($bw + 24) ($bh + 24); Add-Box $g $white ($x + 40) ($y + 40) ($bw - 80) ($bh - 80); Add-Words $g 'SPECTATORS' $red ($x + 1000) ($y + 250) 230 1700; Add-Words $g 'STAY BEHIND THE BARRIER' $black ($x + 1000) ($y + 530) 150 1750
# boards, 480 square each: the usual shapes of rally control boards
function New-Board($i, $back) { $script:bx = 16 + $i * 512; $script:by = 1648; Add-Box $g $back ($bx - 8) ($by - 8) 496 496 }
function Add-Flag($x, $y, $s, [bool]$chk) { $pen = [Drawing.Pen]::new($black, 14 * $s); $g.DrawLine($pen, [single]($x - 120 * $s), [single]($y - 150 * $s), [single]($x - 120 * $s), [single]($y + 165 * $s)); $pen.Dispose(); if ($chk) { Add-Checks $g ($x - 113 * $s) ($y - 150 * $s) (250 * $s) (170 * $s) 6 4 $black $white } else { $p = @(0..24 | ForEach-Object { [Drawing.PointF]::new($x + (-113 + $_ * 10.4) * $s, $y + (-150 + 22 * [Math]::Sin($_ * .27)) * $s) }) + @(24..0 | ForEach-Object { [Drawing.PointF]::new($x + (-113 + $_ * 10.4) * $s, $y + (15 + 22 * [Math]::Sin($_ * .27)) * $s) }); $q = [Drawing.SolidBrush]::new($white); $g.FillPolygon($q, [Drawing.PointF[]]$p); $q.Dispose() } }
function Add-Clock($x, $y, $r) { $q = [Drawing.SolidBrush]::new($white); $g.FillEllipse($q, [single]($x - $r), [single]($y - $r), [single](2 * $r), [single](2 * $r)); $q.Dispose(); $pen = [Drawing.Pen]::new($black, 20); $g.DrawEllipse($pen, [single]($x - $r), [single]($y - $r), [single](2 * $r), [single](2 * $r)); for ($k = 0; $k -lt 12; $k++) { $a = $k * [Math]::PI / 6; $g.DrawLine($pen, [single]($x + .80 * $r * [Math]::Cos($a)), [single]($y + .80 * $r * [Math]::Sin($a)), [single]($x + .93 * $r * [Math]::Cos($a)), [single]($y + .93 * $r * [Math]::Sin($a))) }; $g.DrawLine($pen, [single]$x, [single]$y, [single]$x, [single]($y - .62 * $r)); $g.DrawLine($pen, [single]$x, [single]$y, [single]($x + .42 * $r), [single]($y + .20 * $r)); $pen.Dispose() }
New-Board 0 $yellow; Add-Flag ($bx + 230) ($by + 240) 1.15 $true
New-Board 1 $red; Add-Flag ($bx + 230) ($by + 240) 1.15 $true
New-Board 2 $yellow; Add-Clock ($bx + 240) ($by + 240) 170
New-Board 3 $red; Add-Clock ($bx + 240) ($by + 240) 170
New-Board 4 $red; Add-Flag ($bx + 230) ($by + 240) 1.15 $false
New-Board 5 $red; Add-Words $g 'STOP' $white ($bx + 240) ($by + 240) 190 420
New-Board 6 (Get-Color '#cdbb93'); $pen = [Drawing.Pen]::new($black, 26); foreach ($d in -90, 0, 90) { $g.DrawLine($pen, [single]($bx + 130 + $d), [single]($by + 400), [single]($bx + 350 + $d), [single]($by + 80)) }; $pen.Dispose()
New-Board 7 $black; Add-Words $g '10:24' (Get-Color '#ff8a10') ($bx + 240) ($by + 150) 150 440; Add-Words $g '00' (Get-Color '#ff8a10') ($bx + 240) ($by + 360) 150 440
# feather flags, 480 by 1880
foreach ($k in 0, 1) { $x = 16 + $k * 512; $y = 2190; Add-Box $g (($k) ? $red : $navy) ($x - 8) ($y - 8) 496 1896; if ($k) { Add-Checks $g ($x - 8) ($y - 8) 496 330 4 3 $black $white } else { Add-Box $g $amber ($x - 8) ($y - 8) 496 330 }; Add-Words $g 'TSD RALLY' $white ($x + 215) ($y + 1010) 250 1150 1 -90; Add-Box $g (($k) ? $white : $amber) ($x - 8) ($y + 1760) 496 40 }
# valance of the tents: 2960 by 270
Add-Box $g $navy 1032 2182 3000 290; Add-Box $g $amber 1032 2442 3000 30; Add-Words $g 'TSD RALLY' $white 1700 2310 150 1000; Add-Words $g 'TIMING' $amber 3300 2310 150 900
$g.Dispose(); $b.Save("$out\T_Event.png"); $b.Dispose()
# ---- ten more banners on a sheet of their own, 2000 by 760 each: jokes
$b, $g = New-Canvas 4096 4096; $g.Clear((Get-Color '#777777')); $green, $blue, $pink = '#1d5a37', '#1f4f8f', '#d8477f' | ForEach-Object { Get-Color $_ }
$jokes = @(
  @('SHIFT HAPPENS', 'GEARBOXES FIXED WHILE YOU WEEP', $black, $yellow, $white), @("DON'T HIT ME", 'I MIGHT TAKE A FENCE', $white, $red, $black),
  @('SNOW WAY', "YOU'RE ON TIME", $blue, $white, $yellow), @('DENT & SONS', 'PANEL BEATERS SINCE THE LAST CORNER', $amber, $navy, $navy),
  @('SPRUCE REPAIRS', 'WE SAW WHAT YOU DID', $green, $white, $yellow), @('FEELING TYRED?', 'TAKE A BRAKE', $white, $navy, $red),
  @('GRAVEL ROCKS', 'TARMAC IS JUST A SMOOTH TALKER', (Get-Color '#6b5844'), $white, $amber), @('EXHAUST SHOP', 'ALWAYS FUMING', $navy, $amber, $white),
  @('HAIRPIN SALON', 'SHARP TURNS, CLEAN CUTS', $pink, $white, $black), @('LATE AGAIN?', 'TIME WOUNDS ALL WHEELS', $red, $white, $yellow))
for ($i = 0; $i -lt 10; $i++) { $j = $jokes[$i]; $x = 24 + ($i % 2) * 2048; $y = 24 + [Math]::Floor($i / 2) * 812; Add-Box $g $j[2] ($x - 16) ($y - 16) 2032 792; Add-Words $g $j[0] $j[3] ($x + 1000) ($y + 285) 330 1800; Add-Box $g $j[4] ($x + 100) ($y + 510) 1800 12; Add-Words $g $j[1] $j[4] ($x + 1000) ($y + 630) 118 1800 }
$g.Dispose(); $b.Save("$out\T_Jokes.png"); $b.Dispose()
Get-ChildItem $out -Filter *.png | ForEach-Object { "$($_.Name) $([int]($_.Length / 1KB)) KB" }
