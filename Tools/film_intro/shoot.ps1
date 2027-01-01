# Lets the game film the shots of a list into a folder. Needs the editor build of the game. Used by film.ps1; -every 20 takes only every 20th picture, to judge the framing.
# Keeps away while somebody plays. The weekend and the results in the pictures come from book.json, of which the game gets a copy.
param([string]$list, [string]$to, [string]$only = '', [int]$every = 1, [string]$window = '3840x2160', [int]$port = 49682, [string]$ue = "$env:USERPROFILE\Epic Games\UE_5.9", [int]$minutes = 120)
$root = [IO.Path]::GetFullPath("$PSScriptRoot\..\.."); $x, $y = $window.Split('x'); $log = "$root\Saved\Logs\film_intro.log"; $null = New-Item -ItemType Directory -Force $to, "$root\Saved\Logs"
$busy = Get-Process TSDRally, dirtrally2, UnrealEditor -ErrorAction SilentlyContinue; if ($busy) { "not now, running: $($busy.ProcessName -join ', ')"; exit 1 }
$ids = (Get-Content $list -Raw | ConvertFrom-Json).shots.id; $want = if ($only) { $only.Split(',') } else { $ids }; $book = "$to\book.json"; Copy-Item "$PSScriptRoot\book.json" $book -Force
foreach ($i in $want) { if ($ids -notcontains $i) { "no such shot: $i"; exit 1 }; if (Test-Path "$to\$i") { Remove-Item "$to\$i" -Recurse -Force }; Remove-Item "$to\$i.wav" -Force -ErrorAction SilentlyContinue; $null = New-Item -ItemType Directory -Force "$to\$i" }
$t0 = Get-Date; $p = Start-Process "$ue\Engine\Binaries\Win64\UnrealEditor.exe" -PassThru -ArgumentList "`"$root\TSDRally.uproject`" -game -RenderOffscreen -windowed -ResX=$x -ResY=$y -ForceRes -nosound -unattended -NoKeys=1 -RallyTest=$port `"-RallyEventFile=$book`" `"-RallyFilm=$list`" `"-RallyFilmTo=$to`" -RallyFilmEvery=$every $(if ($only) { "-RallyFilmOnly=$only" }) `"-abslog=$log`""
if (-not $p.WaitForExit($minutes * 60000)) { "still filming after $minutes minutes: stopping it"; Stop-Process -Id $p.Id -Force; exit 1 }
Select-String $log -Pattern 'LogRallyFilm|Fatal error|Assertion failed' | ForEach-Object { $_.Line -replace '^\[[^\]]*\]\[[^\]]*\]', '' }
$bad = $want | Where-Object { -not (Test-Path "$to\$_.wav") }; "filmed in $([Math]::Round(((Get-Date) - $t0).TotalMinutes, 1)) min"; if ($bad) { "MISSING: $bad"; exit 1 }; exit 0
