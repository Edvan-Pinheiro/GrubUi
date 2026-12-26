#Requires -RunAsAdministrator
<#
.SYNOPSIS
    GrubUi-Boots — Portable Windows USB Installer (Any USB Size | Fresh or Update)
#>

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BaseDir = Split-Path -Parent $ScriptDir
if (-not (Test-Path (Join-Path $BaseDir "payload\efi\grubx64_real.efi"))) {
    $Candidate = Join-Path (Split-Path -Parent (Split-Path -Parent $ScriptDir)) "portable_installer"
    if (Test-Path (Join-Path $Candidate "payload\efi\grubx64_real.efi")) {
        $BaseDir = $Candidate
    } else {
        Write-Error "Could not locate payload directory."
        exit 1
    }
}

$PayloadEfi = Join-Path $BaseDir "payload\efi"
$PayloadVentoy = Join-Path $BaseDir "payload\ventoy"
$PayloadRoot = Join-Path $BaseDir "payload"
$VentoyExe = Join-Path $BaseDir "tools\ventoy-windows\Ventoy2Disk.exe"

function Get-FreeDriveLetter {
    $used = (Get-Volume | Where-Object { $_.DriveLetter } | ForEach-Object { [string]$_.DriveLetter })
    foreach ($c in @('V','W','Y','Z','T','U','S','R','Q','P','O','N','M')) {
        if ($used -notcontains $c) { return $c }
    }
    throw "No free drive letter available."
}

function Assign-PartitionLetter {
    param([int]$DiskNumber, [int]$PartitionNumber, [string]$Letter)
    try {
        Add-PartitionAccessPath -DiskNumber $DiskNumber -PartitionNumber $PartitionNumber -AccessPath "${Letter}:" -ErrorAction Stop
    } catch {
        $dp = @"
select disk $DiskNumber
select partition $PartitionNumber
assign letter=$Letter
exit
"@
        $dp | diskpart | Out-Null
    }
    Start-Sleep -Seconds 2
}

function Remove-PartitionLetter {
    param([int]$DiskNumber, [int]$PartitionNumber, [string]$Letter)
    try {
        Remove-PartitionAccessPath -DiskNumber $DiskNumber -PartitionNumber $PartitionNumber -AccessPath "${Letter}:" -ErrorAction Stop
    } catch {
        $dp = @"
select disk $DiskNumber
select partition $PartitionNumber
remove letter=$Letter
exit
"@
        $dp | diskpart | Out-Null
    }
}

Write-Host "============================================================" -ForegroundColor Cyan
Write-Host "  GrubUi-Boots — Portable Windows USB Installer" -ForegroundColor Cyan
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host ""

$UsbDisks = @(Get-Disk | Where-Object { $_.BusType -eq 'USB' -and $_.OperationalStatus -eq 'Online' })
if ($UsbDisks.Count -eq 0) {
    Write-Host "ERROR: No online USB storage devices detected." -ForegroundColor Red
    exit 1
}

Write-Host "Available USB drives:" -ForegroundColor Yellow
for ($i = 0; $i -lt $UsbDisks.Count; $i++) {
    $d = $UsbDisks[$i]
    $gb = [math]::Round($d.Size / 1GB, 2)
    Write-Host ("  [{0}] Disk {1}: {2} | {3} GB | Serial: {4}" -f ($i + 1), $d.Number, $d.FriendlyName, $gb, $d.SerialNumber)
}
Write-Host ""

$sel = Read-Host "Select USB drive number [1-$($UsbDisks.Count)]"
$selIdx = 0
if (-not [int]::TryParse($sel, [ref]$selIdx) -or $selIdx -lt 1 -or $selIdx -gt $UsbDisks.Count) {
    Write-Host "ABORT: Invalid selection." -ForegroundColor Red
    exit 1
}

$TargetDisk = $UsbDisks[$selIdx - 1]
$DiskNum = [int]$TargetDisk.Number
if ($TargetDisk.BusType -ne 'USB' -or $TargetDisk.IsBoot -or $TargetDisk.IsSystem) {
    Write-Host "ABORT: Safety lock blocked non-USB or system disk." -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "Select installation mode:" -ForegroundColor Yellow
Write-Host "  [1] Fresh Install (FORMATS USB — any size, installs Ventoy + GrubUi-Boots)"
Write-Host "  [2] Update Bootloader & Theme Only (Non-destructive — keeps existing ISOs)"
$modeChoice = Read-Host "Mode [1/2]"

if ($modeChoice -eq "1") {
    if (-not (Test-Path $VentoyExe)) {
        Write-Error "Ventoy2Disk.exe not found at $VentoyExe"
        exit 1
    }

    Write-Host ""
    Write-Host "Partition table:" -ForegroundColor Yellow
    Write-Host "  [1] GPT (UEFI recommended)"
    Write-Host "  [2] MBR (Maximum Legacy BIOS compatibility)"
    $partChoice = Read-Host "Choice [1]"
    $useGpt = ($partChoice -ne "2")

    Write-Host ""
    Write-Host "Data partition filesystem:" -ForegroundColor Yellow
    Write-Host "  [1] exFAT (Recommended for any USB size and OS)"
    Write-Host "  [2] NTFS"
    $fsChoice = Read-Host "Choice [1]"
    $fsType = if ($fsChoice -eq "2") { "NTFS" } else { "EXFAT" }

    Write-Host ""
    Write-Host "WARNING: ALL DATA ON DISK $DiskNum ($($TargetDisk.FriendlyName)) WILL BE ERASED!" -ForegroundColor Red
    $confirm = Read-Host "Type YES to confirm"
    if ($confirm -ne "YES") {
        Write-Host "ABORT: Cancelled by user." -ForegroundColor Yellow
        exit 1
    }

    $vtoyArgs = @("VTOYCLI", "/I", "/PhyDrive:$DiskNum")
    if ($useGpt) { $vtoyArgs += "/GPT" }
    $vtoyArgs += "/FS:$fsType"

    Write-Host "Running Ventoy 1.1.19 CLI ($fsType, Secure Boot enabled)..." -ForegroundColor Cyan
    $proc = Start-Process -FilePath $VentoyExe -ArgumentList $vtoyArgs -WorkingDirectory (Split-Path $VentoyExe) -Wait -PassThru
    if ($proc.ExitCode -ne 0) {
        Write-Error "Ventoy2Disk.exe exited with code $($proc.ExitCode)"
        exit 1
    }
    Start-Sleep -Seconds 3
} elseif ($modeChoice -ne "2") {
    Write-Host "ABORT: Invalid mode." -ForegroundColor Red
    exit 1
}

# Refresh partitions
Update-HostStorageCache
$Parts = @(Get-Partition -DiskNumber $DiskNum | Sort-Object PartitionNumber)
if ($Parts.Count -lt 2) {
    Write-Error "Expected at least 2 partitions (Data + VTOYEFI) on Disk $DiskNum."
    exit 1
}

# 1. Update Partition 2 (VTOYEFI)
$EfiLetter = Get-FreeDriveLetter
$EfiAssigned = $false
try {
    Write-Host "Mounting VTOYEFI temporarily on ${EfiLetter}:..." -ForegroundColor Cyan
    Assign-PartitionLetter -DiskNumber $DiskNum -PartitionNumber 2 -Letter $EfiLetter
    $EfiAssigned = $true

    $EfiBootDir = "${EfiLetter}:\EFI\BOOT"
    if (-not (Test-Path $EfiBootDir)) { New-Item -ItemType Directory -Path $EfiBootDir -Force | Out-Null }

    $SrcEfi = Join-Path $PayloadEfi "grubx64_real.efi"
    $DstEfi = Join-Path $EfiBootDir "grubx64_real.efi"
    Copy-Item -Path $SrcEfi -Destination $DstEfi -Force
    Copy-Item -Path (Join-Path $PayloadEfi "ENROLL_THIS_KEY_IN_MOKMANAGER.cer") -Destination "${EfiLetter}:\ENROLL_THIS_KEY_IN_MOKMANAGER.cer" -Force

    $hSrc = (Get-FileHash -Path $SrcEfi -Algorithm SHA256).Hash
    $hDst = (Get-FileHash -Path $DstEfi -Algorithm SHA256).Hash
    if ($hSrc -ne $hDst) { throw "SHA-256 mismatch on grubx64_real.efi!" }
    Write-Host "VTOYEFI_SHA256_MATCH_OK: $hDst" -ForegroundColor Green
} finally {
    if ($EfiAssigned) {
        Remove-PartitionLetter -DiskNumber $DiskNum -PartitionNumber 2 -Letter $EfiLetter
    }
}

# 2. Update Partition 1 (Data)
$Part1 = Get-Partition -DiskNumber $DiskNum -PartitionNumber 1
$DataLetter = $Part1.DriveLetter
$DataTempAssigned = $false
if (-not $DataLetter) {
    $DataLetter = Get-FreeDriveLetter
    Assign-PartitionLetter -DiskNumber $DiskNum -PartitionNumber 1 -Letter $DataLetter
    $DataTempAssigned = $true
}

$DataRoot = "${DataLetter}:"
$VentoyDst = Join-Path $DataRoot "ventoy"
$ThemeDst = Join-Path $VentoyDst "theme\grubui_boots"
New-Item -ItemType Directory -Path $ThemeDst -Force | Out-Null

Write-Host "Copying GrubUi-Boots theme and Ventoy configuration to ${DataRoot}..." -ForegroundColor Cyan
Copy-Item -Path (Join-Path $PayloadVentoy "theme\grubui_boots\*") -Destination $ThemeDst -Recurse -Force
Copy-Item -Path (Join-Path $PayloadVentoy "ventoy.json") -Destination (Join-Path $VentoyDst "ventoy.json") -Force
Copy-Item -Path (Join-Path $PayloadVentoy "ventoy_wimboot.img") -Destination (Join-Path $VentoyDst "ventoy_wimboot.img") -Force
Copy-Item -Path (Join-Path $PayloadVentoy "ventoy_vhdboot.img") -Destination (Join-Path $VentoyDst "ventoy_vhdboot.img") -Force
Copy-Item -Path (Join-Path $PayloadRoot "autorun.ico") -Destination (Join-Path $DataRoot "autorun.ico") -Force
Copy-Item -Path (Join-Path $PayloadRoot "autorun.inf") -Destination (Join-Path $DataRoot "autorun.inf") -Force

foreach ($sub in @("Linux", "Windows", "WinPE_Rescue", "Boot_Tools")) {
    New-Item -ItemType Directory -Path (Join-Path $DataRoot "OSimages\$sub") -Force | Out-Null
}
$DropTxt = Join-Path $DataRoot "OSimages\DROP_YOUR_ISOS_HERE.txt"
if (-not (Test-Path $DropTxt)) {
    @"
GrubUi-Boots — Place your bootable images in the folders below:
- \OSimages\Linux\         (Linux ISOs: Ubuntu, Mint, Debian, Fedora, Arch, etc.)
- \OSimages\Windows\       (Windows 10/11 installers)
- \OSimages\WinPE_Rescue\  (WinPE rescue environments)
- \OSimages\Boot_Tools\    (GParted, Clonezilla, Rescuezilla, MemTest86+, etc.)
"@ | Set-Content -Path $DropTxt -Encoding UTF8
}

$hJsonSrc = (Get-FileHash -Path (Join-Path $PayloadVentoy "ventoy.json") -Algorithm SHA256).Hash
$hJsonDst = (Get-FileHash -Path (Join-Path $VentoyDst "ventoy.json") -Algorithm SHA256).Hash
if ($hJsonSrc -ne $hJsonDst) { throw "SHA-256 mismatch on ventoy.json!" }
Write-Host "VENTOY_JSON_SHA256_MATCH_OK: $hJsonDst" -ForegroundColor Green

try {
    $vol = Get-Volume -DriveLetter $DataLetter -ErrorAction SilentlyContinue
    if ($vol) {
        Set-Volume -DriveLetter $DataLetter -NewFileSystemLabel "GrubUiBoots" -ErrorAction SilentlyContinue | Out-Null
    }
} catch {}

if ($DataTempAssigned) {
    Remove-PartitionLetter -DiskNumber $DiskNum -PartitionNumber 1 -Letter $DataLetter
}

Write-Host ""
Write-Host "DONE: GrubUi-Boots installed/updated safely on Disk $DiskNum ($($TargetDisk.FriendlyName))." -ForegroundColor Green
