# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gabriel Guereta Tadei, Melvin Schwartzbart, Joaquin Torres

<#
.SYNOPSIS
Copies remotes from Flipper-IRDB to IR Databank's microSD card.

.DESCRIPTION
Downloads Flipper-IRDB from GitHub (thousands of remotes, public domain), lets you pick the
categories and copies their .ir files into the card's infrared folder.

It never changes a file that's already on the card. Run it again to add more categories, or to
finish a copy that was cut short.

.PARAMETER Card
Where the card is: E: on Windows, /Volumes/NAME on macOS, /media/you/NAME on Linux. Without it, the
script looks for memory cards and asks.

.PARAMETER Categories
Categories separated by commas, for example TVs,ACs. "all" is every one except _Converted_, which
has thousands of files converted from other databases. Without it, the script shows the list and asks.

.PARAMETER Zip
A Flipper-IRDB zip you already downloaded from GitHub (Code > Download ZIP), to work offline.

.EXAMPLE
powershell -ExecutionPolicy Bypass -File tools\load-irdb.ps1

Asks for everything it needs.

.EXAMPLE
powershell -ExecutionPolicy Bypass -File tools\load-irdb.ps1 -Card E: -Categories TVs,ACs

Doesn't ask anything.

.EXAMPLE
pwsh tools/load-irdb.ps1 -Card /Volumes/IRBANK -Categories all

On macOS or Linux, with PowerShell 7.
#>
[CmdletBinding(PositionalBinding = $false)]
param(
  [string]$Card,
  [string[]]$Categories,
  [string]$Zip
)

$ErrorActionPreference = 'Stop'
$IrdbUrl = 'https://github.com/Lucaslhm/Flipper-IRDB/archive/refs/heads/main.zip'

# Cards over 32 GB come as exFAT, which the remote's SD library can't read
function Assert-Fat($Drive) {
  if ($Drive.DriveType -eq 'Removable' -and $Drive.DriveFormat -in 'exFAT', 'NTFS') {
    throw "$($Drive.Name) is $($Drive.DriveFormat) and the remote only reads FAT32. Format it as FAT32 and try again."
  }
}

# Picks the memory card among the PC's drives, and asks if there's more than one
function Select-Card([object[]]$Drives) {
  $cards = @($Drives | Where-Object { $_.DriveType -eq 'Removable' -and $_.IsReady })
  if ($cards.Count -eq 0) {
    throw 'No memory card found. Plug it into this PC, or say where it is with -Card (for example: -Card E:).'
  }
  Write-Host 'Memory cards:'
  for ($i = 0; $i -lt $cards.Count; $i++) {
    Write-Host ('  {0}) {1}  {2}  {3}, {4:N1} GB free' -f ($i + 1), $cards[$i].Name, $cards[$i].VolumeLabel,
      $cards[$i].DriveFormat, ($cards[$i].AvailableFreeSpace / 1GB))
  }
  $chosen = $cards[0]
  if ($cards.Count -gt 1) {
    $answer = "$(Read-Host 'Which one is it? Number')".Trim()
    if ($answer -notmatch '^\d{1,3}$' -or [int]$answer -lt 1 -or [int]$answer -gt $cards.Count) {
      throw "There's no card number '$answer'."
    }
    $chosen = $cards[[int]$answer - 1]
  }
  Assert-Fat $chosen
  $chosen.Name
}

# The full path of a card given by hand: E, E:, E:\, /Volumes/IRBANK...
function Resolve-Card([string]$Path, [object[]]$Drives) {
  if ($Path -match '^[A-Za-z]:?$') { $Path = $Path.Substring(0, 1) + ':\' }
  if (-not (Test-Path -LiteralPath $Path -PathType Container)) { throw "There's no card at $Path" }
  $full = (Resolve-Path -LiteralPath $Path).ProviderPath
  $Drives | Where-Object { $full.StartsWith($_.Name) } | ForEach-Object { Assert-Fat $_ }
  $full
}

# A card the script found by itself could be any USB stick, so it asks before copying. With the
# card and the categories given there's nothing to ask
function Test-MustConfirm([string]$Card, [string[]]$Categories) {
  -not ($Card -and $Categories)
}

# Downloads Flipper-IRDB to a temporary file and returns its path
function Save-Irdb {
  $path = Join-Path ([IO.Path]::GetTempPath()) "flipper-irdb-$([guid]::NewGuid()).zip"
  Write-Host 'Downloading Flipper-IRDB from GitHub. It can take a couple of minutes...'
  [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
  $ProgressPreference = 'SilentlyContinue'   # its progress bar makes Windows PowerShell several times slower
  try {
    Invoke-WebRequest -UseBasicParsing -Uri $IrdbUrl -OutFile $path
  } catch {
    Remove-Item -LiteralPath $path -ErrorAction SilentlyContinue
    throw "The download failed: $($_.Exception.Message)`nYou can also download $IrdbUrl in your browser and run this again with -Zip."
  }
  $path
}

# Splits the zip's .ir files by category: "Flipper-IRDB-main/TVs/LG/LG.ir" is TVs/LG/LG.ir, of TVs
function Get-Remotes([IO.Compression.ZipArchive]$Archive) {
  foreach ($entry in $Archive.Entries) {
    $path = $entry.FullName -replace '^[^/]*/', ''
    if ($path -match '^([^/]+)/.+\.ir$') {
      [pscustomobject]@{ Category = $Matches[1]; Path = $path; Entry = $entry }
    }
  }
}

# Two columns: "  3) TVs           406"
function Show-Categories([object[]]$Groups) {
  $rows = [int][Math]::Ceiling($Groups.Count / 2)
  for ($row = 0; $row -lt $rows; $row++) {
    $cells = foreach ($i in $row, ($row + $rows)) {
      if ($i -lt $Groups.Count) { '{0,3}) {1,-26}{2,5}' -f ($i + 1), $Groups[$i].Name, $Groups[$i].Count }
    }
    Write-Host ($cells -join '   ')
  }
}

# Turns "1, projectors" or "all" into category names
function Select-Categories([string[]]$Names, [string]$Answer) {
  $chosen = foreach ($item in ($Answer -split ',').Trim()) {
    if ($item -eq '') { continue }
    if ($item -eq 'all') {
      $Names -notlike '_*'
    } elseif ($item -match '^\d{1,3}$' -and [int]$item -ge 1 -and [int]$item -le $Names.Count) {
      $Names[[int]$item - 1]
    } elseif ($Names -contains $item) {
      $item
    } else {
      throw "Flipper-IRDB has no category '$item'. It has: $($Names -join ', ')."
    }
  }
  @($chosen | Sort-Object -Unique)
}

# Copies the remotes that aren't on the card yet. Returns how many it copied
function Copy-Remotes([object[]]$Remotes, [string]$Folder) {
  $copied = 0
  for ($i = 0; $i -lt $Remotes.Count; $i++) {
    if ($i % 20 -eq 0) {
      Write-Progress -Activity 'Copying remotes' -Status "$i of $($Remotes.Count)" -PercentComplete (100 * $i / $Remotes.Count)
    }
    $target = [IO.Path]::Combine($Folder, $Remotes[$i].Path)
    if ([IO.File]::Exists($target)) { continue }
    try {
      [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
      # Under another name until it's complete, so half a file never passes for a remote
      [IO.Compression.ZipFileExtensions]::ExtractToFile($Remotes[$i].Entry, "$target.part", $true)
      [IO.File]::Move("$target.part", $target)
    } catch {
      throw "Stopped after $copied remotes: $($_.Exception.GetBaseException().Message)`nRun it again to go on from there."
    }
    $copied++
  }
  Write-Progress -Activity 'Copying remotes' -Completed
  $copied
}

if ($MyInvocation.InvocationName -eq '.') { return }   # dot-sourced by the tests: just the functions

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$download = $null
$archive = $null
try {
  $mustConfirm = Test-MustConfirm $Card $Categories
  $drives = [IO.DriveInfo]::GetDrives()
  $root = if ($Card) { Resolve-Card $Card $drives } else { Select-Card $drives }
  $folder = Join-Path $root 'infrared'

  if (-not $Zip) {
    $download = Save-Irdb
    $Zip = $download
  } elseif (-not (Test-Path -LiteralPath $Zip -PathType Leaf)) {
    throw "There's no zip at $Zip"
  }
  $archive = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Zip).ProviderPath)
  $groups = @(Get-Remotes $archive | Group-Object Category | Sort-Object { $_.Name -like '_*' }, Name)
  if ($groups.Count -eq 0) { throw "$Zip doesn't look like Flipper-IRDB: it has no .ir files in folders." }
  $names = @($groups | ForEach-Object { $_.Name })

  if (-not $Categories) {
    Write-Host 'Categories, and how many remotes each one has:'
    Show-Categories $groups
    $Categories = "$(Read-Host 'Which ones? Numbers or names separated by commas (Enter = all except _Converted_)')".Trim()
    if (-not "$Categories") { $Categories = 'all' }
  }
  $chosen = Select-Categories $names ($Categories -join ',')
  $remotes = @($groups | Where-Object { $_.Name -in $chosen } | ForEach-Object { $_.Group })

  # FAT can't hold these names, and ".." would leave the card
  $fine = @($remotes | Where-Object { $_.Path -notmatch '[<>:"|?*\\\x00-\x1f]|//|[. ](/|$)' })

  if ($mustConfirm) {
    $answer = "$(Read-Host "Copy $($fine.Count) remotes to ${folder}? (Enter = yes, n = no)")".Trim()
    if ($answer -notmatch '^(y|yes|s|si)?$') {
      Write-Host 'Nothing was copied.'
      exit 0
    }
  }

  $copied = Copy-Remotes $fine $folder
  Write-Host "Done: $copied remotes copied to $folder" -ForegroundColor Green
  if ($copied -lt $fine.Count) { Write-Host "$($fine.Count - $copied) already there, left as they were." }
  if ($fine.Count -lt $remotes.Count) { Write-Host "$($remotes.Count - $fine.Count) skipped: a card can't hold their names." }
  Write-Host 'Eject the card before you take it out. In the remote, look in PROFILES or try UNIVERSAL OFF.'
} catch {
  Write-Host $_.Exception.Message -ForegroundColor Red
  exit 1
} finally {
  if ($archive) { $archive.Dispose() }
  if ($download) { Remove-Item -LiteralPath $download -ErrorAction SilentlyContinue }
}
