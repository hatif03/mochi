# Pack the Windows downloads from release builds of engine/ and app/. Run from the repo root.
#   dist\Mochi\                  the app folder (Mochi.exe marked as a GUI app, with its icon)
#   dist\mochi-windows-x64.zip   portable: unzip anywhere and run Mochi.exe
#   dist\Mochi-Setup-x64.exe     per-user installer, when Inno Setup's iscc is on PATH or installed
param([string]$Version = "0.2.0")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $root "dist"
$out = Join-Path $dist "Mochi"

Add-Type -TypeDefinition @"
using System; using System.IO; using System.Runtime.InteropServices;
public static class MochiExe {
    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern IntPtr BeginUpdateResource(string file, bool deleteExisting);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool UpdateResource(IntPtr h, IntPtr type, IntPtr name, ushort lang, byte[] data, uint size);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool EndUpdateResource(IntPtr h, bool discard);

    // Icon group 1 is what the ui shell loads for the window, taskbar and Explorer.
    public static void SetIcon(string exe, string ico) {
        byte[] f = File.ReadAllBytes(ico);
        int n = BitConverter.ToUInt16(f, 4);
        IntPtr h = BeginUpdateResource(exe, false);
        if (h == IntPtr.Zero) throw new Exception("BeginUpdateResource failed: " + Marshal.GetLastWin32Error());
        var group = new MemoryStream();
        var w = new BinaryWriter(group);
        w.Write((ushort)0); w.Write((ushort)1); w.Write((ushort)n);
        for (int i = 0; i < n; i++) {
            int e = 6 + 16 * i;
            int size = BitConverter.ToInt32(f, e + 8), off = BitConverter.ToInt32(f, e + 12);
            byte[] img = new byte[size];
            Array.Copy(f, off, img, 0, size);
            if (!UpdateResource(h, (IntPtr)3, (IntPtr)(i + 1), 0, img, (uint)size)) throw new Exception("RT_ICON failed: " + Marshal.GetLastWin32Error());
            w.Write(f, e, 12);
            w.Write((ushort)(i + 1));
        }
        byte[] g = group.ToArray();
        if (!UpdateResource(h, (IntPtr)14, (IntPtr)1, 0, g, (uint)g.Length)) throw new Exception("RT_GROUP_ICON failed: " + Marshal.GetLastWin32Error());
        if (!EndUpdateResource(h, false)) throw new Exception("EndUpdateResource failed: " + Marshal.GetLastWin32Error());
    }
}
"@

# The same one-field change as `editbin /SUBSYSTEM:WINDOWS`: no console window on launch.
# Pipes still work, so the app can run `Mochi.exe fetch --progress` as its download child.
function Set-GuiSubsystem([string]$exe) {
    $b = [IO.File]::ReadAllBytes($exe)
    $pe = [BitConverter]::ToInt32($b, 0x3C)
    if ($b[$pe] -ne 0x50 -or $b[$pe + 1] -ne 0x45) { throw "not a PE file: $exe" }
    $b[$pe + 0x5C] = 2
    [IO.File]::WriteAllBytes($exe, $b)
}

if (Test-Path $out) { Remove-Item -Recurse -Force $out }
New-Item -ItemType Directory -Force -Path $out | Out-Null
Copy-Item (Join-Path $root "app\mochi.exe") (Join-Path $out "Mochi.exe")
Copy-Item (Join-Path $root "engine\mochi-engine.exe") (Join-Path $out "mochi-engine.exe")
Set-GuiSubsystem (Join-Path $out "Mochi.exe")
[MochiExe]::SetIcon((Join-Path $out "Mochi.exe"), (Join-Path $root "assets\icons\mochi.ico"))
Copy-Item (Join-Path $root "LICENSE"), (Join-Path $root "NOTICE") $out
Copy-Item (Join-Path $root "docs\INSTALL.md") (Join-Path $out "INSTALL.md")

$zip = Join-Path $dist "mochi-windows-x64.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path $out -DestinationPath $zip
Write-Host "packed $zip"

$iscc = (Get-Command iscc -ErrorAction SilentlyContinue).Source
if (-not $iscc) {
    $iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe", "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe") |
        Where-Object { Test-Path $_ } | Select-Object -First 1
}
if ($iscc) {
    & $iscc /Q "/DVersion=$Version" "/DSource=$out" "/O$dist" (Join-Path $root "packaging\windows\mochi.iss")
    if ($LASTEXITCODE -ne 0) { throw "iscc failed" }
    Write-Host "packed $(Join-Path $dist 'Mochi-Setup-x64.exe')"
} else {
    Write-Host "Inno Setup not found: skipped the installer"
}
Get-ChildItem $dist -File | Where-Object { $_.Name -like "Mochi-Setup-*" -or $_.Name -like "mochi-windows-*" } | Get-FileHash -Algorithm SHA256 | Format-Table -AutoSize
