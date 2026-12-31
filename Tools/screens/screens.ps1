# Makes the pictures of the loading screens and of the program's start from what the game filmed. First: film\shoot.ps1 -list screens\screens.json -to Saved\Screens -every 6 -window 5120x1440
# Then run screens_import.py in the editor to turn the pictures into textures.
param([string]$from = "$PSScriptRoot\..\..\Saved\Screens")
Add-Type -AssemblyName System.Drawing; $root = [IO.Path]::GetFullPath("$PSScriptRoot\..\.."); $from = [IO.Path]::GetFullPath($from); $out = "$root\Saved\Screens\ready"; $null = New-Item -ItemType Directory -Force $out, "$root\Content\Splash"
$pick = [ordered]@{ Gravel = 2; Tarmac = 2; Snow = 6; Mixed = 6; Start = 6; Rain = 2; Desert = 6; Mountain = 6 }
$jpg = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'; $q = [Drawing.Imaging.EncoderParameters]::new(1); $q.Param[0] = [Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality, [long]93)
foreach ($n in $pick.Keys) { $p = [Drawing.Image]::FromFile("$from\$($n.ToLower())\$('{0:00000}' -f $pick[$n]).png"); $p.Save("$out\$n.jpg", $jpg, $q); $p.Dispose() }
# ---- the small window Windows shows while the program starts
function Get-Color([string]$h, [int]$a = 255) { [Drawing.Color]::FromArgb($a, [Drawing.ColorTranslator]::FromHtml($h)) }
$fonts = @{}; foreach ($n in 'SemiBold', 'BoldItalic') { $c = [Drawing.Text.PrivateFontCollection]::new(); $c.AddFontFile("$root\Content\Rally\Fonts\BarlowCondensed-$n.ttf"); $fonts[$n] = $c }
function Add-Text($g, $t, $face, $size, $c, $x, $base) {
  $fam = $fonts[$face].Families[0]; $st = if ($face -eq 'BoldItalic') { 'Bold, Italic' } else { 'Regular', 'Bold' | Where-Object { $fam.IsStyleAvailable([Drawing.FontStyle]$_) } | Select-Object -First 1 }
  $p = [Drawing.Drawing2D.GraphicsPath]::new(); $p.AddString($t, $fam, [int][Drawing.FontStyle]$st, [single]$size, [Drawing.PointF]::new(0, 0), [Drawing.StringFormat]::GenericTypographic); $r = $p.GetBounds(); $m = [Drawing.Drawing2D.Matrix]::new(); $m.Translate([single]($x - $r.X), [single]($base - $r.Bottom)); $p.Transform($m); $b = [Drawing.SolidBrush]::new($c); $g.FillPath($b, $p); $b.Dispose(); $p.Dispose() }
$w = 1120; $h = 630; $b = [Drawing.Bitmap]::new($w, $h, 'Format24bppRgb'); $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'
$p = [Drawing.Image]::FromFile("$out\Tarmac.jpg"); $cut = 2240; $g.DrawImage($p, [Drawing.Rectangle]::new(0, 0, $w, $h), 1690, 60, $cut, ($cut * 9 / 16), 'Pixel'); $p.Dispose()
$q = [Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(0, 249, $w, 382), (Get-Color '#05080e' 0), (Get-Color '#05080e' 245), 90.0); $q.WrapMode = 'TileFlipXY'; $g.FillRectangle($q, 0, 250, $w, 380)
Add-Text $g 'TSD RALLY' 'BoldItalic' 150 (Get-Color '#f4f3ee') 44 548; $s = [Drawing.SolidBrush]::new((Get-Color '#f39a1b')); $g.FillPolygon($s, [Drawing.PointF[]]@([Drawing.PointF]::new(48, 570), [Drawing.PointF]::new(176, 570), [Drawing.PointF]::new(174, 579), [Drawing.PointF]::new(46, 579))); Add-Text $g 'TIME   SPEED   DISTANCE' 'SemiBold' 30 (Get-Color '#d5dae2') 194 585
$g.Dispose(); foreach ($n in 'Splash', 'EdSplash') { $b.Save("$root\Content\Splash\$n.bmp", [Drawing.Imaging.ImageFormat]::Bmp) }; $b.Dispose(); Get-ChildItem $out, "$root\Content\Splash" | ForEach-Object { "$($_.Name) $([Math]::Round($_.Length / 1KB)) KB" }
