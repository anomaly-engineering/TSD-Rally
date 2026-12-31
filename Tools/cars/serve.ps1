# Serves the export page on this PC only and saves what it sends into Import\Cars. Stops when the page is finished, or after five minutes.
$here=$PSScriptRoot; $out=[IO.Path]::GetFullPath("$here\..\..\Import\Cars"); $null=New-Item -ItemType Directory -Force $out
$l=[Net.HttpListener]::new(); $l.Prefixes.Add('http://localhost:8799/'); $l.Start(); 'ready'; $end=(Get-Date).AddMinutes(5)
while((Get-Date) -lt $end){
  $t=$l.GetContextAsync(); while(!$t.Wait(500)){ if((Get-Date) -gt $end){ $l.Stop(); 'timed out'; return } }; $c=$t.Result; $p=$c.Request.Url.AbsolutePath
  if($p -eq '/end'){  $c.Response.Close(); Start-Sleep -Milliseconds 300; break }
  if($p -match '^/put/(Car\d\d\.glb|Decal\d\.png|facts\.json)$' -and $c.Request.HttpMethod -eq 'POST'){ $f=[IO.File]::Create("$out\$($Matches[1])"); $c.Request.InputStream.CopyTo($f); $f.Close(); "$($Matches[1]) $((Get-Item "$out\$($Matches[1])").Length)" }
  elseif($p -in '/export.html','/models.js','/parts.js','/garage.js'){ $b=[IO.File]::ReadAllBytes("$here$p"); $c.Response.ContentType= if($p -like '*.js'){'text/javascript'}else{'text/html'}; $c.Response.OutputStream.Write($b,0,$b.Length) }
  else { $c.Response.StatusCode=404 }
  $c.Response.Close()
}
$l.Stop(); 'done'
