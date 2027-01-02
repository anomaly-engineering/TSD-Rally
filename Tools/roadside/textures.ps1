# The scan of slates has a ridge along its top: cuts it off, so the rows repeat. Run once after getting the scans (see README.md); the height of the picture is then 2.80 m instead of 3.
param([Parameter(Mandatory)][string]$From)
Add-Type -AssemblyName System.Drawing
$to = [IO.Path]::GetFullPath("$PSScriptRoot\..\..\Import\Roadside\Textures\roof_slates_03"); $jpg = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$q = [Drawing.Imaging.EncoderParameters]::new(1); $q.Param[0] = [Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality, [long]92)
foreach ($n in 'Diffuse', 'nor_dx', 'arm') {
  $i = [Drawing.Image]::FromFile((Resolve-Path "$From\$n.jpg")); $b = [Drawing.Bitmap]::new(2048, 2048, 'Format24bppRgb'); $g = [Drawing.Graphics]::FromImage($b); $g.InterpolationMode = 'HighQualityBicubic'
  $g.DrawImage($i, [Drawing.Rectangle]::new(0, 0, 2048, 2048), [Drawing.Rectangle]::new(0, 136, 2048, 1912), 'Pixel'); $g.Dispose(); $i.Dispose(); $b.Save("$to\roof_slates_03_$n.jpg", $jpg, $q); $b.Dispose()
}
