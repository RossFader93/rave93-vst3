# RAVE93 v0.5.1 Windows release packaging (PowerShell 5.1+)
# Use the already owner-tested CI artifact; do not replace it with a new build.
param(
    [string]$Stage = "$HOME\Documents\RAVE93_v0.5.1_Test",
    [string]$Release = "$HOME\Documents\RAVE93_v0.5.1_Release"
)
$ErrorActionPreference = "Stop"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Source = "718b21198e81b75cf15bad4d44fdf3f26f55cc53"
$Dpf = "4238e1c7f0351bbe488d79f0899c540543ac7583"
$Pugl = "5e2621d714ddf1cb0f86e852f8ba5dffe04aa3a3"
$Binary = "86b1aeac0a2eb8407845795dc7963c3a2069d792f840c5ee624ee7dfc28fdf42"
$Bank = @{
    "RAVE93_Piano_v13.pcm" = "2f9065109b1cbdb4cff55daecae361d90eecab453b14d4967607db2cd5f00080"
    "RAVE93_Piano_v16.pcm" = "7f3f87bb7c5f7f23b2c915c311cf7d208e17856e973c59c7a4064885d5527c16"
    "RAVE93_Piano_v8.pcm"  = "412755e384e492b9bac6bc14a355853c3b5df492401b29e2ec1b3b5bd2b650f3"
}
function Run-Git {
    & git @args
    if ($LASTEXITCODE -ne 0) { throw "Git operation failed" }
}
function Check-Hash([string]$File, [string]$Expected) {
    if ((Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -ne $Expected) {
        throw "Hash mismatch: $File"
    }
}
function Check-Windows([string]$Folder) {
    $b = Join-Path $Folder "RAVE93Native.vst3\Contents"
    Check-Hash (Join-Path $b "x86_64-win\RAVE93Native.vst3") $Binary
    foreach ($name in $Bank.Keys) { Check-Hash (Join-Path "$b\Resources" $name) $Bank[$name] }
    foreach ($name in @("PIANO_SAMPLE_ATTRIBUTION.txt", "Salamander-CC-BY-3.0.txt")) {
        if (!(Test-Path -LiteralPath "$b\Resources\$name" -PathType Leaf)) { throw "Missing $name" }
    }
}
Get-Command git -ErrorAction Stop | Out-Null
if (Test-Path -LiteralPath $Release) { throw "Release folder already exists; select a new -Release path." }
if ((Get-Content -LiteralPath "$Stage\BUILD_SOURCE_COMMIT.txt" -Raw).Trim() -ne $Source) {
    throw "Wrong source commit in tested artifact"
}
$deps = Get-Content -LiteralPath "$Stage\DPF_REVISION.txt"
if ($deps[0].Trim() -ne $Dpf -or ($deps -join "`n") -notmatch $Pugl) { throw "Unexpected DPF/Pugl revision" }
Check-Windows $Stage
Run-Git -C $Root cat-file -e "$Source^{commit}"
Run-Git -C $Root merge-base --is-ancestor $Source HEAD
if (Run-Git -C $Root status --porcelain) { throw "Commit the public release documentation first; working tree is not clean." }
if (!(Test-Path -LiteralPath "$Root\MACOS_TESTING.md")) { throw "Release documentation missing" }

Add-Type -AssemblyName System.IO.Compression.FileSystem
New-Item -ItemType Directory -Path $Release | Out-Null
$Win = Join-Path $Release "Windows_Package"
$Src = Join-Path $Release "Corresponding_Source"
$Tmp = Join-Path $Release "Packaging_Work"
New-Item -ItemType Directory -Path $Win,$Src,$Tmp | Out-Null
Copy-Item -Path "$Stage\*" -Destination $Win -Recurse -Force
$Docs = @("README.md","INSTALL.txt","PRESETS.md","LICENSING.md","TEST_RESULTS.txt","RELEASE_NOTES.md","PIANO_SYNDICATE.md","MACOS_TESTING.md","LICENSE")
foreach ($name in $Docs) {
    Copy-Item -LiteralPath (Join-Path $Root $name) -Destination $Win -Force
}
New-Item -ItemType Directory -Path "$Win\docs" | Out-Null
Copy-Item -LiteralPath "$Root\docs\RAVE93_v0.5.1_Piano_Cubase.webp","$Root\docs\RAVE93_v0.5.1_Mixer_Cubase.webp","$Root\docs\RAVE93_Native_v0.5.1_User_Manual.pdf" -Destination "$Win\docs"
Check-Windows $Win
Write-Host "Tested Windows bundle verified." -ForegroundColor Green

# Archive only the exact tested build source, not a later CI commit.
$baseZip = Join-Path $Tmp "source-base.zip"
Run-Git -C $Root archive --format=zip "--output=$baseZip" $Source
Expand-Archive -LiteralPath $baseZip -DestinationPath $Src
foreach ($name in $Bank.Keys) { Check-Hash (Join-Path "$Src\resources" $name) $Bank[$name] }

# Archive the precise dependencies without embedding their .git databases.
$checkout = Join-Path $Tmp "DPF"
Run-Git clone https://github.com/DISTRHO/DPF.git $checkout
Run-Git -C $checkout checkout --detach $Dpf
Run-Git -C $checkout submodule update --init --recursive
$puglDir = Join-Path $checkout "dgl\src\pugl-upstream"
if ((Run-Git -C $checkout rev-parse HEAD) -ne $Dpf) { throw "DPF revision mismatch" }
if ((Run-Git -C $puglDir rev-parse HEAD) -ne $Pugl) { throw "Pugl revision mismatch" }
$dpfZip = Join-Path $Tmp "dpf-source.zip"
$puglZip = Join-Path $Tmp "pugl-source.zip"
Run-Git -C $checkout archive --format=zip "--output=$dpfZip" HEAD
Run-Git -C $puglDir archive --format=zip "--output=$puglZip" HEAD
Expand-Archive -LiteralPath $dpfZip -DestinationPath "$Src\DPF"
Expand-Archive -LiteralPath $puglZip -DestinationPath "$Src\DPF\dgl\src\pugl-upstream"
Copy-Item -LiteralPath "$Stage\BUILD_SOURCE_COMMIT.txt","$Stage\DPF_REVISION.txt" -Destination $Src
$ReleaseDocs = Join-Path $Src "RELEASE_DOCUMENTATION"
New-Item -ItemType Directory -Path $ReleaseDocs | Out-Null
foreach ($name in $Docs) {
    Copy-Item -LiteralPath (Join-Path $Root $name) -Destination $ReleaseDocs
}
New-Item -ItemType Directory -Path "$ReleaseDocs\docs" | Out-Null
Copy-Item -LiteralPath "$Root\docs\RAVE93_v0.5.1_Piano_Cubase.webp","$Root\docs\RAVE93_v0.5.1_Mixer_Cubase.webp","$Root\docs\RAVE93_Native_v0.5.1_User_Manual.pdf" -Destination "$ReleaseDocs\docs"
Copy-Item -LiteralPath $PSCommandPath -Destination $ReleaseDocs
# Keep the source-tree files at the exact tested revision; release docs are
# supplementary in RELEASE_DOCUMENTATION, not replacements of those files.

$winZip = Join-Path $Release "RAVE93Native-v0.5.1-Windows-x64.zip"
$srcZip = Join-Path $Release "RAVE93Native-v0.5.1-complete-source.zip"
[System.IO.Compression.ZipFile]::CreateFromDirectory($Win, $winZip)
[System.IO.Compression.ZipFile]::CreateFromDirectory($Src, $srcZip)
# Extract both final archives again as a separate verification gate.
$vw = Join-Path $Tmp "Verify_Windows"
$vs = Join-Path $Tmp "Verify_Source"
Expand-Archive -LiteralPath $winZip -DestinationPath $vw
Expand-Archive -LiteralPath $srcZip -DestinationPath $vs
Check-Windows $vw
foreach ($name in $Bank.Keys) { Check-Hash (Join-Path "$vs\resources" $name) $Bank[$name] }
if ((Get-Content -LiteralPath "$vs\BUILD_SOURCE_COMMIT.txt" -Raw).Trim() -ne $Source) { throw "Source archive commit mismatch" }
if (!(Test-Path "$vs\DPF\CMakeLists.txt") -or !(Test-Path "$vs\DPF\dgl\src\pugl-upstream\src")) { throw "Missing corresponding dependency source" }
Get-FileHash -LiteralPath $winZip,$srcZip -Algorithm SHA256 | ForEach-Object {
    "$($_.Hash.ToLower())  $([System.IO.Path]::GetFileName($_.Path))"
} | Set-Content -LiteralPath "$Release\SHA256SUMS.txt" -Encoding ASCII
Get-Content "$Release\SHA256SUMS.txt"
Write-Host "Release ZIPs made and verification passed. Publish only the two ZIPs and SHA256SUMS.txt." -ForegroundColor Green
