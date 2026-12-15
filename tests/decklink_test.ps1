# Test wyboru wejsc DeckLink bez karty (issue #1).
# 1. --decklink-selftest: odczyt wlasciwosci urzadzenia (typy jak we wtyczce decklink) i wybor wejscia,
#    listy pol wybieranych w interfejsie (tryb, zlacze, format pikseli, dzwiek) i powrot do "auto" dla nieznanej wartosci.
# 2. Lista kanalow: pola deckId i wlasciwosci karty przechodza przez zapis i wczytanie; lista z wersji 3.x (bez deckId)
#    zachowuje nazwe wejscia, a nieznane wartosci pol wracaja do "auto".
# Obrazu z karty ten test nie sprawdza.
# Uzycie:  tests\decklink_test.ps1 [-Exe build\IsoRecorder.exe]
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
$dir = Join-Path $env:TEMP "isorec_decklink_$(Get-Date -Format 'HHmmss')"
New-Item -ItemType Directory $dir | Out-Null

function Run($arguments, $out) {
    $p = if ($out) { Start-Process $Exe -ArgumentList $arguments -PassThru -RedirectStandardOutput $out }
         else { Start-Process $Exe -ArgumentList $arguments -PassThru }
    $null = $p.Handle
    if (-not $p.WaitForExit(40000)) { $p.Kill(); throw 'Program nie zakonczyl sie w oczekiwanym czasie.' }
    return $p.ExitCode
}

$fail = 0
$report = Join-Path $dir 'selftest.txt'
$code = Run @('--decklink-selftest') $report
Get-Content $report
if ($code -ne 0) { $fail += 1 }

$a = Join-Path $dir 'a.isorec.json'; $b = Join-Path $dir 'b.isorec.json'; $c = Join-Path $dir 'c.isorec.json'
$null = Run @('--demo', 2, '--lang', 'en', '--save-list', $a)
$j = Get-Content $a -Raw -Encoding utf8 | ConvertFrom-Json
# kanal 1: jak z wersji 3.x (bez deckId, numer 0, nazwa wybranego wejscia); kanal 2: z identyfikatorem
$j.channels[0].input.type = 'decklink'
$j.channels[0].input.deckName = 'DeckLink Duo (3) (Video Capture)'
$j.channels[0].input.deckMode = '1080p25'
$j.channels[0].input.deckConnection = 'hdmi'
$j.channels[0].input.deckVideoFormat = '10bit-yuv'
$j.channels[0].input.deckAudioChannels = '8'
$j.channels[0].input.deckAudioConnection = 'embedded'
$j.channels[0].input.PSObject.Properties.Remove('deckId')
$j.channels[1].input.type = 'decklink'
$j.channels[1].input.deckName = 'DeckLink Duo (2) (Video Capture)'
$j.channels[1].input.deckId = '9007199254740993'     # nie miesci sie dokladnie w liczbie JSON
$j.channels[1].input.deckMode = 'bogus'              # nieznana wartosc: ma wrocic do "auto"
$j.channels[1].input.deckConnection = 'bogus'
$j.channels[1].input.deckVideoFormat = 'bogus'
$j.channels[1].input.deckAudioChannels = 'bogus'
$j.channels[1].input.deckAudioConnection = 'bogus'
[IO.File]::WriteAllText($b, ($j | ConvertTo-Json -Depth 8))
$null = Run @('--list', $b, '--lang', 'en', '--save-list', $c)
$r = (Get-Content $c -Raw -Encoding utf8 | ConvertFrom-Json).channels
$checks = @(
    @('stara lista: nazwa wejscia zachowana, identyfikator nieznany', ($r[0].input.deckName -eq 'DeckLink Duo (3) (Video Capture)' -and $r[0].input.deckId -eq '-1')),
    @('identyfikator 64-bitowy zapisany bez zmian', ($r[1].input.deckId -eq '9007199254740993' -and $r[1].input.deckName -eq 'DeckLink Duo (2) (Video Capture)')),
    @('pola karty DeckLink zapisane i wczytane', ($r[0].input.deckMode -eq '1080p25' -and $r[0].input.deckConnection -eq 'hdmi' -and
        $r[0].input.deckVideoFormat -eq '10bit-yuv' -and $r[0].input.deckAudioChannels -eq '8' -and $r[0].input.deckAudioConnection -eq 'embedded')),
    @('nieznane pola DeckLink wracaja do auto', ($r[1].input.deckMode -eq 'auto' -and $r[1].input.deckConnection -eq 'auto' -and
        $r[1].input.deckVideoFormat -eq 'auto' -and $r[1].input.deckAudioChannels -eq '2' -and $r[1].input.deckAudioConnection -eq 'auto'))
)
foreach ($x in $checks) { "{0}  {1}" -f $(if ($x[1]) { 'ok  ' } else { 'BLAD' }), $x[0]; if (-not $x[1]) { $fail++ } }
Remove-Item $dir -Recurse -Force
"Wynik: bledow $fail"
exit $fail
