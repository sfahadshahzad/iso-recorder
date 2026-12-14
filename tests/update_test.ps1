# Test informacji o nowej wersji (kropka na przycisku menu), bez laczenia z siecia.
# 1. --update-selftest: porownanie wersji i odczyt listy wydan.
# 2. Lista wydan z pliku: tryb "stable" pomija wydanie testowe, tryb "all" je widzi, "off" niczego nie sprawdza.
# 3. Brak listy (jak bez internetu): zadnego wyniku i zadnego wpisu w logu poza startem programu.
# 4. Zwykly tryb testowy (bez --update-feed) niczego nie sprawdza.
# Wstrzymania sprawdzania podczas nagrywania ten test nie obejmuje.
# Uzycie:  tests\update_test.ps1 [-Exe build\IsoRecorder.exe]
# Kod wyjscia 0 = wszystko poprawne.
param([string]$Exe)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if (-not $Exe) { $Exe = "$root\build\IsoRecorder.exe" }
if ($Exe -like "*\build\*") {
    $qt = Get-ChildItem C:\Qt -Directory | ForEach-Object { Get-ChildItem $_.FullName -Directory -Filter 'msvc*_64' } |
        Sort-Object FullName | Select-Object -Last 1 -ExpandProperty FullName
    $gst = $env:GSTREAMER_1_0_ROOT_MSVC_X86_64
    if (-not $gst) { $gst = "$env:LOCALAPPDATA\Programs\gstreamer\1.0\msvc_x86_64" }
    $env:PATH = "$qt\bin;$($gst.TrimEnd('\'))\bin;$env:PATH"
}
$dir = Join-Path $env:TEMP "isorec_update_$(Get-Date -Format 'HHmmss')"
New-Item -ItemType Directory $dir | Out-Null
$savedProfile = $env:ISOREC_PROFILE
$env:ISOREC_PROFILE = 'updatetest'
$reg = 'HKCU:\Software\IsoRecorder-updatetest'
$key = "$reg\IsoRecorder\update"
$fail = 0

function Check($name, $ok) {
    "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'BLAD' }), $name
    if (-not $ok) { $script:fail++ }
}
function Run($arguments, $out) {
    $p = if ($out) { Start-Process $Exe -ArgumentList $arguments -PassThru -RedirectStandardOutput $out }
         else { Start-Process $Exe -ArgumentList $arguments -PassThru }
    $null = $p.Handle
    if (-not $p.WaitForExit(60000)) { $p.Kill(); throw 'Program nie zakonczyl sie w oczekiwanym czasie.' }
    return $p.ExitCode
}
# Nowy profil z podanym trybem, jedno uruchomienie; zwraca wartosci zapisane przez program.
function Probe($mode, $extra) {
    Remove-Item $reg -Recurse -Force -Confirm:$false -ErrorAction SilentlyContinue
    if ($mode) { New-Item $key -Force | Out-Null; Set-ItemProperty $key mode $mode }
    $null = Run (@('--demo', 1, '--lang', 'en', '--dump-log', "$dir\log.txt", '--screenshot', "$dir\shot.png") + $extra)
    return Get-ItemProperty $key -ErrorAction SilentlyContinue
}

try {
    $code = Run @('--update-selftest') "$dir\selftest.txt"
    Check "samokontrola ($code bledow)" ($code -eq 0)

    $list = "$dir\feed.json"
    [IO.File]::WriteAllText($list, '[{"tag_name":"v99.3","prerelease":true},{"tag_name":"v99.2"},{"tag_name":"v1.0"}]')
    $feed = @('--update-feed', ('file:///' + ($list -replace '\\', '/')))
    $r = Probe '' $feed
    Check "domyslnie wersja stabilna ($($r.found))" ($r.found -eq '99.2' -and $r.checkedUtc)
    Check 'wpis w logu zdarzen' ((Get-Content "$dir\log.txt" -Raw) -match 'Version 99\.2 is available')
    Check "takze testowe ($((Probe 'all' $feed).found))" ((Get-ItemProperty $key).found -eq '99.3')
    Check 'wylaczone: bez sprawdzania' (-not (Probe 'off' $feed).checkedUtc)

    $r = Probe '' @('--update-feed', 'file:///C:/isorec-no-such-file.json')
    Check 'bez listy: brak wyniku' (-not $r.found -and -not $r.checkedUtc)
    Check 'bez listy: cicho w logu' (@(Get-Content "$dir\log.txt").Count -eq 1)

    Check 'tryb testowy bez --update-feed: bez sprawdzania' (-not (Probe '' @()).checkedUtc)
} finally {
    Remove-Item $reg -Recurse -Force -Confirm:$false -ErrorAction SilentlyContinue
    Remove-Item "$env:LOCALAPPDATA\IsoRecorder-updatetest" -Recurse -Force -Confirm:$false -ErrorAction SilentlyContinue
    $env:ISOREC_PROFILE = $savedProfile
}
"Wynik: bledow $fail"
if (-not $fail) { Remove-Item $dir -Recurse -Force } else { "Pliki testu: $dir" }
exit $fail
