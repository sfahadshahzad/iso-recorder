# Buduje program i sklada samodzielna paczke w dist\IsoRecorder\ (zastepuje poprzednia; kod wyjscia 2 = program
# dziala z poprzedniej paczki, nowa czeka w dist\IsoRecorder.new\).
# Paczka zawiera EXE, biblioteki Qt i caly GStreamer - uruchamia sie dwuklikiem, bez instalowania czegokolwiek.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$final = "$root\dist\IsoRecorder"
$dist = "$root\dist\IsoRecorder.new"     # paczka powstaje obok i dopiero gotowa zastepuje poprzednia

& "$PSScriptRoot\build.ps1"
if ($LASTEXITCODE) { throw 'Budowanie nie powiodlo sie.' }

$qt = Get-ChildItem C:\Qt -Directory | ForEach-Object { Get-ChildItem $_.FullName -Directory -Filter 'msvc*_64' } |
    Sort-Object FullName | Select-Object -Last 1 -ExpandProperty FullName
$gst = $env:GSTREAMER_1_0_ROOT_MSVC_X86_64
if (-not $gst) { $gst = [Environment]::GetEnvironmentVariable('GSTREAMER_1_0_ROOT_MSVC_X86_64', 'Machine') }
if (-not $gst) { $gst = [Environment]::GetEnvironmentVariable('GSTREAMER_1_0_ROOT_MSVC_X86_64', 'User') }
if (-not $gst) { $gst = "$env:LOCALAPPDATA\Programs\gstreamer\1.0\msvc_x86_64" }
$gst = $gst.TrimEnd('\')
if (-not (Test-Path "$gst\bin\gstreamer-1.0-0.dll")) { throw "Nie znaleziono GStreamera w $gst" }

if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
New-Item -ItemType Directory -Force $dist, "$dist\gstreamer-1.0", "$dist\gio\modules" | Out-Null

Copy-Item "$root\build\IsoRecorder.exe" $dist
& "$qt\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw --no-compiler-runtime "$dist\IsoRecorder.exe" | Out-Null
if ($LASTEXITCODE) { throw 'windeployqt nie powiodl sie.' }

# Biblioteki Visual C++ obok programu. Instalator redystrybucyjny nie byl uruchamiany, wiec na komputerze ze starszym
# pakietem program konczyl sie zaraz po ekranie powitalnym.
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
$crt = Get-ChildItem "$vs\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory | Sort-Object FullName | Select-Object -Last 1
if (-not $crt) { throw 'Nie znaleziono bibliotek Visual C++ (VC\Redist) w instalacji Visual Studio.' }
Copy-Item "$($crt.FullName)\*.dll" $dist

Copy-Item "$gst\bin\*.dll" $dist
Copy-Item "$gst\lib\gstreamer-1.0\*.dll" "$dist\gstreamer-1.0"
$scanner = Get-ChildItem $gst -Recurse -Filter 'gst-plugin-scanner.exe' | Select-Object -First 1
if ($scanner) { Copy-Item $scanner.FullName $dist }
if (Test-Path "$gst\lib\gio\modules") { Copy-Item "$gst\lib\gio\modules\*.dll" "$dist\gio\modules" }

# Paczka ma zawierac tylko skladniki na licencjach LGPL / BSD / MIT / MPL / Apache (THIRD-PARTY-NOTICES.md; biblioteki
# uruchomieniowe GCC maja wyjatek runtime). Wtyczki GPL z instalacji GStreamera nie sa programowi
# potrzebne (enkodery: NVENC, Quick Sync, AMF, Media Foundation, OpenH264), wiec nie trafiaja do paczki.
$gpl = 'gsta52dec.dll', 'gstdtsdec.dll', 'gstdvdread.dll', 'gstresindvd.dll', 'gstx264.dll', 'gstx265.dll'
foreach ($f in $gpl) { Remove-Item "$dist\gstreamer-1.0\$f" -ErrorAction SilentlyContinue }
foreach ($f in 'x264-*.dll', 'x265.dll', 'dca-*.dll', 'dvdread-*.dll', 'dvdnav-*.dll', 'a52-*.dll') { Remove-Item "$dist\$f" -ErrorAction SilentlyContinue }
# windeployqt kopiuje systemowy ICU (od Windows 10 1903 jest w systemie) - nie rozprowadzamy plikow Windows
Remove-Item "$dist\icuuc.dll" -ErrorAction SilentlyContinue

# Kontrola po wszystkich kopiach: GStreamer nie moze nadpisac bibliotek C++ starszymi.
foreach ($f in 'msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') {
    if ((Get-Item "$dist\$f").VersionInfo.FileVersion -ne (Get-Item "$($crt.FullName)\$f").VersionInfo.FileVersion) { throw "Zla wersja $f w paczce" }
}

Copy-Item "$root\LICENSE" "$dist\LICENSE.txt"

# Licencje bibliotek (THIRD-PARTY-NOTICES.md): teksty LGPL/GPL 3.0 i spis skladnikow Qt, pliki licencji z instalacji
# GStreamera bez skladnikow, ktorych nie ma w paczce (GPL) i bez licencji narzedzi (podfoldery "bins").
Copy-Item "$root\THIRD-PARTY-NOTICES.md" $dist
New-Item -ItemType Directory -Force "$dist\licenses\qt", "$dist\licenses\gstreamer" | Out-Null
Copy-Item "$root\licenses\*.txt" "$dist\licenses"
Copy-Item "$root\licenses\*.txt" "$dist\licenses\qt"
foreach ($m in 'qtbase', 'qtsvg') { Copy-Item (Get-ChildItem "$qt\sbom" -Filter "$m-*.spdx" | Where-Object Name -notlike '*source*').FullName "$dist\licenses\qt" }
$skip = 'x264', 'x265', 'a52dec', 'libdca', 'libdvdnav', 'libdvdread', 'pkg-config'
foreach ($d in Get-ChildItem "$gst\share\licenses" -Directory | Where-Object Name -notin $skip) {
    $files = @(Get-ChildItem $d.FullName -File)
    if (-not $files.Count) { continue }
    New-Item -ItemType Directory -Force "$dist\licenses\gstreamer\$($d.Name)" | Out-Null
    Copy-Item $files.FullName "$dist\licenses\gstreamer\$($d.Name)"
}
Copy-Item "$gst\share\versions.txt" "$dist\licenses\gstreamer"
foreach ($need in 'qt\LGPL-3.0.txt', 'gstreamer\ffmpeg', 'gstreamer\gstreamer-1.0', 'gstreamer\dav1d') {
    if (-not (Test-Path "$dist\licenses\$need")) { throw "Brak licencji w paczce: $need" }
}

# Zdalne sterowanie: dokumentacja i modul Bitfocus Companion (paczka powstaje poleceniem npm run package w companion\isorecorder)
New-Item -ItemType Directory -Force "$dist\docs", "$dist\companion" | Out-Null
Copy-Item "$root\docs\Remote-Control.md", "$root\docs\User-Guide.md" "$dist\docs"
New-Item -ItemType Directory -Force "$dist\docs\screens" | Out-Null
Copy-Item "$root\docs\screens\ltc-*.png" "$dist\docs\screens"   # obrazki z User-Guide
$module = Get-ChildItem "$root\companion\isorecorder\isorecorder-*.tgz" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
if ($module) { Copy-Item $module.FullName "$dist\companion" } else { Write-Warning 'Brak companion\isorecorder\isorecorder-*.tgz - uruchom npm run package w tym katalogu.' }

$version = (Select-String -Path "$root\CMakeLists.txt" -Pattern 'APP_VERSION_SHORT "([^"]+)"').Matches[0].Groups[1].Value
Set-Content "$dist\WERSJA.txt" "ISO Recorder $version`r`nZbudowano: $(Get-Date -Format 'yyyy-MM-dd HH:mm')" -Encoding utf8
$size = (Get-ChildItem $dist -Recurse -File | Measure-Object Length -Sum).Sum

# Podmiana poprzedniej paczki. Gdy program z niej wlasnie dziala, niczego nie ruszamy - nowa paczka zostaje obok.
$running = @(Get-Process IsoRecorder -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($final, [StringComparison]::OrdinalIgnoreCase) })
if ($running.Count) {
    "Paczka: $dist  (wersja $version, $([math]::Round($size / 1MB)) MB)"
    "UWAGA: program dziala z $final - poprzednia paczka nie zostala podmieniona. Zamknij program i uruchom skrypt ponownie."
    exit 2
}
if (Test-Path $final) {
    # Czyscimy zawartosc, nie sam katalog - bywa otwarty w Eksploratorze i wtedy nie da sie go usunac.
    Get-ChildItem $final -Force | Remove-Item -Recurse -Force
} else {
    New-Item -ItemType Directory -Force $final | Out-Null
}
Get-ChildItem $dist -Force | Move-Item -Destination $final
Remove-Item $dist -Recurse -Force
"Paczka: $final  (wersja $version, $([math]::Round($size / 1MB)) MB)"
