Set-Location 'C:\Users\Brent B. Powers\src\goScreenAddendum'
Write-Host 'objectFormat:' (git rev-parse --show-object-format)
git config --list --show-origin | Select-String -Pattern 'object|format|credential|http'
git remote set-url origin https://github.com/B2Pi/goScreenAddendum.git
$env:GIT_TRACE = '1'
$env:GIT_CURL_VERBOSE = '0'
git -c http.version=HTTP/1.1 push -u origin main 2>&1 | Select-Object -Last 40
