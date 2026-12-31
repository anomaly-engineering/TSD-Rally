# Writes the scenery lists and the game class into the Config files. Run again after changing a list here.
$cfg = [IO.Path]::GetFullPath("$PSScriptRoot\..\Config")
$utf = [Text.UTF8Encoding]::new($false)
function Get-Mesh($folder, $name) { "/Game/Scan/Models/$folder/$folder/StaticMeshes/$name.$name" }
function Get-Line($list, $folder, $name, $size, $weight, $sink, $snow) { "+$list=(Mesh=`"$(Get-Mesh $folder $name)`",Size=$size,Weight=$weight,Sink=$sink,bSnow=$($snow ? 'True' : 'False'))" }
$out = [Collections.Generic.List[string]]::new()
$out.Add('[/Script/TSDRally.RallyWorld]')
$out.Add('RoadMaterial=/Game/Rally/Materials/M_Ground.M_Ground')
$out.Add('LandMaterial=/Game/Rally/Materials/M_Ground.M_Ground')
$out.Add('GrassReach=60'); $out.Add('GrassDensity=24')
# Whatever big trees have been imported, by their own size.
$models = "$PSScriptRoot\..\Content\Scan\Models"
foreach ($t in @(@('pine_tree_01', 3), @('fir_tree_01', 4))) {
  $found = @(Get-ChildItem "$models\$($t[0])" -Recurse -Filter *.uasset -ErrorAction SilentlyContinue | Where-Object { $_.DirectoryName -like '*StaticMeshes' })
  foreach ($m in $found) { $out.Add((Get-Line 'Trees' $t[0] $m.BaseName 0 ($t[1] / $found.Count) 0.08 $true)) }
}
$out.Add((Get-Line 'Trees' 'tree_small_02' 'tree_small_02' 6.5 0.8 0.05 $false))
foreach ($k in 'a', 'b', 'c') { $out.Add((Get-Line 'Saplings' 'fir_sapling_medium' "fir_sapling_medium_${k}_LOD0" 3.6 1 0.03 $true)); $out.Add((Get-Line 'Saplings' 'fir_sapling' "fir_sapling_$k" 0 1.5 0.02 $true)) }
$out.Add((Get-Line 'Saplings' 'tree_small_02' 'tree_small_02' 3.9 2.2 1.25 $false))
$out.Add((Get-Line 'Rocks' 'boulder_01' 'boulder_01' 1.3 1 0.25 $true)); $out.Add((Get-Line 'Rocks' 'rock_07' 'rock_07' 0.8 1.4 0.15 $true)); $out.Add((Get-Line 'Rocks' 'tree_stump_01' 'tree_stump_01' 0.6 0.5 0.05 $true))
foreach ($k in '01', '02', '03', '04', '05', '06') { $out.Add((Get-Line 'Stones' 'rock_moss_set_01' "rock_moss_set_01_rock$k" 0.16 1 0.03 $true)) }
foreach ($k in '07', '08', '09', '10', '11', '12', '13') { $out.Add((Get-Line 'Stones' 'rock_moss_set_02' "rock_moss_set_02_rock$k" 0.13 1 0.03 $true)) }
foreach ($k in 'a', 'b', 'c', 'd') { $out.Add((Get-Line 'Under' 'fern_02' "fern_02_$k" 0 2.2 0.01 $false)); $out.Add((Get-Line 'Under' 'shrub_02' "shrub_02_$k" 0 0.8 0.02 $true)) }
$out.Add((Get-Line 'Under' 'shrub_04' 'shrub_04' 0 1.6 0.02 $false))
foreach ($k in 'a', 'b', 'c') { $out.Add((Get-Line 'Under' 'dry_branches_medium_01' "dry_branches_medium_01_$k" 0 0.35 0 $true)); $out.Add((Get-Line 'Grass' 'grass_medium_01' "grass_medium_01_large_${k}_LOD0" 0.27 1.6 0.02 $false)); $out.Add((Get-Line 'Grass' 'grass_medium_01' "grass_medium_01_mid_${k}_LOD0" 0.36 1.6 0.02 $false)) }
$out.Add((Get-Line 'Grass' 'grass_medium_01' 'grass_medium_01_tall_a_LOD0' 0.55 0.5 0.02 $true))
foreach ($k in 'a', 'c', 'e') { $out.Add((Get-Line 'Grass' 'grass_medium_02' "grass_medium_02_$k" 0.30 1.6 0.02 $false)) }
$out.Add((Get-Line 'Grass' 'dandelion_01' 'dandelion_01_a_LOD0' 0 0.10 0.01 $false))
$out.Add('')
$out.Add('[/Script/UnrealEd.ProjectPackagingSettings]')
$out.Add('+DirectoriesToAlwaysStageAsNonUFS=(Path="Rally/Fonts")
+DirectoriesToAlwaysStageAsNonUFS=(Path="Rally/Voice")
+DirectoriesToAlwaysCook=(Path="/Game/Rally")
+DirectoriesToAlwaysCook=(Path="/Engine/EngineSky/VolumetricClouds")
+DirectoriesToAlwaysCook=(Path="/Engine/BasicShapes")')
$out.Add('+DirectoriesToAlwaysCook=(Path="/Game/Scan/Models")')

$game = [IO.File]::ReadAllText("$cfg\DefaultGame.ini"); $cut = $game.IndexOf('[/Script/TSDRally.RallyWorld]'); if ($cut -ge 0) { $game = $game.Substring(0, $cut) }
[IO.File]::WriteAllText("$cfg\DefaultGame.ini", $game.TrimEnd() + "`r`n`r`n" + ($out -join "`r`n") + "`r`n", $utf)
$eng = [IO.File]::ReadAllText("$cfg\DefaultEngine.ini"); if ($eng -notmatch 'GlobalDefaultGameMode') { $eng = $eng.Replace('EditorStartupMap=/Engine/Maps/Entry', "EditorStartupMap=/Engine/Maps/Entry`r`nGlobalDefaultGameMode=/Script/TSDRally.RallyGame"); [IO.File]::WriteAllText("$cfg\DefaultEngine.ini", $eng, $utf) }
"$($out.Count) lines; trees: $(@($out | Where-Object { $_ -like '+Trees*' }).Count)"
