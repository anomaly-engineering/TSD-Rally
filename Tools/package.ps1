# Makes the standalone game in C:\Users\<you>\TSDRally\Game. Close the game first; the editor should be closed too.
$root = [IO.Path]::GetFullPath("$PSScriptRoot\.."); $stage = "$root\Saved\Package"
& "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$root\TSDRally.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -archive "-archivedirectory=$stage" -nodebuginfo -utf8output -unattended -map=/Engine/Maps/Entry *> "$root\Saved\Logs\package.log"
if ($LASTEXITCODE -ne 0) { "packaging failed, exit $LASTEXITCODE"; Select-String "$root\Saved\Logs\package.log" -Pattern 'Error:|ERROR|BUILD FAILED' | Select-Object -First 15 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(300, $_.Line.Length)) }; exit 1 }
$from = "$stage\Windows"; $to = "$root\Game"
# The player's settings live beside the game and stay when it is replaced.
robocopy $from $to /MIR /XD "$to\TSDRally\Saved" /XF dirtrally2.exe /NFL /NDL /NJH /NJS /NP | Out-Null
# SimHub finds the game by the name of its program, so the program carries the name of the rally game whose telemetry it speaks.
$bin = "$to\TSDRally\Binaries\Win64"; Move-Item "$bin\TSDRally.exe" "$bin\dirtrally2.exe" -Force; Remove-Item "$to\TSDRally.exe" -Force -ErrorAction SilentlyContinue
# The films also lie right beside the game, to watch or pass on without starting anything.
foreach ($name in 'How to play', 'Intro') { $film = "$to\TSDRally\Content\Rally\Film\TSD Rally - $name.mp4"; if (Test-Path $film) { Copy-Item $film $to -Force } else { "no film '$name' in this build: make it with Tools\film\film.ps1 or Tools\film_intro\film.ps1 first" } }
"done: $bin\dirtrally2.exe"; "$([Math]::Round((Get-ChildItem $to -Recurse -File | Measure-Object Length -Sum).Sum / 1GB, 2)) GB"
exit 0
