# Bulk replace basic int types with r_int32/r_uint32 aliases per CLAUDE.md convention
# Excludes: external/, DockWidget.20230817/, CTypes.h, .git/, build/, __pycache__/

param(
    [Parameter(Mandatory=$true)]
    [string[]]$Directories
)

# Files to skip entirely (typedef definitions, generators)
$skipFiles = @('CTypes.h', 'GeneratorBase.py')

# Directory name fragments to skip
$skipDirs = @('external', 'DockWidget.20230817', '.git', 'build', '__pycache__')

$totalFiles = 0

foreach ($dir in $Directories) {
    if (-not (Test-Path $dir)) {
        Write-Host "Skip (not found): $dir"
        continue
    }

    # Get all C++ source files, excluding skip dirs and skip files
    $files = Get-ChildItem -Path $dir -Recurse -Include '*.h','*.cpp','*.hpp' -File |
        Where-Object {
            $fn = $_.FullName
            $skip = $false
            foreach ($sd in $skipDirs) {
                if ($fn -match "\\$sd\\") { $skip = $true; break }
            }
            if (-not $skip) {
                foreach ($sf in $skipFiles) {
                    if ($_.Name -eq $sf) { $skip = $true; break }
                }
            }
            -not $skip
        }

    foreach ($file in $files) {
        $content = [System.IO.File]::ReadAllText($file.FullName)
        $original = $content

        # Step 1: "unsigned int" -> "r_uint32" (must run BEFORE standalone int replacement)
        $content = [regex]::Replace($content, '\bunsigned\s+int\b', 'r_uint32')

        # Step 1b: "unsigned long long" -> "r_uint64" and "long long" -> "r_int64"
        # Must run BEFORE standalone int replacement (in case of "long long int")
        $content = [regex]::Replace($content, '\bunsigned\s+long\s+long\b', 'r_uint64')
        $content = [regex]::Replace($content, '\blong\s+long\b', 'r_int64')

        # Step 2: standalone "int" -> "r_int32" (whole word, case-sensitive)
        # \bint\b won't match r_int32, r_uint32, etc. (underscore is a word char)
        $content = [regex]::Replace($content, '\bint\b', 'r_int32')

        # Step 4: "unsigned short" -> "r_uint16" and "short" -> "r_int16"
        $content = [regex]::Replace($content, '\bunsigned\s+short\b', 'r_uint16')
        $content = [regex]::Replace($content, '\bshort\b', 'r_int16')

        # Step 5: "unsigned char" -> "r_uint8"
        $content = [regex]::Replace($content, '\bunsigned\s+char\b', 'r_uint8')

        # Step 6: stdint types -> r_* types
        $content = [regex]::Replace($content, '\bint8_t\b', 'r_int8')
        $content = [regex]::Replace($content, '\buint8_t\b', 'r_uint8')
        $content = [regex]::Replace($content, '\bint16_t\b', 'r_int16')
        $content = [regex]::Replace($content, '\buint16_t\b', 'r_uint16')
        $content = [regex]::Replace($content, '\bint32_t\b', 'r_int32')
        $content = [regex]::Replace($content, '\buint32_t\b', 'r_uint32')
        $content = [regex]::Replace($content, '\bint64_t\b', 'r_int64')
        $content = [regex]::Replace($content, '\buint64_t\b', 'r_uint64')

        if ($content -ne $original) {
            [System.IO.File]::WriteAllText($file.FullName, $content, [System.Text.UTF8Encoding]::new($true))
            Write-Host "Fixed: $($file.Name)"
            $totalFiles++
        }
    }
}

Write-Host "`nTotal files modified: $totalFiles"
