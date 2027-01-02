# Draws everything that is printed on signs, boards and fronts beside the road, on one sheet: Import/Roadside/T_Print.png. All names are made up. models.py knows the same places on the sheet (CELLS).
Add-Type -AssemblyName System.Drawing
$out = [IO.Path]::GetFullPath("$PSScriptRoot\..\..\Import\Roadside"); $null = New-Item -ItemType Directory -Force $out
$pf = [Drawing.Text.PrivateFontCollection]::new()
foreach ($f in 'BarlowCondensed-BoldItalic.ttf', 'BarlowCondensed-SemiBold.ttf') { $pf.AddFontFile([IO.Path]::GetFullPath("$PSScriptRoot\..\..\Content\Rally\Fonts\$f")) }
$fams = $pf.Families; $upright = $fams | Where-Object { $_.Name -match 'Semi' } | Select-Object -First 1; if (-not $upright) { $upright = $fams[0] }
function C([string]$h) { [Drawing.ColorTranslator]::FromHtml($h) }
$b = [Drawing.Bitmap]::new(4096, 4096); $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.Clear((C '#808080'))
function Box($c, $x, $y, $w, $h) { $q = [Drawing.SolidBrush]::new((C $c)); $g.FillRectangle($q, [single]$x, [single]$y, [single]$w, [single]$h); $q.Dispose() }
function Words([string]$t, $c, $x, $y, $tall, $most, $fam = $upright, $style = 'Regular', $turn = 0) {
  $p = [Drawing.Drawing2D.GraphicsPath]::new(); if (-not $fam.IsStyleAvailable([Drawing.FontStyle]$style)) { $style = @('Regular', 'Bold', 'Italic', 'Bold, Italic') | Where-Object { $fam.IsStyleAvailable([Drawing.FontStyle]$_) } | Select-Object -First 1 }
  $p.AddString('H', $fam, [int][Drawing.FontStyle]$style, 1000, [Drawing.PointF]::new(0, 0), [Drawing.StringFormat]::GenericTypographic); $cap = $p.GetBounds(); $p.Reset()
  $p.AddString($t, $fam, [int][Drawing.FontStyle]$style, 1000, [Drawing.PointF]::new(0, 0), [Drawing.StringFormat]::GenericTypographic)
  $r = $p.GetBounds(); $s = $tall / $cap.Height; if ($r.Width * $s -gt $most) { $s = $most / $r.Width }
  $m = [Drawing.Drawing2D.Matrix]::new(); $m.Translate($x, $y); $m.Rotate($turn); $m.Scale($s, $s); $m.Translate(-($r.X + $r.Width / 2), -($cap.Y + $cap.Height / 2)); $p.Transform($m)
  $q = [Drawing.SolidBrush]::new((C $c)); $g.FillPath($q, $p); $q.Dispose(); $p.Dispose()
}
function Slant([string]$t, $c, $x, $y, $tall, $most) { Words $t $c $x $y $tall $most ($fams | Where-Object { $_.IsStyleAvailable([Drawing.FontStyle]'Bold, Italic') } | Select-Object -First 1) 'Bold, Italic' }
function Ring($c, $x, $y, $w, $h, $t) { $pen = [Drawing.Pen]::new((C $c), $t); $pen.LineJoin = 'Round'; $g.DrawRectangle($pen, [single]$x, [single]$y, [single]$w, [single]$h); $pen.Dispose() }
function Disc($c, $x, $y, $r) { $q = [Drawing.SolidBrush]::new((C $c)); $g.FillEllipse($q, [single]($x - $r), [single]($y - $r), [single](2 * $r), [single](2 * $r)); $q.Dispose() }

# fronts of roofs and shops, 2048 by 256
Box '#1f5a43' 0 0 2048 256; Box '#e9dfc4' 0 206 2048 18; Disc '#e9dfc4' 300 104 74; Disc '#1f5a43' 300 104 60; Box '#e9dfc4' 240 104 120 60; Slant 'HALF FULL' '#e9dfc4' 800 106 118 760; Words 'FUEL FOR OPTIMISTS' '#e9dfc4' 1560 108 58 760
Box '#a3271d' 2048 0 2048 256; Box '#efe2c0' 2048 20 2048 14; Box '#efe2c0' 2048 222 2048 14; Slant 'LAST DROP' '#efe2c0' 2640 128 128 760; Words 'GAS   ICE   OPINIONS' '#efe2c0' 3560 130 66 760
Box '#23323f' 0 256 2048 256; Words "CAF$([char]0xC9) DU VIRAGE" '#eadfc6' 1024 366 104 1500; Words 'LE DERNIER AVANT LE PROCHAIN' '#eadfc6' 1024 466 30 1400
Box '#e8e6df' 2048 256 2048 256; Box '#b3261e' 2048 470 2048 42; Slant 'FALCON PASS CHAIRLIFT' '#1e2b3a' 3072 350 92 1700; Words 'NOT FAST, BUT IT KNOWS THE WAY' '#1e2b3a' 3072 434 34 1700
# price signs, 512 by 1024
foreach ($k in 0, 1) {
  $x = $k * 512; $back, $ink = (@('#1f5a43', '#e9dfc4'), @('#a3271d', '#efe2c0'))[$k]; Box $back $x 512 512 1024; Slant (@('HALF FULL', 'LAST DROP')[$k]) $ink ($x + 256) 616 92 430
  $rows = (@(@('95', '1.89 9'), @('98', '2.04 9'), @('DIESEL', '1.77 9')), @(@('REGULAR', '4.89 9'), @('PREMIUM', '5.39 9'), @('ICE', 'MELTED')))[$k]; $y = 740
  foreach ($r in $rows) { Box '#101312' ($x + 36) $y 440 176; Words $r[0] '#d9d6cc' ($x + 150) ($y + 88) 44 190; Words $r[1] '#ffb43a' ($x + 360) ($y + 88) 80 200; $y += 200 }
  Words (@('AIR IS STILL FREE', 'NEXT GAS: NO IDEA')[$k]) $ink ($x + 256) 1436 40 430; Words (@('OPEN WHEN LIT', 'WATER IN THE BACK')[$k]) $ink ($x + 256) 1494 26 430
}
# motel sign, 1024 square
Box '#1d5b63' 1024 512 1024 1024; Ring '#f2d9a0' 1048 536 976 976 12; Slant 'SLEEPY' '#f6e6bd' 1536 690 150 860; Slant 'CACTUS' '#f6e6bd' 1536 900 150 860; Box '#c4472b' 1090 1020 892 190; Words 'M O T E L' '#f6e6bd' 1536 1116 126 800; Words 'VACANCY (AS EVER)' '#ffcf5a' 1536 1300 70 840; Words 'COLOR TV   WARM POOL   COLD COFFEE' '#f6e6bd' 1536 1420 44 860
# billboards, 1024 by 512
Box '#e8cf93' 2048 512 1024 512; Box '#9a3b1c' 2048 900 1024 124; Slant 'JACKALOPE JERKY' '#5b2413' 2560 650 110 920; Words 'NOBODY HAS PROVED A THING' '#5b2413' 2560 800 54 900; Words '12 MILES' '#f4e6c2' 2560 964 74 800
Box '#1e4a7a' 3072 512 1024 512; Slant "HONEST AL'S" '#ffd451' 3584 630 120 900; Words 'USED CARS' '#f3efe4' 3584 790 104 860; Words 'MOST OF THEM START' '#ffd451' 3584 930 60 900
Box '#efe9da' 2048 1024 1024 512; Box '#151515' 2048 1024 1024 130; Words 'JUST AROUND THE BEND' '#efe9da' 2560 1090 62 900; Slant 'THE HOLE' '#b3261e' 2560 1280 170 860; Words 'A LARGE HOLE. BRING A CHAIR.' '#151515' 2560 1448 50 900
Box '#2d6b3c' 3072 1024 1024 512; Slant 'LOST?' '#f6eecb' 3584 1160 170 800; Words 'SO ARE WE.  MAPS SOLD HERE.' '#f6eecb' 3584 1350 66 920; Words 'DUSTY ELBOW TRADING POST' '#ffd451' 3584 1458 44 900
# boards on closed roads, 1024 by 512, and one for gates
$t = @('RALLY IN PROGRESS', 'YES, YOU TOO', 'THE LONG WAY IS PRETTIER'); for ($k = 0; $k -lt 3; $k++) { $x = $k * 1024; Box '#f0eee8' $x 1536 1024 512; Ring '#b3261e' ($x + 26) 1562 972 460 34; Words 'ROAD CLOSED' '#141414' ($x + 512) 1730 150 860; Words $t[$k] '#b3261e' ($x + 512) 1912 62 840 }
Box '#f0eee8' 3072 1536 1024 512; Ring '#141414' 3094 1558 980 468 14; Words 'PRIVATE ROAD' '#141414' 3584 1690 120 860; Words 'IF YOU ARE READING THIS' '#141414' 3584 1830 54 860; Words 'YOU HAVE OVERSHOT' '#141414' 3584 1930 54 860
# arrows of signposts, 1024 by 160: two on each post, two posts for each country
$cols = @(@('#f2f0e6', '#151515'), @('#f4f2ea', '#1a2c50'), @('#e9b90f', '#151515'), @('#f0c419', '#151515'), @('#1f6a45', '#f4f2ea'))
$names = @(@('PINE RIDGE  14', 'NETTLEBOTTOM  6', 'MUCH MUDDLING  9', 'DAMPNESS  3'), @('COL DE PIERRE  11', 'ST-VIRAGE-SUR-FREIN  4', 'FROMAGEVILLE  7', 'LES TROIS LACETS  5'), @('FROSTVATN  12', 'KALDSOKK  5', 'LANGTBORTE  38', "V$([char]0xC5)TVOTT  3"), @('FALCON PASS  9', 'HOCHWIND  4', "OBERK$([char]0xC4)S  6", 'UNTERWOLKE  2'), @('MESA ROJA  31', 'DUSTY ELBOW  17', 'NOWHERE  60', 'NOWHERE ELSE  75'))
for ($c = 0; $c -lt 5; $c++) { for ($k = 0; $k -lt 4; $k++) { $x = $k * 1024; $y = 2048 + $c * 160; Box $cols[$c][0] $x $y 1024 160; Box $cols[$c][1] $x ($y + 8) 1024 6; Box $cols[$c][1] $x ($y + 146) 1024 6; Words $names[$c][$k] $cols[$c][1] ($x + 512) ($y + 82) 80 800 } }
# town and other signs, 1024 by 512
$town = @(@('ST-VIRAGE-SUR-FREIN', 'TWINNED WITH NOBODY, SO FAR'), @('FROMAGEVILLE', 'PLEASE BRAKE FOR CHEESE'), @('LES TROIS LACETS', 'THERE ARE FOUR'), @('MONTSOUPIR', 'ALTITUDE 612 M   MOOD VARIABLE'), @('BOIS-TORDU', 'SLOW DOWN: HENS'), @('PONT-SANS-EAU', 'MIND THE BRIDGE'), @('VIEWPOINT', 'BEST SEEN FROM A PARKED CAR'), @('CHAIRLIFT', 'IF IT TURNS, IT IS OPEN'))
for ($k = 0; $k -lt 8; $k++) { $x = ($k % 4) * 1024; $y = 2880 + [math]::Floor($k / 4) * 512; $ink = '#151515'; if ($k -lt 6) { Box '#f4f2ea' $x $y 1024 512; Ring '#b3261e' ($x + 22) ($y + 22) 980 468 36 } else { Box '#5a3a22' $x $y 1024 512; Ring '#f4f2ea' ($x + 22) ($y + 22) 980 468 12; $ink = '#f4f2ea' }; Words $town[$k][0] $ink ($x + 512) ($y + 210) 128 850; Words $town[$k][1] $ink ($x + 512) ($y + 372) 50 840 }
# small things: tape, pump faces, timetable, bus, menu
for ($k = 0; $k -lt 8; $k++) { Box ('#c8201a', '#f2f0ea')[$k % 2] ($k * 256) 3904 256 64 }; for ($k = 0; $k -lt 2; $k++) { Words 'RALLY  KEEP OUT' '#151515' ($k * 1024 + 512) 3936 30 460 }
foreach ($k in 0, 1) { $x = 2048 + $k * 192; Box ('#e9e6da', '#d8d2bd')[$k] $x 3904 192 192; Box '#101312' ($x + 20) 3920 152 52; Words ('42.17', '00.00')[$k] '#ffb43a' ($x + 96) 3946 34 130; Box '#101312' ($x + 20) 3984 152 36; Words ('LITRES', 'GALLONS')[$k] '#d9d6cc' ($x + 96) 4002 18 120; Words ('95', 'REGULAR')[$k] '#a3271d' ($x + 96) 4054 36 150 }
Box '#f4f2ea' 2432 3904 192 192; Words 'BUS' '#1a2c50' 2528 3946 42 160; Words 'THURSDAYS' '#151515' 2528 4004 24 160; Words '(SOME)' '#151515' 2528 4044 22 160
Box '#1a4f9c' 2624 3904 192 192; Words 'B' '#f4f2ea' 2720 4000 110 150; Box '#1c211f' 2816 3904 192 192; Words 'PLAT DU JOUR' '#e9e6da' 2912 3940 20 160; Words 'SOUP' '#e9e6da' 2912 3986 30 150; Words 'AGAIN' '#e9e6da' 2912 4034 30 150
Box '#c8201a' 0 3968 1024 128; for ($k = 0; $k -lt 8; $k += 2) { Box '#f2f0ea' ($k * 128) 3968 128 128 }
$g.Dispose(); $b.Save("$out\T_Print.png"); $b.Dispose()
