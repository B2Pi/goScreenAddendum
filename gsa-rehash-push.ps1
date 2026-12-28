$ErrorActionPreference = 'Stop'
$src = 'C:\Users\Brent B. Powers\src\goScreenAddendum'
Set-Location $src

# Backup working tree file list; replace .git with a SHA-256 repo matching GitHub.
$backup = Join-Path $env:TEMP 'gsa-git-sha1-backup'
if (Test-Path $backup) { Remove-Item -Recurse -Force $backup }
Copy-Item -Recurse .git $backup
Remove-Item -Recurse -Force .git

$env:GIT_DEFAULT_HASH = 'sha256'
git init --object-format=sha256 -b main
if ($LASTEXITCODE -ne 0) { throw "git init sha256 failed" }
Write-Host 'objectFormat:' (git rev-parse --show-object-format)

git add -A
$msgPath = Join-Path $env:TEMP 'gsa-commit-msg.txt'
$utf8 = New-Object System.Text.UTF8Encoding $false
[System.IO.File]::WriteAllText($msgPath, @"
Add goScreen Addendum v0.1.12 tray page buttons.

Independent Win32 companion that restores numbered system-tray page icons for a running goScreen instance via the documented -page=N CLI and HKCU settings. Tray order and visibility are left to the user; leftover goScreen numbered tray tips are cleared. PolyForm Noncommercial 1.0.0 with NOTICE attribution and no reverse engineering.
"@ + "`n", $utf8)

git commit -F $msgPath
Remove-Item $msgPath
Write-Host 'HEAD:' (git rev-parse HEAD)

git remote add origin https://github.com/B2Pi/goScreenAddendum.git
git push -u origin main
if ($LASTEXITCODE -ne 0) { throw "push failed" }

git status
git remote -v
git log -1 --oneline
Write-Host 'SHA-1 backup kept at' $backup
