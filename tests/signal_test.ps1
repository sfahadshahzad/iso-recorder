# Stan sygnalu wejscia, etykieta formatu IN / REC i petla restartow. Dziala bez karty DeckLink: --fake-deck podstawia
# obraz testowy 1080i50 i udawany stan "signal". Prawdziwej karty ten test nie sprawdza.
#   A. zanik sygnalu w trakcie nagrania: komunikaty, opis nagrania, nagranie trwa w jednym pliku
#   B. start nagrania bez sygnalu: alarm i wpis w opisie nagrania
#   C. niezgodny format pikseli: jeden blad, bez ponawiania, plik zamkniety poprawnie
#   D. zrodlo pada tuz po kazdym starcie: coraz dluzsze przerwy, bez nowego pliku przy kazdej probie
#   E. pojedyncza awaria: nagrywanie wraca od razu po restarcie (jak dotad)
#   F. klikniecie etykiety formatu: przelacza widok, nie zmienia kanalu aktywnego ani zaznaczenia
# Uzycie:  tests\signal_test.ps1 [-Exe build\IsoRecorder.exe]
# Kod wyjscia = liczba bledow.
param([string]$Exe = '')
$ErrorActionPreference = 'Continue'
$root = Split-Path $PSScriptRoot
if (-not $Exe) { $Exe = "$root\build\IsoRecorder.exe" }
$gstBin = "$env:LOCALAPPDATA\Programs\gstreamer\1.0\msvc_x86_64\bin"
$saved = $env:PATH
$errors = 0
function Check([string]$what, [bool]$ok, [string]$got = '') {
    if ($ok) { "ok    $what  $got" } else { "BLAD  $what  $got"; $script:errors++ }
}
function Run([string[]]$extra, [int]$limit) {
    $base = Join-Path $env:TEMP "isorec_signal_$(Get-Random)"
    New-Item -ItemType Directory "$base\rec" | Out-Null
    if ($Exe -like '*\build\*') { $env:PATH = "C:\Qt\6.10.3\msvc2022_64\bin;$gstBin;$saved" }
    $env:ISOREC_PROFILE = 'signaltest'
    $a = @('--demo', 1, '--lang', 'en', '--input', 'decklink', '--fake-deck', '--out', "`"$base\rec`"", '--dump-log', "`"$base\log.txt`"") + $extra
    $p = Start-Process $Exe -ArgumentList $a -PassThru -RedirectStandardOutput "$base\out.txt"
    $env:PATH = $saved; $env:ISOREC_PROFILE = $null
    $sw = [Diagnostics.Stopwatch]::StartNew()
    while (-not $p.HasExited -and $sw.Elapsed.TotalSeconds -lt $limit) { Start-Sleep -Milliseconds 300 }
    if (-not $p.HasExited) { $p.Kill(); $script:errors++; Write-Host 'BLAD  program nie zakonczyl sie sam' }
    $base
}
function Log([string]$base, [string]$text) { @(Get-Content "$base\log.txt" -Encoding utf8 -ErrorAction SilentlyContinue | Select-String -SimpleMatch $text).Count }
function Sidecars([string]$base) { @(Get-ChildItem "$base\rec" -Filter *.json | Sort-Object Name | ForEach-Object { Get-Content $_.FullName -Raw -Encoding utf8 | ConvertFrom-Json }) }
function Files([string]$base) { @(Get-ChildItem "$base\rec" -Filter *.mkv).Count }

'--- A. zanik sygnalu na 3 s w trakcie nagrania'
$b = Run @('--rec-test', 12, '--fake-deck-loss', 7, 3) 60
$j = @(Sidecars $b)
Check 'komunikat o braku sygnalu i o powrocie' ((Log $b 'no input signal') -eq 1 -and (Log $b 'signal restored') -eq 1) "($(Log $b 'no input signal') / $(Log $b 'signal restored'))"
Check 'nagranie trwa w jednym pliku i jest poprawne' ((Files $b) -eq 1 -and $j.Count -eq 1 -and $j[0].clean)
Check 'opis nagrania: 1 zanik, ok. 3 s' ($j[0].signalLosses -eq 1 -and $j[0].signalLostMs -ge 1900 -and $j[0].signalLostMs -le 4200) "($($j[0].signalLosses), $($j[0].signalLostMs) ms)"
Remove-Item $b -Recurse -Force

'--- B. nagranie rozpoczete bez sygnalu'
$b = Run @('--rec-test', 6, '--fake-deck-loss', 1, 0) 50
$j = @(Sidecars $b)
Check 'alarm w logu' ((Log $b 'no input signal') -eq 1) "($(Log $b 'no input signal'))"
Check 'opis nagrania mowi o braku sygnalu przez caly czas' ($j.Count -eq 1 -and $j[0].signalLosses -eq 1 -and $j[0].signalLostMs -ge 4500) "($($j[0].signalLosses), $($j[0].signalLostMs) ms)"
Remove-Item $b -Recurse -Force

'--- C. niezgodny format pikseli w trakcie nagrania'
$b = Run @('--rec-test', 25, '--deck-error-at', 8) 70
Check 'jeden blad zrodla, z opisem co zrobic' ((Log $b 'source error') -eq 1 -and (Log $b 'pixel format') -eq 1) "($(Log $b 'source error'))"
Check 'bez ponawiania startu' ((Log $b 'restarting the source') -eq 0) "($(Log $b 'restarting the source'))"
Check 'jeden plik' ((Files $b) -eq 1) "($(Files $b))"
Remove-Item $b -Recurse -Force

'--- D. zrodlo pada tuz po kazdym starcie (55 s)'
$b = Run @('--rec-test', 55, '--deck-error-every', 4, '--deck-error-text', 'test-failure') 110
$n = Log $b 'restarting the source'
Check 'przerwy rosna: 2-4 proby zamiast ok. 8' ($n -ge 2 -and $n -le 4) "($n)"
Check 'najwyzej 2 pliki, nie jeden na probe' ((Files $b) -ge 1 -and (Files $b) -le 2) "($(Files $b))"
Remove-Item $b -Recurse -Force

'--- E. pojedyncza awaria: nagrywanie wraca od razu'
$b = Run @('--rec-test', 22, '--deck-error-at', 8, '--deck-error-text', 'test-failure') 70
Check 'jedno ponowienie i dwa pliki' ((Log $b 'restarting the source') -eq 1 -and (Files $b) -eq 2) "($(Log $b 'restarting the source'), $(Files $b))"
Remove-Item $b -Recurse -Force

'--- F. klikniecie etykiety formatu'
$b = Run @('--click-format', 3, '--quit-after', 5) 40
$out = Get-Content "$b\out.txt" -Raw
Check 'przelacza na format wejscia, zaznaczenie bez zmian' ($out -match 'click: input=1 selection-kept=1') "($("$out".Trim()))"
Remove-Item $b -Recurse -Force

Remove-Item 'HKCU:\Software\IsoRecorder-signaltest' -Recurse -Force -ErrorAction SilentlyContinue
"bledy: $errors"
exit $errors
