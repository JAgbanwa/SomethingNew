# GMP/GMPXX dependency bootstrap. No application source or CMake files are modified.
# Run only after BUILD_WINDOWS.cmd has failed to discover an existing compatible installation.
# The upstream MSVC port contains GMP 6.3.0 and gmpxx; it is compiled as static x64 libraries.
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $MyInvocation.MyCommand.Path
$source = Join-Path $project '.deps\gmp-win-msvc'
$destination = Join-Path $project 'third_party\gmp'
$include = Join-Path $destination 'include'
$library = Join-Path $destination 'lib'
$gmpLib = Join-Path $library 'gmp.lib'
$gmpxxLib = Join-Path $library 'gmpxx.lib'

# Previous source releases are often extracted next to the current one.
# Reuse their complete GMP output/source before any new network transfer. Only
# the four known static artifacts are copied: never alter a sibling project.
function Test-GmpPrefix([string]$prefix) {
    return ((Test-Path -LiteralPath (Join-Path $prefix 'include\gmp.h')) -and
            (Test-Path -LiteralPath (Join-Path $prefix 'include\gmpxx.h')) -and
            (Test-Path -LiteralPath (Join-Path $prefix 'lib\gmp.lib')) -and
            (Test-Path -LiteralPath (Join-Path $prefix 'lib\gmpxx.lib')))
}

function Get-NeighborProjectFolders {
    $parent = Split-Path -Parent $project
    $searchParents = @($parent)
    $grandparent = Split-Path -Parent $parent
    if ($grandparent -and ($grandparent -ne $parent)) { $searchParents += $grandparent }
    $found = @{}
    foreach ($base in $searchParents) {
        if (-not (Test-Path -LiteralPath $base -PathType Container)) { continue }
        foreach ($entry in @(Get-ChildItem -LiteralPath $base -Directory -ErrorAction SilentlyContinue)) {
            foreach ($folder in @($entry.FullName, (Join-Path $entry.FullName 'SumOf3CubesViewer'))) {
                if ($folder -eq $project -or $found.ContainsKey($folder)) { continue }
                if ((Test-Path -LiteralPath (Join-Path $folder 'BUILD_WINDOWS.cmd')) -and
                    (Test-Path -LiteralPath (Join-Path $folder 'src\scanner_core.cpp'))) {
                    $found[$folder] = $true
                    Write-Output $folder
                }
            }
        }
    }
}

function Try-ReuseGmpFromNeighbor {
    foreach ($folder in @(Get-NeighborProjectFolders)) {
        $prefix = Join-Path $folder 'third_party\gmp'
        if (-not (Test-GmpPrefix $prefix)) { continue }
        $stage = Join-Path $project '.deps\gmp-import-stage'
        if (Test-Path -LiteralPath $stage) {
            Remove-Item -LiteralPath $stage -Recurse -Force
        }
        New-Item -ItemType Directory -Force -Path (Join-Path $stage 'include'), (Join-Path $stage 'lib') | Out-Null
        try {
            foreach ($header in @('gmp.h','gmpxx.h')) {
                Copy-Item -LiteralPath (Join-Path $prefix "include\$header") -Destination (Join-Path $stage "include\$header")
            }
            foreach ($libName in @('gmp.lib','gmpxx.lib')) {
                Copy-Item -LiteralPath (Join-Path $prefix "lib\$libName") -Destination (Join-Path $stage "lib\$libName")
            }
            if (-not (Test-GmpPrefix $stage)) { throw 'Staged GMP import incomplete.' }
            if (Test-Path -LiteralPath $destination) {
                throw "Partial dependency folder at $destination. Do not overwrite it automatically."
            }
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $destination) | Out-Null
            Move-Item -LiteralPath $stage -Destination $destination
            Set-Content -LiteralPath (Join-Path $destination '.managed-by-studio-build') -Value 'Imported from previously built adjacent Studio source' -Encoding ASCII
            Write-Host "Reused existing GMP/GMPXX from another Studio version. No network download: $folder"
            return $true
        }
        finally {
            if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
        }
    }
    return $false
}

function Try-ReuseGmpSourceFromNeighbor {
    foreach ($folder in @(Get-NeighborProjectFolders)) {
        $otherSource = Join-Path $folder '.deps\gmp-win-msvc'
        if (-not (Test-Path -LiteralPath (Join-Path $otherSource 'gmp.sln'))) { continue }
        Write-Host "Found existing GMP source in neighboring project: $folder"
        # Source is copied, not referenced, so later deleting another version is safe.
        Copy-Item -LiteralPath $otherSource -Destination $source -Recurse -ErrorAction Stop
        if (Test-Path -LiteralPath (Join-Path $source 'gmp.sln')) { return $true }
        throw 'The imported GMP source is incomplete.'
    }
    return $false
}

function Find-AvailableGmpArchive([string]$defaultArchive) {
    $local = Join-Path $project 'third_party\gmp-win-source.zip'
    foreach ($candidate in @($local, $defaultArchive)) {
        if (Test-GmpSourceArchive $candidate) { return $candidate }
    }
    foreach ($folder in @(Get-NeighborProjectFolders)) {
        foreach ($candidate in @((Join-Path $folder '.deps\downloads\gmp-win-main.zip'),
                                  (Join-Path $folder 'third_party\gmp-win-source.zip'))) {
            if (Test-GmpSourceArchive $candidate) {
                Write-Host "Reusing complete GMP source archive from: $folder"
                return $candidate
            }
        }
    }
    return $null
}

function Find-MsBuild {
    $onPath = Get-Command 'MSBuild.exe' -ErrorAction SilentlyContinue
    if ($onPath) { return $onPath.Source }

    $candidates = @()
    if ($env:VSINSTALLDIR) {
        $candidates += (Join-Path $env:VSINSTALLDIR 'MSBuild\Current\Bin\MSBuild.exe')
    }
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $candidates += @(& $vswhere '-latest' '-products' '*' '-requires' 'Microsoft.Component.MSBuild' '-find' 'MSBuild\**\Bin\MSBuild.exe')
    }
    foreach ($year in @('18','2026','2022','2019')) {
        foreach ($edition in @('Community','Professional','Enterprise','BuildTools')) {
            $base = if ($year -eq '2019') { ${env:ProgramFiles(x86)} } else { $env:ProgramFiles }
            $candidates += (Join-Path $base "Microsoft Visual Studio\$year\$edition\MSBuild\Current\Bin\MSBuild.exe")
        }
    }
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate)) { return $candidate }
    }
    throw 'MSBuild.exe not found. Install Visual Studio Desktop development with C++.'
}

# PowerShell 5.1 Invoke-WebRequest can spend substantial time updating console
# progress for each transfer block. Prefer native curl.exe (included with modern
# Windows), with .NET WebClient as a Git-free fallback. Neither needs vcpkg or Git.
# All archive providers must produce the same GMP MSVC repository. GitHub API
# zipballs use a commit-specific top-level directory rather than gmp-win-main.
function Get-GmpArchiveRoot([string]$zipPath) {
    if (-not (Test-Path -LiteralPath $zipPath -PathType Leaf)) { return $null }
    try {
        Add-Type -AssemblyName 'System.IO.Compression.FileSystem' -ErrorAction Stop
        $zip = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
        try {
            if ($zip.Entries.Count -gt 20000) { return $null }
            $solution = @($zip.Entries | Where-Object { $_.FullName -match '^[A-Za-z0-9_.-]+/gmp\.sln$' })
            if ($solution.Count -ne 1) { return $null }
            $root = $solution[0].FullName.Split('/')[0]
            $required = @('gmp.sln', 'vs-projects/gmp/gmp.vcxproj',
                          'vs-projects/gmpxx/gmpxx.vcxproj', 'packages/gmp/gmpxx.h',
                          'LICENSE')
            $names = @{}
            [long]$totalSize = 0
            foreach ($entry in $zip.Entries) {
                # Refuse traversal, absolute paths, mixed roots and zip bombs.
                if (-not $entry.FullName.StartsWith("$root/", [StringComparison]::Ordinal) -or
                    $entry.FullName.Contains('\') -or
                    $entry.FullName.Contains('../') -or
                    $entry.Length -gt 50MB) { return $null }
                $totalSize += $entry.Length
                if ($totalSize -gt 200MB) { return $null }
                $names[$entry.FullName.Substring($root.Length + 1)] = $true
            }
            foreach ($name in $required) {
                if (-not $names.ContainsKey($name)) { return $null }
            }
            return $root
        }
        finally { $zip.Dispose() }
    }
    catch { return $null }
}

function Test-GmpSourceArchive([string]$zipPath) {
    return ($null -ne (Get-GmpArchiveRoot $zipPath))
}

# Only GitHub's own API is authoritative for what belongs to this revision.
# A mirror's ZIP is accepted only if EVERY Git blob matches the upstream tree.
# The small HTTPS tree request is made only when third-party fallbacks are needed.
function Get-TrustedGmpTree([string]$downloads) {
    $manifestPath = Join-Path $downloads 'gmp-upstream-tree.json'
    if (Test-Path -LiteralPath $manifestPath) {
        try {
            $cached = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
            if ($cached.truncated -eq $false -and @($cached.tree).Count -gt 100) {
                Write-Host 'Using previously downloaded official GitHub file manifest for mirror verification.'
                return $cached
            }
        }
        catch { }
    }
    $curl = Get-Command 'curl.exe' -ErrorAction SilentlyContinue
    if (-not $curl) {
        Write-Host 'No curl.exe for trusted GitHub file manifest; third-party mirrors will be skipped.'
        return $null
    }
    $temporary = "$manifestPath.partial"
    $url = 'https://api.github.com/repos/apotocki/gmp-win/git/trees/main?recursive=1'
    Write-Host 'Fetching small, official GitHub file manifest before using independent mirrors...'
    & $curl.Source '--fail' '--location' '--silent' '--show-error' '--connect-timeout' '7' `
        '--max-time' '22' '--user-agent' 'SumOf3CubesStudio-GMP-setup' `
        '--output' $temporary $url
    if ($LASTEXITCODE -ne 0) { return $null }
    try {
        $manifest = Get-Content -LiteralPath $temporary -Raw | ConvertFrom-Json
        if ($manifest.truncated -ne $false -or @($manifest.tree).Count -lt 100) {
            Write-Host 'The official GitHub file manifest was incomplete; mirrors cannot be verified.'
            return $null
        }
        Move-Item -LiteralPath $temporary -Destination $manifestPath -Force
        return $manifest
    }
    catch {
        Write-Host "Unable to parse official GitHub manifest: $($_.Exception.Message)"
        return $null
    }
}

function Test-GmpArchiveAgainstTree([string]$zipPath, $tree) {
    if ($null -eq $tree) { return $false }
    $root = Get-GmpArchiveRoot $zipPath
    if ($null -eq $root) { return $false }
    $expected = @{}
    foreach ($item in @($tree.tree)) {
        if ($item.type -eq 'blob') {
            $expected[[string]$item.path] = ([string]$item.sha).ToLowerInvariant()
        }
    }
    $seen = @{}
    $zip = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
    $sha1 = [System.Security.Cryptography.SHA1]::Create()
    try {
        foreach ($entry in $zip.Entries) {
            if ($entry.Name -eq '') { continue }
            $name = $entry.FullName.Substring($root.Length + 1)
            if (-not $expected.ContainsKey($name) -or $seen.ContainsKey($name)) { return $false }
            $seen[$name] = $true
            # Git blob ID = SHA1("blob <length>\0" + exact file bytes).
            # Compute it over the uncompressed ZIP entry, not its container bytes.
            $prefix = [Text.Encoding]::ASCII.GetBytes("blob $($entry.Length)`0")
            $hashInput = New-Object System.IO.MemoryStream
            try {
                $hashInput.Write($prefix, 0, $prefix.Length)
                $entryStream = $entry.Open()
                try { $entryStream.CopyTo($hashInput) }
                finally { $entryStream.Dispose() }
                $actual = ([BitConverter]::ToString($sha1.ComputeHash($hashInput.ToArray()))).Replace('-','').ToLowerInvariant()
            }
            finally { $hashInput.Dispose() }
            if ($actual -ne $expected[$name]) {
                Write-Host "Integrity check failed on $name; rejecting this mirror."
                return $false
            }
        }
        return ($seen.Count -eq $expected.Count)
    }
    catch {
        Write-Host "Mirror ZIP integrity verification failed: $($_.Exception.Message)"
        return $false
    }
    finally {
        $sha1.Dispose()
        $zip.Dispose()
    }
}

# Streaming fallback on Windows configurations without curl.exe. Use short
# read timeouts and throughput checks; never fall back to Invoke-WebRequest.
function Download-GmpWithDotNet([string]$url, [string]$partial) {
    $request = [System.Net.HttpWebRequest]::Create($url)
    $request.UserAgent = 'SumOf3CubesStudio-GMP-setup'
    $request.Timeout = 10000
    $request.ReadWriteTimeout = 10000
    $response = $request.GetResponse()
    try {
        $inputStream = $response.GetResponseStream()
        $outputStream = [System.IO.File]::Create($partial)
        try {
            $buffer = New-Object byte[] 65536
            $windowStart = [DateTime]::UtcNow
            [long]$windowBytes = 0
            while (($count = $inputStream.Read($buffer, 0, $buffer.Length)) -gt 0) {
                $outputStream.Write($buffer, 0, $count)
                $windowBytes += $count
                $seconds = ([DateTime]::UtcNow - $windowStart).TotalSeconds
                if ($seconds -ge 12) {
                    if (($windowBytes / $seconds) -lt 32768) {
                        throw 'Download below 32 KiB/s over 12 seconds.'
                    }
                    $windowStart = [DateTime]::UtcNow
                    $windowBytes = 0
                }
            }
        }
        finally { $outputStream.Dispose(); $inputStream.Dispose() }
    }
    finally { $response.Dispose() }
}

function Download-GmpSourceArchive([string]$archive) {
    # These are distinct HTTPS access routes. The official archive/API paths
    # may ultimately share a GitHub CDN, so speed improvements are not promised.
    # The last two providers are community-run and require independent Git blob
    # verification using GitHub API metadata, never just a ZIP magic check.
    $archiveUrl = 'https://github.com/apotocki/gmp-win/archive/refs/heads/main.zip'
    $sources = @(
        @{ Name = 'GitHub source CDN'; Key = 'codeload'; Url = 'https://codeload.github.com/apotocki/gmp-win/zip/refs/heads/main'; ThirdParty = $false },
        @{ Name = 'GitHub direct archive'; Key = 'github'; Url = $archiveUrl; ThirdParty = $false },
        @{ Name = 'GitHub archive API'; Key = 'api'; Url = 'https://api.github.com/repos/apotocki/gmp-win/zipball/main'; ThirdParty = $false },
        @{ Name = 'GHProxy.net community mirror'; Key = 'ghproxy'; Url = "https://ghproxy.net/$archiveUrl"; ThirdParty = $true },
        @{ Name = 'GHFast community mirror'; Key = 'ghfast'; Url = "https://ghfast.top/$archiveUrl"; ThirdParty = $true }
    )
    $downloads = Split-Path -Parent $archive
    $curl = Get-Command 'curl.exe' -ErrorAction SilentlyContinue
    $trustedTree = $null
    $triedTree = $false
    $failureReasons = New-Object System.Collections.Generic.List[string]
    Write-Host 'GMP source: testing multiple download routes; a slow route automatically falls back.'
    foreach ($provider in $sources) {
        if ($provider.ThirdParty) {
            if (-not $triedTree) {
                $triedTree = $true
                $trustedTree = Get-TrustedGmpTree $downloads
            }
            if ($null -eq $trustedTree) {
                Write-Host "Skipping $($provider.Name): upstream file hashes unavailable."
                continue
            }
        }
        $partial = "$archive.$($provider.Key).partial"
        Write-Host "Trying $($provider.Name)..."
        try {
            [Net.ServicePointManager]::SecurityProtocol = `
                [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
            if ($curl) {
                # Stop connections that are stalled or remain below 32 KiB/s.
                # Keep partial files per provider, never append one server's bytes
                # to a different server's ZIP (their archives may differ).
                $args = @('--fail', '--location', '--show-error', '--progress-bar',
                          '--connect-timeout', '8', '--max-time', '75',
                          '--speed-limit', '32768', '--speed-time', '12',
                          '--user-agent', 'SumOf3CubesStudio-GMP-setup',
                          '--output', $partial)
                if ((Test-Path -LiteralPath $partial) -and
                    (Get-Item -LiteralPath $partial).Length -gt 0) {
                    $args += @('--continue-at', '-')
                }
                & $curl.Source @args $provider.Url
                $code = $LASTEXITCODE
                if ($code -eq 33 -or $code -eq 22) {
                    # A server may reject HTTP Range on retries: discard this
                    # mirror's partial and make one bounded fresh attempt.
                    if (Test-Path -LiteralPath $partial) {
                        Remove-Item -LiteralPath $partial -Force
                        $fresh = @('--fail', '--location', '--show-error', '--progress-bar',
                                   '--connect-timeout', '8', '--max-time', '75',
                                   '--speed-limit', '32768', '--speed-time', '12',
                                   '--user-agent', 'SumOf3CubesStudio-GMP-setup',
                                   '--output', $partial)
                        & $curl.Source @fresh $provider.Url
                        $code = $LASTEXITCODE
                    }
                }
                if ($code -ne 0) { throw "curl exit $code (stall, network error, or timeout)" }
            }
            else {
                Write-Host 'curl.exe unavailable, using bounded .NET HTTPS streaming.'
                Download-GmpWithDotNet $provider.Url $partial
            }
            if (-not (Test-GmpSourceArchive $partial)) {
                throw 'Incomplete or invalid GMP MSVC source archive.'
            }
            if ($provider.ThirdParty -and
                -not (Test-GmpArchiveAgainstTree $partial $trustedTree)) {
                throw 'Mirror file bytes do not match the official GitHub file manifest.'
            }
            Move-Item -LiteralPath $partial -Destination $archive -Force
            Write-Host "Accepted GMP source from $($provider.Name): $([Math]::Round((Get-Item -LiteralPath $archive).Length / 1MB, 2)) MiB."
            return
        }
        catch {
            $failureReasons.Add("$($provider.Name): $($_.Exception.Message)")
            # A valid partial may be resumed next time, but corrupt/HTML ZIP
            # responses must never be treated as resumable content.
            if ($_.Exception.Message -match 'archive|bytes do not match') {
                Remove-Item -LiteralPath $partial -Force -ErrorAction SilentlyContinue
            }
            Write-Host "Source unavailable/too slow. Switching to the next provider..."
        }
    }
    throw "All GMP download routes failed. $($failureReasons -join ' | ') A cached third_party\gmp or third_party\gmp-win-source.zip can be used offline."
}

try {
    if ((Test-Path $gmpLib) -and (Test-Path $gmpxxLib) -and
        (Test-Path (Join-Path $include 'gmp.h')) -and
        (Test-Path (Join-Path $include 'gmpxx.h'))) {
        Write-Host 'Reusing the existing project-local static GMP/GMPXX.'
        exit 0
    }

    # A previously compiled Studio dependency is enough; no MSBuild bootstrap
    # or download is needed for this dependency in a neighboring release.
    if (Try-ReuseGmpFromNeighbor) { exit 0 }

    $msbuild = Find-MsBuild
    Write-Host "Using MSBuild: $msbuild"
    $git = Get-Command 'git.exe' -ErrorAction SilentlyContinue
    $deps = Join-Path $project '.deps'
    New-Item -ItemType Directory -Force -Path $deps | Out-Null
    $downloadedArchive = $null

    if (-not (Test-Path -LiteralPath (Join-Path $source 'gmp.sln'))) {
        if (Test-Path -LiteralPath $source) {
            throw "Incomplete previous GMP source at $source. Preserve or remove only this folder before retrying."
        }
        if (-not (Try-ReuseGmpSourceFromNeighbor)) {
            $downloads = Join-Path $deps 'downloads'
            $archive = Join-Path $downloads 'gmp-win-main.zip'
            $staging = Join-Path $deps '_gmp-win-extract'
            New-Item -ItemType Directory -Force -Path $downloads | Out-Null
            $availableArchive = Find-AvailableGmpArchive $archive
            if ($null -eq $availableArchive) {
                if ((Test-Path -LiteralPath $archive) -and (-not (Test-GmpSourceArchive $archive))) {
                    throw "Existing GMP ZIP at $archive is corrupt. Preserve it for diagnosis, then remove that file."
                }
                # ZIP downloads use the same bounded failover on machines with
                # and without Git. Git clone must never bypass slow-route checks.
                Download-GmpSourceArchive $archive
                $availableArchive = $archive
            }
            if ($null -ne $availableArchive) {
                Write-Host "Extracting existing GMP source archive: $availableArchive"
                if (Test-Path -LiteralPath $staging) {
                    Remove-Item -LiteralPath $staging -Recurse -Force
                }
                try {
                    Expand-Archive -LiteralPath $availableArchive -DestinationPath $staging -ErrorAction Stop
                    $archiveRoot = Get-GmpArchiveRoot $availableArchive
                    if (-not $archiveRoot) { throw 'Invalid GMP source archive.' }
                    $extracted = Join-Path $staging $archiveRoot
                    foreach ($required in @('gmp.sln', 'vs-projects\gmp\gmp.vcxproj',
                                             'vs-projects\gmpxx\gmpxx.vcxproj',
                                             'packages\gmp\gmpxx.h')) {
                        if (-not (Test-Path -LiteralPath (Join-Path $extracted $required))) {
                            throw "GMP source ZIP lacks required file: $required"
                        }
                    }
                    Move-Item -LiteralPath $extracted -Destination $source -ErrorAction Stop
                    $downloadedArchive = $availableArchive
                }
                finally {
                    if (Test-Path -LiteralPath $staging) {
                        Remove-Item -LiteralPath $staging -Recurse -Force
                    }
                }
            }
        }
    }

    # A Git checkout is not needed to rebuild GMP from an already-extracted ZIP.
    if ($git -and (Test-Path -LiteralPath (Join-Path $source '.git'))) {
        $revision = ((& $git.Source '-C' $source 'rev-parse' 'HEAD') -join '').Trim()
        if ($LASTEXITCODE -ne 0) { throw 'Could not determine GMP source revision.' }
    }
    elseif ($downloadedArchive) {
        $archiveHash = (Get-FileHash -LiteralPath $downloadedArchive -Algorithm SHA256).Hash
        $revision = "main branch source ZIP; SHA256=$archiveHash"
    }
    else {
        $revision = 'pre-existing unpacked source; Git revision unavailable'
    }
    $installInfo = Join-Path $deps 'gmp-source-revision.txt'
    @('Source: https://github.com/apotocki/gmp-win', "Revision: $revision", 'GMP version: 6.3.0', 'Configuration: MSVC x64 static (Release lib)', 'Purpose: GNU GMP/GMPXX build dependency only') |
        Set-Content -LiteralPath $installInfo -Encoding ASCII

    # VS 2026 ships the v145 toolset, while VS 2022 uses v143.
    # Prefer the installed toolset matching the MSBuild location.
    $toolset = if ($msbuild -match '[/\\](18|2026)[/\\]') { 'v145' }
               elseif ($msbuild -match '[/\\]2022[/\\]') { 'v143' }
               else { 'v143' }
    Write-Host "Building GMP and GMPXX with $toolset, Release lib, x64, static C runtime..."
    # Configure the two generated third-party projects for /MT directly.
    # Previously _CL_ appended /MT after MSBuild's /MD, emitting hundreds of D9025
    # warnings. Set the same effective runtime once, at its source, without
    # globally overriding compiler flags or editing our scientific application.
    foreach ($projectName in @('gmp', 'gmpxx')) {
        $vcxproj = Join-Path $source "vs-projects\$projectName\$projectName.vcxproj"
        if (-not (Test-Path -LiteralPath $vcxproj)) {
            throw "GMP MSVC project missing: $vcxproj"
        }
        $xml = New-Object System.Xml.XmlDocument
        $xml.PreserveWhitespace = $true
        $xml.Load($vcxproj)
        $namespace = $xml.DocumentElement.NamespaceURI
        $ns = New-Object System.Xml.XmlNamespaceManager($xml.NameTable)
        $ns.AddNamespace('msb', $namespace)
        $definitionGroups = @($xml.SelectNodes('/msb:Project/msb:ItemDefinitionGroup', $ns) |
            Where-Object { $_.GetAttribute('Condition').Contains('Release lib|x64') })
        if ($definitionGroups.Count -ne 1) {
            throw "Expected one Release lib x64 definition group in $vcxproj; got $($definitionGroups.Count)"
        }
        $clCompile = $definitionGroups[0].SelectSingleNode('msb:ClCompile', $ns)
        if ($null -eq $clCompile) { throw "Release lib x64 ClCompile missing in $vcxproj" }
        $runtime = $clCompile.SelectSingleNode('msb:RuntimeLibrary', $ns)
        if ($null -eq $runtime) {
            $runtime = $xml.CreateElement('RuntimeLibrary', $namespace)
            [void] $clCompile.AppendChild($runtime)
        }
        $runtime.InnerText = 'MultiThreaded'
        $xml.Save($vcxproj)
    }
    Write-Host 'GMP and GMPXX MSVC projects configured for /MT (no /MD override).'
    & $msbuild (Join-Path $source 'gmp.sln') '/t:gmpxx' '/m' `
        '/p:Configuration=Release lib' '/p:Platform=x64' `
        "/p:PlatformToolset=$toolset" '/verbosity:minimal' '/nologo'
    if ($LASTEXITCODE -ne 0) { throw "MSBuild GMP/GMPXX failed with exit code $LASTEXITCODE" }

    # Never publish incomplete dependencies: stage everything and then copy.
    $gmpCandidates = @(Get-ChildItem -LiteralPath $source -Filter 'gmp.lib' -File -Recurse |
        Where-Object { $_.FullName -match 'Release lib' })
    $gmpxxCandidates = @(Get-ChildItem -LiteralPath $source -Filter 'gmpxx.lib' -File -Recurse |
        Where-Object { $_.FullName -match 'Release lib' })
    if ($gmpCandidates.Count -ne 1 -or $gmpxxCandidates.Count -ne 1) {
        throw "Could not uniquely locate static Release GMP/GMPXX outputs ($($gmpCandidates.Count), $($gmpxxCandidates.Count))."
    }
    $sourceHeader = Join-Path $source 'vs-projects\gmp\gmp.h'
    $sourceCxxHeader = Join-Path $source 'packages\gmp\gmpxx.h'
    foreach ($file in @($sourceHeader, $sourceCxxHeader)) {
        if (-not (Test-Path $file)) { throw "GMP header missing: $file" }
    }
    New-Item -ItemType Directory -Force -Path $include, $library | Out-Null
    Copy-Item -LiteralPath $sourceHeader -Destination (Join-Path $include 'gmp.h') -Force
    Copy-Item -LiteralPath $sourceCxxHeader -Destination (Join-Path $include 'gmpxx.h') -Force
    Copy-Item -LiteralPath $gmpCandidates[0].FullName -Destination $gmpLib -Force
    Copy-Item -LiteralPath $gmpxxCandidates[0].FullName -Destination $gmpxxLib -Force
    Set-Content -LiteralPath (Join-Path $destination '.managed-by-studio-build') -Value $revision -Encoding ASCII
    Write-Host 'GMP and GMPXX are ready under third_party\gmp. No system installation was made.'
    exit 0
}
catch {
    Write-Error $_.Exception.Message
    exit 1
}
