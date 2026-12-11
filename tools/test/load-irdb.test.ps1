# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres
#
# Tests for tools/load-irdb.ps1. They run it the way a person does, with a made-up Flipper-IRDB
# zip and a temporary folder as the card: no network and no real card.
#   powershell -ExecutionPolicy Bypass -File tools\test\load-irdb.test.ps1     Windows PowerShell 5.1
#   pwsh tools/test/load-irdb.test.ps1                                         PowerShell 7

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$loader = Join-Path (Split-Path $PSScriptRoot) 'load-irdb.ps1'
$shell = (Get-Process -Id $PID).Path
$work = Join-Path ([IO.Path]::GetTempPath()) "load-irdb-test-$PID"
$script:checks = 0
$script:failures = 0

function Check([string]$what, [bool]$ok, [string]$detail = '') {
  $script:checks++
  if ($ok) { return }
  $script:failures++
  Write-Host "FAIL  $what"
  if ($detail) { Write-Host ($detail.TrimEnd() -replace '(?m)^', '      ') }
}

# A zip like the ones GitHub makes: everything inside one top folder, with the folders listed too
function New-Zip([System.Collections.IDictionary]$files) {
  $path = Join-Path $work "$([guid]::NewGuid()).zip"
  $zip = [IO.Compression.ZipFile]::Open($path, [IO.Compression.ZipArchiveMode]::Create)
  [void]$zip.CreateEntry('Flipper-IRDB-main/')
  [void]$zip.CreateEntry('Flipper-IRDB-main/TVs/')
  foreach ($name in $files.Keys) {
    $stream = $zip.CreateEntry("Flipper-IRDB-main/$name").Open()
    $bytes = [Text.Encoding]::UTF8.GetBytes($files[$name])
    $stream.Write($bytes, 0, $bytes.Length)
    $stream.Dispose()
  }
  $zip.Dispose()
  $path
}

function New-Card {
  $path = Join-Path $work "card-$([guid]::NewGuid())"
  [void](New-Item -ItemType Directory -Path $path)
  $path
}

function Set-CardFile([string]$card, [string]$name, [string]$content) {
  $path = Join-Path $card $name
  [void](New-Item -ItemType Directory -Force -Path (Split-Path $path))
  [IO.File]::WriteAllText($path, $content)
}

function Get-CardFile([string]$card, [string]$name) {
  $path = Join-Path $card $name
  if (Test-Path -LiteralPath $path) { [IO.File]::ReadAllText($path) } else { '(missing)' }
}

# Every file on the card, in one line: "infrared/TVs/LG/LG.ir | infrared/..."
function Get-CardList([string]$card) {
  $names = [string[]]@(Get-ChildItem -LiteralPath $card -Recurse -File |
    ForEach-Object { $_.FullName.Substring($card.Length + 1).Replace('\', '/') })
  [Array]::Sort($names, [StringComparer]::Ordinal)   # Sort-Object's order changes between systems
  $names -join ' | '
}

# Runs the loader in its own process. $answers is what the person types, one per question
function Invoke-Loader([string[]]$arguments, [string[]]$answers = @()) {
  $text = $answers | & $shell -NoProfile -ExecutionPolicy Bypass -File $loader @arguments | Out-String
  [pscustomobject]@{ Text = $text; ExitCode = $LASTEXITCODE }
}

$lg = "Filetype: IR signals file`nVersion: 1`n# `nname: Power`n"
$oled = "Filetype: IR signals file`r`nVersion: 1`r`n"

[void](New-Item -ItemType Directory -Force -Path $work)
try {
  $irdb = New-Zip ([ordered]@{
    'README.md'                    = 'readme'
    '.fff-ir-lint.json'            = '{}'
    'TVs/LG/LG.ir'                 = $lg
    'TVs/LG/LG_OLED.ir'            = $oled
    'TVs/Samsung/Samsung [US].ir'  = 'samsung'
    'TVs/notes.txt'                = 'not a remote'
    'ACs/Midea/Midea.ir'           = 'midea'
    'Projectors/Epson.IR'          = 'epson'
    '_Converted_/CSV/S/Sony/1.ir'  = 'converted'
  })
  $tvs = 'infrared/TVs/LG/LG.ir | infrared/TVs/LG/LG_OLED.ir | infrared/TVs/Samsung/Samsung [US].ir'

  # Only the remotes of the category, in the same folders, byte by byte
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', $irdb)
  Check 'copies a category' ($run.ExitCode -eq 0 -and (Get-CardList $card) -eq $tvs) "$($run.Text)`n$(Get-CardList $card)"
  Check 'the copies are identical' ((Get-CardFile $card 'infrared/TVs/LG/LG.ir') -ceq $lg -and (Get-CardFile $card 'infrared/TVs/LG/LG_OLED.ir') -ceq $oled)
  Check 'says how many it copied' ($run.Text -match '\b3 remotes copied') $run.Text

  # Again: nothing to do
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', $irdb)
  Check 'running it again changes nothing' ($run.ExitCode -eq 0 -and $run.Text -match '\b0 remotes copied' -and $run.Text -match '\b3 (were )?already there' -and (Get-CardList $card) -eq $tvs) $run.Text

  # Several categories in one argument, any case, with spaces
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'tvs, acs', '-Zip', $irdb)
  Check 'copies several categories' ($run.ExitCode -eq 0 -and (Get-CardList $card) -eq "infrared/ACs/Midea/Midea.ir | $tvs") "$($run.Text)`n$(Get-CardList $card)"

  # "all" leaves out the converted ones, which are thousands with messy names
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'all', '-Zip', $irdb)
  Check 'all is everything but _Converted_' ((Get-CardList $card) -eq "infrared/ACs/Midea/Midea.ir | infrared/Projectors/Epson.IR | $tvs") "$($run.Text)`n$(Get-CardList $card)"
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Categories', '_Converted_', '-Zip', $irdb)
  Check '_Converted_ can still be asked for' ((Get-CardList $card) -eq 'infrared/_Converted_/CSV/S/Sony/1.ir') $run.Text

  # What the person already has on the card is never touched
  $card = New-Card
  Set-CardFile $card 'infrared/TVs/LG/LG.ir' 'mine'
  Set-CardFile $card 'infrared/My TV.ir' 'also mine'
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', $irdb)
  Check 'keeps the files that were there' ((Get-CardFile $card 'infrared/TVs/LG/LG.ir') -ceq 'mine' -and (Get-CardFile $card 'infrared/My TV.ir') -ceq 'also mine') $run.Text
  Check 'copies the rest' ($run.Text -match '\b2 remotes copied' -and $run.Text -match '\b1 (was )?already there') $run.Text

  # A copy cut short (card pulled out, Ctrl+C) is finished by the next run
  $card = New-Card
  Set-CardFile $card 'infrared/TVs/LG/LG.ir.part' 'hal'
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', $irdb)
  Check 'finishes a copy that was cut short' ((Get-CardList $card) -eq $tvs -and (Get-CardFile $card 'infrared/TVs/LG/LG.ir') -ceq $lg) "$($run.Text)`n$(Get-CardList $card)"

  # Something fails halfway: says how far it got, and the next run does what's left
  $card = New-Card
  Set-CardFile $card 'infrared/TVs/Samsung' 'a file where a folder should go'
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', $irdb)
  Check 'says how far it got' ($run.ExitCode -eq 1 -and $run.Text -match '(?m)^Stopped after 2 remotes: .+\r?\nRun it again') $run.Text
  Remove-Item -LiteralPath (Join-Path $card 'infrared/TVs/Samsung')
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', $irdb)
  Check 'goes on from there' ($run.ExitCode -eq 0 -and $run.Text -match '\b1 remotes copied' -and (Get-CardList $card) -eq $tvs) $run.Text

  # Mistakes: says what's wrong and leaves the card alone
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs,Toasters', '-Zip', $irdb)
  Check 'a category that does not exist' ($run.ExitCode -eq 1 -and $run.Text -match "Toasters" -and $run.Text -match 'Projectors' -and (Get-CardList $card) -eq '') "$($run.Text)`n$(Get-CardList $card)"
  $missing = Join-Path $work 'no-card-here'
  $run = Invoke-Loader @('-Card', $missing, '-Categories', 'TVs', '-Zip', $irdb)
  Check 'a card that is not there' ($run.ExitCode -eq 1 -and $run.Text -match 'no-card-here' -and -not (Test-Path $missing)) $run.Text
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', (Join-Path $work 'nope.zip'))
  Check 'a zip that is not there' ($run.ExitCode -eq 1 -and $run.Text -match 'nope\.zip') $run.Text
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', (New-Zip @{ 'src/main.c' = 'int main;' }))
  Check 'a zip that is not Flipper-IRDB' ($run.ExitCode -eq 1 -and $run.Text -match 'Flipper-IRDB' -and (Get-CardList $card) -eq '') $run.Text

  # Names a FAT card can't hold are skipped, and nothing is written outside the infrared folder
  $card = New-Card
  $odd = New-Zip ([ordered]@{ 'TVs/../../../escaped.ir' = 'x'; 'TVs/a:b.ir' = 'x'; 'TVs/dot./c.ir' = 'x'; 'TVs/LG/LG.ir' = $lg })
  $run = Invoke-Loader @('-Card', $card, '-Categories', 'TVs', '-Zip', $odd)
  $escaped = @(Get-ChildItem -LiteralPath $work -Recurse -File -Filter 'escaped*') + @(Get-ChildItem -LiteralPath (Split-Path $work) -File -Filter 'escaped.ir*')
  Check 'skips names the card cannot hold' ($run.ExitCode -eq 0 -and (Get-CardList $card) -eq 'infrared/TVs/LG/LG.ir' -and $run.Text -match '\b3 skipped') "$($run.Text)`n$(Get-CardList $card)"
  Check 'never writes outside the card' ($escaped.Count -eq 0) ($escaped -join "`n")

  # Asking: categories by number (1 ACs, 2 Projectors, 3 TVs, 4 _Converted_) and a last confirmation
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Zip', $irdb) @('3', 'y')
  Check 'asks for the categories' ($run.ExitCode -eq 0 -and $run.Text -match '3\) TVs +3' -and (Get-CardList $card) -eq $tvs) "$($run.Text)`n$(Get-CardList $card)"
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Zip', $irdb) @('1, projectors', '')
  Check 'takes numbers and names' ((Get-CardList $card) -eq 'infrared/ACs/Midea/Midea.ir | infrared/Projectors/Epson.IR') "$($run.Text)`n$(Get-CardList $card)"
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Zip', $irdb) @('', '')
  Check 'Enter takes all of them' ($run.Text -match '\b5 remotes copied') $run.Text
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Zip', $irdb) @('3', 'n')
  Check 'no means no' ($run.ExitCode -eq 0 -and (Get-CardList $card) -eq '') "$($run.Text)`n$(Get-CardList $card)"
  $card = New-Card
  $run = Invoke-Loader @('-Card', $card, '-Zip', $irdb) @('7', 'y')
  Check 'a number that is not on the list' ($run.ExitCode -eq 1 -and $run.Text -match "'7'" -and (Get-CardList $card) -eq '') $run.Text

  # Finding the card. Dot-sourcing only defines the functions; Read-Host answers from $typed
  function New-Drive([string]$name, [string]$type = 'Removable', [string]$format = 'FAT32', [bool]$ready = $true) {
    [pscustomobject]@{ Name = $name; DriveType = $type; DriveFormat = $format; IsReady = $ready; VolumeLabel = 'IRBANK'; AvailableFreeSpace = 8GB }
  }
  function Select-Quietly([object[]]$drives, [string]$typed = '(nobody asked)') {
    function Read-Host { $typed }
    $result = try { Select-Card $drives 6> $null } catch { "ERROR $($_.Exception.Message)" }
    "$result"
  }
  . $loader
  Check 'no memory card' ((Select-Quietly @((New-Drive 'C:\' 'Fixed' 'NTFS'), (New-Drive 'D:\' -ready $false))) -match '^ERROR .*-Card')
  Check 'the only memory card' ((Select-Quietly @((New-Drive 'C:\' 'Fixed' 'NTFS'), (New-Drive 'E:\'))) -eq 'E:\')
  Check 'several memory cards: asks' ((Select-Quietly @((New-Drive 'E:\'), (New-Drive 'F:\')) '2') -eq 'F:\')
  Check 'several memory cards: wrong answer' ((Select-Quietly @((New-Drive 'E:\'), (New-Drive 'F:\')) '3') -match '^ERROR ')
  Check 'a card the remote cannot read' ((Select-Quietly @(New-Drive 'E:\' -format 'exFAT')) -match '^ERROR .*FAT32')

  # The same for a card given with -Card. $work stands for a folder on it
  function Resolve-Quietly([string]$path, [object[]]$drives) {
    $result = try { Resolve-Card $path $drives } catch { "ERROR $($_.Exception.Message)" }
    "$result"
  }
  $top = [IO.Path]::GetPathRoot($work)
  Check 'given by hand: FAT32' ((Resolve-Quietly $work @(New-Drive $top)) -eq (Resolve-Path $work).ProviderPath)
  Check 'given by hand: the remote cannot read it' ((Resolve-Quietly $work @(New-Drive $top -format 'exFAT')) -match '^ERROR .*FAT32')
  Check 'given by hand: a folder of the PC is fine' ((Resolve-Quietly $work @(New-Drive $top 'Fixed' 'NTFS')) -eq (Resolve-Path $work).ProviderPath)

  # The last confirmation is only skipped when both the card and the categories were given
  Check 'asks before copying to a card it found' ((Test-MustConfirm '' 'TVs') -and (Test-MustConfirm 'E:' '') -and (Test-MustConfirm '' ''))
  Check 'asks nothing when everything was given' (-not (Test-MustConfirm 'E:' 'TVs'))
} finally {
  Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
}

Write-Host "$script:checks checks, $script:failures failed (PowerShell $($PSVersionTable.PSVersion))"
exit [int]($script:failures -gt 0)
