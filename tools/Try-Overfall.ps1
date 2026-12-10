<#
  Try-Overfall.ps1 - version 1.4.0
  SPDX-License-Identifier: GPL-3.0-only
  Copyright (C) 2026 delirioux

  Changelog
    1.0.0  (2026-11-14)  First version: update the clone, build Overfall, open the VIBE FM emulator with it.
    1.1.0  (2026-11-14)  Opens the emulator straight on Overfall (?fw=overfall) instead of its firmware menu.
    1.2.0  (2026-11-14)  Windows PowerShell 5.1 stopped when a tool wrote to stderr (Python's traceback while checking
                         for Zig, pip's and git's notes): native tools now run with errors judged by their exit code.
                         The Zig check no longer raises a traceback at all.
    1.3.0  (2026-11-14)  Shows Overfall's cheat sheet in the emulator (tools/cheat.py).
    1.2.1  (2026-11-14)  The build's packing step ran the Microsoft Store's "python3" stand-in: tools/build.sh now puts
                         this Python first as python3. Messages in plain ASCII (Windows PowerShell 5.1 read the dashes
                         as "â€“").
    1.4.0  (2026-12-10)  The emulator runs as the VIBE FM Mk1 and the hub's Playground: no < MENU > or ENTER keys
                         (tools/emu.py serves a changed copy from build\emu; the SDK's checkout stays as it is).

  Tries Overfall on this Windows computer: updates this clone (the branch it is on), builds Overfall with the VIBE FM
  SDK and starts the SDK's emulator in your browser. The emulator is free to use on your own computer, not to be hosted
  for others (see .sdk\emulator\LICENSE once it is fetched).

  Needs (no admin rights): Git for Windows (git and its bash), Python 3 (python.org or the py launcher). Zig 0.13.0 is
  installed with pip into your user profile when it is missing.
#>
[CmdletBinding()]
param(
  # Skip "git pull": build what is in the clone now
  [switch]$NoPull,
  # The emulator's port
  [int]$Port = 8766
)

$ErrorActionPreference = 'Stop'
$Repo = Split-Path -Parent $PSScriptRoot

function Write-Step([string]$Text) { Write-Host "== $Text" -ForegroundColor Cyan }
function Stop-WithMessage([string]$Text) { Write-Host $Text -ForegroundColor Red; Read-Host 'Press Enter to close'; exit 1 }

# Run a native tool; its stderr is shown, not taken as a PowerShell error (Windows PowerShell 5.1 does that under
# 'Stop'). Success is the tool's exit code, in $LASTEXITCODE.
function Invoke-Native([scriptblock]$Block) {
  $old = $ErrorActionPreference
  $ErrorActionPreference = 'Continue'
  try { & $Block } finally { $ErrorActionPreference = $old }
}

# ---- the tools ---------------------------------------------------------------------------------------------------
Write-Step 'Checking the tools'
$git = Get-Command git -ErrorAction SilentlyContinue
if (-not $git) { Stop-WithMessage 'Git was not found. Install Git for Windows (https://git-scm.com/download/win) and run this again.' }

# Git for Windows' bash, next to git.exe (...\Git\cmd\git.exe -> ...\Git\bin\bash.exe)
$gitRoot = Split-Path -Parent (Split-Path -Parent $git.Source)
$bash = Join-Path $gitRoot 'bin\bash.exe'
if (-not (Test-Path $bash)) { Stop-WithMessage "Git's bash was not found at $bash. Reinstall Git for Windows with Git Bash." }

# Python: the py launcher first (it skips the Microsoft Store stub), then python
$python = $null
$probe = 'import sys; print(sys.executable)'
foreach ($cand in @('py', 'python')) {
  if (-not (Get-Command $cand -ErrorAction SilentlyContinue)) { continue }
  try {
    if ($cand -eq 'py') { $exe = Invoke-Native { & py -3 -c $probe 2>$null } } else { $exe = Invoke-Native { & python -c $probe 2>$null } }
    if ($LASTEXITCODE -eq 0 -and $exe -and (Test-Path ($exe | Select-Object -First 1).Trim())) { $python = ($exe | Select-Object -First 1).Trim(); break }
  } catch { }
}
if (-not $python) { Stop-WithMessage 'Python 3 was not found. Install it from https://www.python.org/downloads/ (tick "Add to PATH") and run this again.' }
Write-Host "git:    $($git.Source)"
Write-Host "bash:   $bash"
Write-Host "python: $python"

# Zig 0.13.0 from pip, into the user profile
# asks without an import error: exit code 0 when ziglang is there, 1 when not
Invoke-Native { & $python -c "import importlib.util, sys; sys.exit(0 if importlib.util.find_spec('ziglang') else 1)" }
if ($LASTEXITCODE -ne 0) {
  Write-Step 'Installing Zig 0.13.0 (pip, user profile)'
  Invoke-Native { & $python -m pip install --user --quiet ziglang==0.13.0 }
  if ($LASTEXITCODE -ne 0) { Stop-WithMessage 'Installing Zig with pip failed.' }
}

# ---- update and build ---------------------------------------------------------------------------------------------
Set-Location $Repo
if (-not $NoPull) {
  Write-Step 'Updating this clone'
  Invoke-Native { & git pull --ff-only }
  if ($LASTEXITCODE -ne 0) { Write-Host '(could not update - trying what is here)' -ForegroundColor Yellow }
}

Write-Step 'Building Overfall'
$env:OF_PYTHON = $python -replace '\\', '/'
Invoke-Native { & $bash -lc "cd '$($Repo -replace '\\', '/')' && sh tools/build.sh --no-check" }
if ($LASTEXITCODE -ne 0) { Stop-WithMessage 'The build failed - see the messages above.' }

# ---- the emulator -------------------------------------------------------------------------------------------------
$url = "http://127.0.0.1:$Port/?fw=overfall"
Write-Step "Starting the emulator on $url"
# the emulator opens its own menu page; a do-nothing BROWSER keeps it from doing so, we open Overfall's link instead
$env:BROWSER = "`"$($python -replace '\\', '/')`" -c pass %s"
$emu = Start-Process -FilePath $python -ArgumentList @("`"$(Join-Path $Repo 'tools\emu.py')`"", $Port) -NoNewWindow -PassThru
$up = $false
for ($i = 0; $i -lt 50 -and -not $up; $i++) {
  Start-Sleep -Milliseconds 200
  try { Invoke-WebRequest -Uri "http://127.0.0.1:$Port/" -UseBasicParsing -TimeoutSec 1 | Out-Null; $up = $true } catch { }
}
Remove-Item Env:\BROWSER
Invoke-Native { & $python (Join-Path $Repo 'tools\cheat.py') }   # Overfall's cheat sheet in the emulator's top bar
Start-Process $url
Write-Host 'In the browser: press the power button - Overfall starts. Close this window to stop the emulator.' -ForegroundColor Green
Wait-Process -Id $emu.Id

<#
  Usage
    Double-click Try-Overfall.cmd in the repository's folder, or in PowerShell:
      .\tools\Try-Overfall.ps1            update, build, open the emulator
      .\tools\Try-Overfall.ps1 -NoPull    build what is in the clone now
      .\tools\Try-Overfall.ps1 -Port 8777 another port
    The browser opens on Overfall by itself; press the power button. Chrome or Edge: Web MIDI for a keyboard, and the
    audio input for CATCH.
#>
