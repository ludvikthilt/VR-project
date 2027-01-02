# mesurer.ps1 - série de mesures du temps d'image (S4), sur sa propre machine, secteur branché.
#   pwsh -File mesurer.ps1            (depuis la racine du dépôt, après « jenga build --config Release »)
# Six réglages du MÊME exécutable (« avant » = shaders d'origine repris de Git), deux passes en ordre inverse, tête figée, 120 images d'échauffement + 600 mesurées.
# Écrit docs/MESURES_S4_<machine>.md. S'arrête si l'application tourne sur une puce intégrée.
param([int]$Passes = 2, [int]$MaxS = 60)
$racine = $PSScriptRoot; $travail = Join-Path $racine "VR-project"
$exe = Join-Path $travail "Build\Bin\Release-Windows\VR-project\VR-project.exe"
if (-not (Test-Path $exe)) { Write-Error "Exécutable absent : lancez « jenga build --config Release » dans VR-project."; exit 1 }
$reglages = @(
    @{ nom = "avant : shaders du moteur";   ancien = $true;  var = @{} },
    @{ nom = "avant, un seul œil (mono)";   ancien = $true;  var = @{ VR_MONO_TEST = "1" } },
    @{ nom = "avant, sans le décor";        ancien = $true;  var = @{ VR_SANS_DECOR = "1" } },
    @{ nom = "après : shaders allégés";     ancien = $false; var = @{} },
    @{ nom = "après, un seul œil (mono)";   ancien = $false; var = @{ VR_MONO_TEST = "1" } },
    @{ nom = "après, sans le décor";        ancien = $false; var = @{ VR_SANS_DECOR = "1" } })
# Mêmes conditions partout : vsync coupée, disposition d'origine, tête figée ; seuls les shaders changent entre avant et après.
# « Avant » : les trois shaders tels qu'au commit 1747da3, remis en place à la fin (même en cas d'erreur).
$dossier = "VR-project/Resources/NKRenderer/Shaders"
$shaders = "PBR/NkSL/pbr.frag.nksl", "Include/NkShadowAtlas.glsli", "Include/NkVoxelAO.glsli"
$neufs = @{}; $anciens = @{}
foreach ($f in $shaders) {
    $neufs[$f] = [IO.File]::ReadAllBytes("$racine/$dossier/$f"); $tmp = New-TemporaryFile
    cmd /c "git -C `"$racine`" show 1747da3:$dossier/$f > `"$tmp`" 2>nul"; $anciens[$f] = [IO.File]::ReadAllBytes($tmp); Remove-Item $tmp
    if ($anciens[$f].Length -lt 1000) { Write-Error "Shader d'origine introuvable dans Git : $f"; exit 4 }
}
$toutes = "VR_VSYNC", "VR_MONO_TEST", "VR_SANS_DECOR", "VR_READBACK", "VR_MEASURE_EXIT", "NK_XR_SIM_POSE"
$rapport = Join-Path $travail "mesures_image.txt"; $garde = if (Test-Path $rapport) { [IO.File]::ReadAllBytes($rapport) }
$res = @{}; $carte = ""; $secteur = ""
try {
    for ($p = 1; $p -le $Passes; $p++) {
        $ordre = 0..($reglages.Count - 1); if ($p % 2 -eq 0) { [array]::Reverse($ordre) }
        foreach ($i in $ordre) {
            $toutes | ForEach-Object { Remove-Item "Env:$_" -ErrorAction SilentlyContinue }
            $env:VR_MEASURE_EXIT = "1"; $env:NK_XR_SIM_POSE = "160,-15,0.4,1.6,-1.6"
            foreach ($k in $reglages[$i].var.Keys) { Set-Item "Env:$k" $reglages[$i].var[$k] }
            foreach ($f in $shaders) { [IO.File]::WriteAllBytes("$racine/$dossier/$f", $(if ($reglages[$i].ancien) { $anciens[$f] } else { $neufs[$f] })) }
            Remove-Item $rapport -ErrorAction SilentlyContinue
            $proc = Start-Process $exe -PassThru -WorkingDirectory $travail
            if (-not $proc.WaitForExit($MaxS * 1000)) { Stop-Process $proc -Force; Start-Sleep -Milliseconds 300 }
            if (-not (Test-Path $rapport)) { Write-Error "Pas de rapport en $MaxS s ($($reglages[$i].nom)). Secteur branché ? Fenêtre réduite ?"; exit 2 }
            $l = Get-Content $rapport
            if ($l[0] -match 'carte="([^"]*)"') { $carte = $Matches[1] }; if ($l[0] -match 'secteur=(\w+)') { $secteur = $Matches[1] }
            if ($carte -match "Intel") { Write-Error "Puce intégrée ($carte) : mesure sans valeur. Branchez le secteur et relancez."; exit 3 }
            $v = [regex]::Matches(($l -match '^TRAVAIL')[0], '\d+\.\d+') | ForEach-Object { [double]::Parse($_.Value, [Globalization.CultureInfo]::InvariantCulture) }
            if (-not $res[$i]) { $res[$i] = @() }; $res[$i] += , $v
            "passe $p  {0,-40} TRAVAIL médian {1:N2} ms" -f $reglages[$i].nom, $v[1]
        }
    }
} finally {
    foreach ($f in $shaders) { [IO.File]::WriteAllBytes("$racine/$dossier/$f", $neufs[$f]) }
    $toutes | ForEach-Object { Remove-Item "Env:$_" -ErrorAction SilentlyContinue }
    if ($garde) { [IO.File]::WriteAllBytes($rapport, $garde) }
}
$med = @{}; foreach ($i in $res.Keys) { $med[$i] = ($res[$i] | ForEach-Object { $_[1] } | Measure-Object -Average).Average }
$t = @("# Mesures S4 - $env:COMPUTERNAME", "", "Produit par ``mesurer.ps1`` le $(Get-Date -Format 'dd/MM/yyyy HH:mm'). Carte : $carte ; secteur : $secteur ; Release ; $Passes passes ; TRAVAIL en ms.", "",
    "| Réglage | Médianes des passes | Moyenne des médianes | p95 (pire passe) |", "|---|---|---|---|")
for ($i = 0; $i -lt $reglages.Count; $i++) {
    $t += "| {0} | {1} | {2:N2} | {3:N2} |" -f $reglages[$i].nom, (($res[$i] | ForEach-Object { "{0:N2}" -f $_[1] }) -join " / "), $med[$i], (($res[$i] | ForEach-Object { $_[2] } | Measure-Object -Maximum).Maximum)
}
$t += "", ("- **Optimisation, à conditions égales** : {0:N2} -> {1:N2} ms, soit {2:N1} %." -f $med[0], $med[3], (100 * ($med[3] - $med[0]) / $med[0])),
    ("- **Coût de la stéréo** (deux yeux moins un œil) : {0:N2} ms avant, {1:N2} ms après." -f ($med[0] - $med[1]), ($med[3] - $med[4])),
    ("- **Coût du décor** (avec moins sans) : {0:N2} ms avant, {1:N2} ms après." -f ($med[0] - $med[2]), ($med[3] - $med[5])), "- Budget : 13,889 ms à 72 Hz."
$sortie = Join-Path $racine "docs\MESURES_S4_$env:COMPUTERNAME.md"
[IO.File]::WriteAllLines($sortie, [string[]]$t, (New-Object Text.UTF8Encoding $false)); "", "Écrit : $sortie"; $t[4..($t.Count - 1)]
