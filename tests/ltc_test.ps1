# Test timecode z LTC.
# 1. --ltc-selftest: dekoder i przeliczenie odczytu na poczatek nagrania (bez urzadzen).
# 2. Gdy jest wirtualny kabel audio (domyslnie VB-CABLE): sygnal LTC 25 fps od 10:00:00:00 gra do kabla, dwa kanaly
#    nagrywaja do MOV z pauza (kanal 2 z przesunieciem -5 klatek): timecode pochodzi z LTC, MOV zaczyna sie od pierwszej klatki,
#    kanaly roznia sie dokladnie o 5 klatek, po pauzie jest ltcAtResume.
# 3. To samo bez sygnalu: timecode z zegara komputera.
# Dokladnosci wzgledem obrazu test nie mierzy. Bez kabla kroki 2-3 sa pomijane.
# Uzycie:  tests\ltc_test.ps1 [-Exe build\IsoRecorder.exe] [-Play "CABLE Input"] [-Capture "CABLE Output"]
# Kod wyjscia 0 = wszystko poprawne.
param([string]$Exe, [string]$Play = 'CABLE Input', [string]$Capture = 'CABLE Output')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if (-not $Exe) { $Exe = "$root\build\IsoRecorder.exe" }
$gst = $env:GSTREAMER_1_0_ROOT_MSVC_X86_64
if (-not $gst) { $gst = "$env:LOCALAPPDATA\Programs\gstreamer\1.0\msvc_x86_64" }
$gst = $gst.TrimEnd('\')
if ($Exe -like "*\build\*") {
    $qt = Get-ChildItem C:\Qt -Directory | ForEach-Object { Get-ChildItem $_.FullName -Directory -Filter 'msvc*_64' } |
        Sort-Object FullName | Select-Object -Last 1 -ExpandProperty FullName
    $env:PATH = "$qt\bin;$gst\bin;$env:PATH"
}
$dir = Join-Path $env:TEMP "isorec_ltc_$(Get-Date -Format 'HHmmss')"
New-Item -ItemType Directory $dir | Out-Null
$env:ISOREC_PROFILE = 'ltctest'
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
# Id urzadzenia WASAPI (bez loopback) o nazwie zaczynajacej sie od $name; $null = nie ma.
function Find-Device($class, $name) {
    $text = & "$gst\bin\gst-device-monitor-1.0.exe" $class | Out-String
    foreach ($block in ($text -split 'Device found:')) {
        if ($block -notmatch ('name\s*:\s*' + [regex]::Escape($name)) -or $block -notmatch 'wasapi2') { continue }
        if ($block -match 'loopback\s*=\s*\(boolean\)true') { continue }
        $m = [regex]::Match($block, 'device\.id = (.*)')
        if ($m.Success) { return ($m.Groups[1].Value.Trim() -replace '\\(.)', '$1' -replace '^"|"$', '') }
    }
    return $null
}
# LTC 25 fps (biphase mark, 48 kHz mono S16) od 10:00:00:00.
function Write-LtcWav($path, $seconds) {
    $bitBytes = 48                                     # 24 probki na bit, 2 bajty na probke
    $blocks = @{}
    foreach ($level in 0, 1) {
        foreach ($bit in 0, 1) {
            $b = New-Object byte[] $bitBytes
            for ($i = 0; $i -lt 24; $i++) {
                $high = $level -bxor [int]($bit -eq 1 -and $i -ge 12)
                $v = [BitConverter]::GetBytes([int16]$(if ($high) { 8000 } else { -8000 }))
                $b[2 * $i] = $v[0]; $b[2 * $i + 1] = $v[1]
            }
            $blocks["$level$bit"] = $b
        }
    }
    $frames = $seconds * 25
    $data = New-Object byte[] ($frames * 80 * $bitBytes)
    $level = 0; $at = 0
    for ($n = 0; $n -lt $frames; $n++) {
        $bits = New-Object int[] 80
        $ff = $n % 25; $ss = [math]::Floor($n / 25) % 60; $mm = [math]::Floor($n / 1500) % 60
        foreach ($f in @(@(0, 4, ($ff % 10)), @(8, 2, [math]::Floor($ff / 10)), @(16, 4, ($ss % 10)), @(24, 3, [math]::Floor($ss / 10)),
                         @(32, 4, ($mm % 10)), @(40, 3, [math]::Floor($mm / 10)), @(56, 2, 1))) {
            for ($i = 0; $i -lt $f[1]; $i++) { $bits[$f[0] + $i] = ([int]$f[2] -shr $i) -band 1 }
        }
        foreach ($i in 66..77 + 79) { $bits[$i] = 1 }  # slowo synchronizacji
        $zeros = 0; foreach ($b in $bits) { if (-not $b) { $zeros++ } }
        if ($zeros % 2) { $bits[59] = 1 }              # parzysta liczba zer (25 fps)
        foreach ($bit in $bits) {
            $level = 1 - $level
            [Array]::Copy($blocks["$level$bit"], 0, $data, $at, $bitBytes)
            $at += $bitBytes
            if ($bit) { $level = 1 - $level }
        }
    }
    $w = New-Object IO.BinaryWriter([IO.File]::Create($path))
    $w.Write([char[]]'RIFF'); $w.Write([int](36 + $data.Length)); $w.Write([char[]]'WAVEfmt ')
    $w.Write([int]16); $w.Write([int16]1); $w.Write([int16]1); $w.Write([int]48000); $w.Write([int]96000); $w.Write([int16]2); $w.Write([int16]16)
    $w.Write([char[]]'data'); $w.Write([int]$data.Length); $w.Write($data); $w.Close()
}
function Frames($tc) {
    $p = $tc -split '[:;]'
    return ((([int]$p[0] * 3600 + [int]$p[1] * 60 + [int]$p[2]) * 25) + [int]$p[3])
}
# Nagranie listy $list; zwraca dla kazdego kanalu opis .json i timecode sciezki MOV.
function Record($list, $folder) {
    $j = Get-Content $list -Raw -Encoding utf8 | ConvertFrom-Json
    foreach ($c in $j.channels) { $c.output.dir = $folder -replace '\\', '/' }
    [IO.File]::WriteAllText($list, ($j | ConvertTo-Json -Depth 30), (New-Object Text.UTF8Encoding($false)))
    $null = Run @('--list', $list, '--rec-test', 8, '--pause-at', 3, '--pause-for', 2, '--ltc', "`"$Capture`"", '--ltc-rec')
    foreach ($f in (Get-ChildItem $folder -Filter *.json | Sort-Object Name)) {
        $side = Get-Content $f.FullName -Raw -Encoding utf8 | ConvertFrom-Json
        $mov = Join-Path $folder $side.parts[0].file
        $tag = & ffprobe -v error -show_entries stream_tags=timecode -of default=nw=1:nk=1 $mov | Select-Object -First 1
        [pscustomobject]@{ Index = $side.index; Name = $side.channel; Side = $side; Mov = "$tag" }
    }
}

try {
    $report = Join-Path $dir 'selftest.txt'
    $code = Run @('--ltc-selftest') $report
    Check "samokontrola dekodera i przeliczen ($code bledow)" ($code -eq 0)

    $sink = Find-Device 'Audio/Sink' $Play
    $source = Find-Device 'Audio/Source' $Capture
    if (-not $sink -or -not $source) {
        "pominiete: brak wirtualnego kabla ($Play -> $Capture), nagrania z LTC nie zostaly sprawdzone"
    } else {
        $list = Join-Path $dir 'list.isorec.json'
        $null = Run @('--demo', 2, '--lang', 'en', '--container', 'mov', '--out', (Join-Path $dir 'rec'), '--save-list', $list)
        $j = Get-Content $list -Raw -Encoding utf8 | ConvertFrom-Json
        $j.channels[1].output.ltcOffset = -5
        [IO.File]::WriteAllText($list, ($j | ConvertTo-Json -Depth 30), (New-Object Text.UTF8Encoding($false)))

        $wav = Join-Path $dir 'ltc.wav'
        Write-LtcWav $wav 60
        $player = Start-Process "$gst\bin\gst-launch-1.0.exe" -PassThru -WindowStyle Hidden -ArgumentList @(
            '-q', 'filesrc', "location=`"$($wav -replace '\\', '/')`"", '!', 'wavparse', '!', 'audioconvert', '!', 'audioresample', '!',
            'wasapi2sink', "device=`"$sink`"")
        try {
            Start-Sleep -Seconds 2
            $rec = @(Record $list (Join-Path $dir 'ltc'))
        } finally { Stop-Process -Id $player.Id -ErrorAction SilentlyContinue }
        Check "nagrane 2 kanaly ($($rec.Count))" ($rec.Count -eq 2)
        foreach ($r in $rec) {
            $tc = $r.Side.timecode
            Check "$($r.Name): zrodlo timecode = ltc, 25 fps" ($tc.source -eq 'ltc' -and $tc.ltcFps -eq 25)
            Check "$($r.Name): poczatek $($tc.start) z LTC (godzina 10)" ($tc.start -like '10:*')
            # .json = polozenie 0 nagrania; sciezka MOV zaczyna sie od pierwszej klatki, ktora moze byc pozniej
            $first = [math]::Round(($r.Side.firstFrameClockNs - $r.Side.startClockNs) * 25 / 1e9)
            Check "$($r.Name): MOV $($r.Mov) = poczatek + $first klatek" ((Frames $r.Mov) - (Frames $tc.start) -eq $first)
            $resume = $r.Side.pauses[0].ltcAtResume
            Check "$($r.Name): LTC po pauzie $resume" ($resume -and (Frames $resume) -gt (Frames $tc.start))
        }
        if ($rec.Count -eq 2) {
            $diff = (Frames $rec[0].Side.timecode.start) - (Frames $rec[1].Side.timecode.start)
            Check "przesuniecie kanalu 2 o -5 klatek (roznica $diff)" ($diff -eq 5)
        }

        $silent = @(Record $list (Join-Path $dir 'clock'))
        Check "bez sygnalu: timecode z zegara" ($silent.Count -eq 2 -and @($silent | Where-Object { $_.Side.timecode.source -ne 'clock' }).Count -eq 0)
    }
} finally {
    Remove-Item 'HKCU:\Software\IsoRecorder-ltctest' -Recurse -Force -Confirm:$false -ErrorAction SilentlyContinue
    Remove-Item "$env:LOCALAPPDATA\IsoRecorder-ltctest" -Recurse -Force -Confirm:$false -ErrorAction SilentlyContinue
}
"Wynik: bledow $fail"
if (-not $fail) { Remove-Item $dir -Recurse -Force } else { "Pliki testu: $dir" }
exit $fail
