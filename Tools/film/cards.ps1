# Draws everything that lies over the pictures: the captions, the words and frames of film.json, the title and the end card. One clear picture each, laid out on 1920 by 1080 and drawn at the film's own size.
param([string]$work)
Add-Type -AssemblyName System.Drawing
$film = Get-Content "$PSScriptRoot\film.json" -Raw -Encoding utf8 | ConvertFrom-Json; $said = @(Get-Content "$work\voice.json" -Raw -Encoding utf8 | ConvertFrom-Json); $out = "$work\over"; $null = New-Item -ItemType Directory -Force $out; Remove-Item "$out\*.png" -ErrorAction SilentlyContinue
$sets = @{}; foreach ($n in 'Medium', 'SemiBold', 'BoldItalic') { $c = [Drawing.Text.PrivateFontCollection]::new(); $c.AddFontFile([IO.Path]::GetFullPath("$PSScriptRoot\..\..\Content\Rally\Fonts\BarlowCondensed-$n.ttf")); $sets[$n] = $c }
function Get-Color([string]$h, [int]$a = 255) { [Drawing.Color]::FromArgb($a, [Drawing.ColorTranslator]::FromHtml($h)) }
$navy, $amber, $white = '#131c2e', '#f39a1b', '#e9e8e3'; $lean = .22
function New-Over { $b = [Drawing.Bitmap]::new($film.size[0], $film.size[1], [Drawing.Imaging.PixelFormat]::Format32bppArgb); $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.Clear([Drawing.Color]::Transparent); $g.ScaleTransform($film.size[0] / 1920, $film.size[1] / 1080); $b, $g }
function New-Words([string]$t, [string]$face, $size) { $fam = $sets[$face].Families[0]; $st = foreach ($q in 'Regular', 'Bold', 'Italic', 'Bold, Italic') { if ($fam.IsStyleAvailable([Drawing.FontStyle]$q)) { $q; break } }; if ($face -eq 'BoldItalic') { $st = 'Bold, Italic' }; $p = [Drawing.Drawing2D.GraphicsPath]::new(); $p.AddString($t, $fam, [int][Drawing.FontStyle]$st, [single]$size, [Drawing.PointF]::new(0, 0), [Drawing.StringFormat]::GenericTypographic); $p }
function Get-Wide([string]$t, $face, $size) { $p = New-Words ($t -replace ' ', 'i') $face $size; $w = $p.GetBounds().Width; $p.Dispose(); $w }
# The left end, the middle or the right end (align 0, .5, 1) at x; base is the line the letters stand on.
function Add-Text($g, [string]$t, $face, $size, $c, $x, $base, $align = 0, $shadow = 0) {
  $p = New-Words $t $face $size; $r = $p.GetBounds(); $h = New-Words 'H' $face $size; $foot = $h.GetBounds().Bottom; $h.Dispose(); $m = [Drawing.Drawing2D.Matrix]::new(); $m.Translate([single]($x - $r.X - $r.Width * $align), [single]($base - $foot)); $p.Transform($m)
  if ($shadow) { for ($k = 5; $k -ge 1; $k--) { $pen = [Drawing.Pen]::new((Get-Color '#05080e' ([int]($shadow / 5))), [single]($k * $size * .035)); $pen.LineJoin = 'Round'; $g.DrawPath($pen, $p); $pen.Dispose() } }
  $q = [Drawing.SolidBrush]::new($c); $g.FillPath($q, $p); $q.Dispose(); $p.Dispose(); $r.Width }
function Add-Slab($g, $c, $x, $y, $w, $h) { $k = $h * $lean; $q = [Drawing.SolidBrush]::new($c); $g.FillPolygon($q, [Drawing.PointF[]]@([Drawing.PointF]::new($x + $k, $y), [Drawing.PointF]::new($x + $w + $k, $y), [Drawing.PointF]::new($x + $w, $y + $h), [Drawing.PointF]::new($x, $y + $h))); $q.Dispose() }
function Save-Over($b, $g, $n) { $g.Dispose(); $b.Save("$out\$n.png", [Drawing.Imaging.ImageFormat]::Png); $b.Dispose() }

# ---- captions: one or two lines on a leaning plate, low in the middle, clear of the game's own overlay
$i = 0
foreach ($s in $said) {
  $size = 50; $most = 900; $words = $s.text.Split(' '); $lines = @(); $all = Get-Wide $s.text 'SemiBold' $size
  if ($all -le $most) { $lines = @($s.text) } else { $best = 1e9; for ($k = 1; $k -lt $words.Count; $k++) { $a = ($words[0..($k - 1)] -join ' '); $c = ($words[$k..($words.Count - 1)] -join ' '); $w = [Math]::Max((Get-Wide $a 'SemiBold' $size), (Get-Wide $c 'SemiBold' $size)); if ($w -lt $best) { $best = $w; $lines = @($a, $c) } } }
  $wide = ($lines | ForEach-Object { Get-Wide $_ 'SemiBold' $size } | Measure-Object -Maximum).Maximum; $b, $g = New-Over; $ht = 30 + 58 * $lines.Count; $w = $wide + 84; $x = 960 - ($w + $ht * $lean) / 2; $y = 1022 - $ht
  Add-Slab $g (Get-Color $navy 224) $x $y $w $ht; Add-Slab $g (Get-Color $amber) $x $y 12 $ht
  for ($k = 0; $k -lt $lines.Count; $k++) { $null = Add-Text $g $lines[$k] 'SemiBold' $size (Get-Color $white) 966 ($y + 59 + 58 * $k) .5 }
  Save-Over $b $g ('cap{0:00}' -f $i); $i++
}

# ---- cards
$i = 0
foreach ($c in $film.cards) {
  $b, $g = New-Over
  switch ($c.kind) {
    'title' { $q = [Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(0, 0, 1500, 1080), (Get-Color '#05080e' 190), (Get-Color '#05080e' 0), 0.0); $g.FillRectangle($q, 0, 0, 1500, 1080); $q.Dispose()
      $null = Add-Text $g 'TSD RALLY' 'BoldItalic' 270 (Get-Color $white) 120 560 0 60; Add-Slab $g (Get-Color $amber) 122 606 250 16; $null = Add-Text $g 'TIME   SPEED   DISTANCE' 'SemiBold' 74 (Get-Color $white) 124 706 0 60 }
    'end' { $q = [Drawing.SolidBrush]::new((Get-Color '#05080e' 150)); $g.FillRectangle($q, 0, 0, 1920, 1080); $q.Dispose()
      $null = Add-Text $g 'TSD RALLY' 'BoldItalic' 290 (Get-Color $white) 956 560 .5 40; Add-Slab $g (Get-Color $amber) 820 606 270 16; $null = Add-Text $g 'THE ART OF BEING ON TIME' 'SemiBold' 80 (Get-Color $white) 960 716 .5 40 }
    'word' { $null = Add-Text $g $c.text 'BoldItalic' 230 (Get-Color $white) 110 960 0 110; Add-Slab $g (Get-Color $amber) 112 992 170 14 }
    'mark' { # a leaning frame round a part of the game's overlay, and a label that says what it is
      $x, $y, $w, $h = $c.box; $k = $h * $lean; $pts = [Drawing.PointF[]]@([Drawing.PointF]::new($x + $k, $y), [Drawing.PointF]::new($x + $w + $k, $y), [Drawing.PointF]::new($x + $w, $y + $h), [Drawing.PointF]::new($x, $y + $h)); foreach ($e in @('#05080e', 130, 13), @($amber, 255, 6)) { $pen = [Drawing.Pen]::new((Get-Color $e[0] $e[1]), [single]$e[2]); $pen.LineJoin = 'Miter'; $g.DrawPolygon($pen, $pts); $pen.Dispose() }
      $tw = Get-Wide $c.text 'BoldItalic' 54; $lx, $ly = $c.label; Add-Slab $g (Get-Color $amber) $lx $ly ($tw + 52) 72; $null = Add-Text $g $c.text 'BoldItalic' 54 (Get-Color '#0b0f18') ($lx + 34) ($ly + 55) }
  }
  Save-Over $b $g ('card{0:00}' -f $i); $i++
}
"$($said.Count) captions, $($film.cards.Count) cards"