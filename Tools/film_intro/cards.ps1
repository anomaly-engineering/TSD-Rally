# Draws the words that lie over the pictures, in the fonts and colours of the how-to-play film. One clear picture each, laid out on 1920 by 1080 and drawn at the film's own size.
param([string]$work)
Add-Type -AssemblyName System.Drawing
$film = Get-Content "$PSScriptRoot\film.json" -Raw -Encoding utf8 | ConvertFrom-Json; $out = "$work\over"; $null = New-Item -ItemType Directory -Force $out; Remove-Item "$out\*.png" -ErrorAction SilentlyContinue
$sets = @{}; foreach ($n in 'Medium', 'SemiBold', 'BoldItalic') { $c = [Drawing.Text.PrivateFontCollection]::new(); $c.AddFontFile([IO.Path]::GetFullPath("$PSScriptRoot\..\..\Content\Rally\Fonts\BarlowCondensed-$n.ttf")); $sets[$n] = $c }
function Get-Color([string]$h, [int]$a = 255) { [Drawing.Color]::FromArgb($a, [Drawing.ColorTranslator]::FromHtml($h)) }
$navy, $amber, $white = '#131c2e', '#f39a1b', '#e9e8e3'; $lean = .22
# rim: how much wider than the picture a card is on each side, so that no edge shows while it slides in
function New-Over([int]$rim = 0) { $k = $film.size[0] / 1920; $b = [Drawing.Bitmap]::new([int]((1920 + 2 * $rim) * $k), [int]((1080 + 2 * $rim) * $k), [Drawing.Imaging.PixelFormat]::Format32bppArgb); $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.Clear([Drawing.Color]::Transparent); $g.ScaleTransform($film.size[0] / 1920, $film.size[1] / 1080); $g.TranslateTransform($rim, $rim); $b, $g }
function New-Words([string]$t, [string]$face, $size) { $fam = $sets[$face].Families[0]; $st = foreach ($q in 'Regular', 'Bold', 'Italic', 'Bold, Italic') { if ($fam.IsStyleAvailable([Drawing.FontStyle]$q)) { $q; break } }; if ($face -eq 'BoldItalic') { $st = 'Bold, Italic' }; $p = [Drawing.Drawing2D.GraphicsPath]::new(); $p.AddString($t, $fam, [int][Drawing.FontStyle]$st, [single]$size, [Drawing.PointF]::new(0, 0), [Drawing.StringFormat]::GenericTypographic); $p }
function Get-Wide([string]$t, $face, $size) { $p = New-Words ($t -replace ' ', 'i') $face $size; $w = $p.GetBounds().Width; $p.Dispose(); $w }
# The left end, the middle or the right end (align 0, .5, 1) at x; base is the line the letters stand on.
function Add-Text($g, [string]$t, $face, $size, $c, $x, $base, $align = 0, $shadow = 0) {
  $p = New-Words $t $face $size; $r = $p.GetBounds(); $h = New-Words 'H' $face $size; $foot = $h.GetBounds().Bottom; $h.Dispose(); $m = [Drawing.Drawing2D.Matrix]::new(); $m.Translate([single]($x - $r.X - $r.Width * $align), [single]($base - $foot)); $p.Transform($m)
  if ($shadow) { for ($k = 5; $k -ge 1; $k--) { $pen = [Drawing.Pen]::new((Get-Color '#05080e' ([int]($shadow / 5))), [single]($k * $size * .035)); $pen.LineJoin = 'Round'; $g.DrawPath($pen, $p); $pen.Dispose() } }
  $q = [Drawing.SolidBrush]::new($c); $g.FillPath($q, $p); $q.Dispose(); $p.Dispose(); $r.Width }
function Add-Slab($g, $c, $x, $y, $w, $h) { $k = $h * $lean; $q = [Drawing.SolidBrush]::new($c); $g.FillPolygon($q, [Drawing.PointF[]]@([Drawing.PointF]::new($x + $k, $y), [Drawing.PointF]::new($x + $w + $k, $y), [Drawing.PointF]::new($x + $w, $y + $h), [Drawing.PointF]::new($x, $y + $h))); $q.Dispose() }
function Save-Over($b, $g, $n) { $g.Dispose(); $b.Save("$out\$n.png", [Drawing.Imaging.ImageFormat]::Png); $b.Dispose() }

# ---- cards
$i = 0
foreach ($c in $film.cards) {
  $b, $g = New-Over $(if ($c.kind -ne 'end') { 80 } else { 0 })
  switch ($c.kind) {
    'title' { $q = [Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(-100, -60, 1600, 1200), (Get-Color '#05080e' 190), (Get-Color '#05080e' 0), 0.0); $g.FillRectangle($q, -98, -60, 1595, 1200); $q.Dispose()
      $null = Add-Text $g 'TSD RALLY' 'BoldItalic' 270 (Get-Color $white) 120 560 0 60; Add-Slab $g (Get-Color $amber) 122 606 250 16; $null = Add-Text $g 'TIME   SPEED   DISTANCE' 'SemiBold' 74 (Get-Color $white) 124 706 0 60 }
    'end' { $q = [Drawing.SolidBrush]::new((Get-Color '#05080e' 150)); $g.FillRectangle($q, 0, 0, 1920, 1080); $q.Dispose()
      $null = Add-Text $g 'TSD RALLY' 'BoldItalic' 290 (Get-Color $white) 956 560 .5 40; Add-Slab $g (Get-Color $amber) 820 606 270 16; $null = Add-Text $g $c.text 'SemiBold' 80 (Get-Color $white) 960 716 .5 40 }
    # a big word low on the left, or on the right, and under it a smaller line that says more
    'word' { $right = $c.side -eq 'right'; $x = if ($right) { 1800 } else { 110 }; $al = if ($right) { 1 } else { 0 }; $base = if ($c.sub) { 900 } else { 950 }; $size = 190; while ((Get-Wide $c.text 'BoldItalic' $size) -gt 1500) { $size -= 5 }
      $q = [Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(-100, 620, 2120, 520), (Get-Color '#05080e' 0), (Get-Color '#05080e' 150), 90.0); $g.FillRectangle($q, -100, 622, 2120, 518); $q.Dispose()
      $null = Add-Text $g $c.text 'BoldItalic' $size (Get-Color $white) $x $base $al 90; $sx = if ($right) { 1630 } else { 112 }; Add-Slab $g (Get-Color $amber) $sx ($base + 28) 170 13
      if ($c.sub) { $null = Add-Text $g $c.sub 'SemiBold' 62 (Get-Color $white) $(if ($right) { 1800 } else { 112 }) ($base + 110) $al 90 } }
  }
  Save-Over $b $g ('card{0:00}' -f $i); $i++
}
"$($film.cards.Count) cards"