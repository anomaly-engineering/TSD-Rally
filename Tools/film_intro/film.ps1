# Makes the intro film from film.json: lays out the narration, lets the game film every shot, draws the cards, cuts it all together on the beat of the music and checks the result.
#   film.ps1                 the whole film, into Content\Rally\Film
#   film.ps1 -rough          a quick look at the cut: few pictures, small window, into Saved\FilmIntro\rough.mp4
#   film.ps1 -only crash,end films just these shots again and cuts the film anew; the others must still be there from a run with -keep
#   film.ps1 -edit           films nothing, only words, cards and cut (after a run with -keep)
# Close the game first and build the editor version (it films with that one). speak.py makes new recordings if the words change.
param([switch]$rough, [string[]]$only = @(), [switch]$edit, [switch]$keep, [string]$tools = "$env:USERPROFILE\RallyTools", [int]$port = 49682)
$root = [IO.Path]::GetFullPath("$PSScriptRoot\..\.."); $work = "$root\Saved\FilmIntro"; $py = "$tools\py\python.exe"; $t0 = Get-Date; $null = New-Item -ItemType Directory -Force $work; $env:PYTHONDONTWRITEBYTECODE = '1'
$shots = "$work\$(if ($rough) { 'rough' } else { 'shots' })"; $out = if ($rough) { "$work\rough.mp4" } else { "$root\Content\Rally\Film\TSD Rally - Intro.mp4" }; $every = if ($rough) { 12 } else { 1 }
function Step-Py { $PSNativeCommandUseErrorActionPreference = $false; & $py @args 2>&1 | ForEach-Object { "$_" } | Where-Object { $_ -notmatch 'cattrs|bl_pkg|register|_bpy_internal|remote_asset|Traceback|^\s*[~^]+|mod\.|^\s+from |^Fra:|^Saved:|^Time:|[Aa]ppend frame|render  |^$|video: |audio: ' }; if ($LASTEXITCODE) { "$($args[0]) stopped with $LASTEXITCODE"; exit 1 } }
Step-Py "$PSScriptRoot\voice.py" $work
Step-Py "$PSScriptRoot\cut.py" "$work\list.json"
if (-not $edit) { & "$PSScriptRoot\shoot.ps1" -list "$work\list.json" -to $shots -only ($only -join ',') -every $every -window $(if ($rough) { '1920x1080' } else { '3840x2160' }) -port $port; if ($LASTEXITCODE) { exit 1 } }
& "$PSScriptRoot\cards.ps1" -work $work
Step-Py "$PSScriptRoot\edit.py" $work $out $every
Step-Py "$PSScriptRoot\check.py" $out "$work\look" 16
if (-not $keep -and -not $rough) { Remove-Item $shots -Recurse -Force }
"done in $([Math]::Round(((Get-Date) - $t0).TotalMinutes, 1)) min: $out"
exit 0
