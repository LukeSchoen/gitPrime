[CmdletBinding()]
param()

$nativeDll = @"
using System;
using System.Runtime.InteropServices;
namespace Probe {
  public static class NativeDll {
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)] public static extern IntPtr LoadLibrary(string lpFileName);
    [DllImport("kernel32.dll", SetLastError=true)] public static extern IntPtr GetProcAddress(IntPtr hModule, string lpProcName);
    [DllImport("kernel32.dll", SetLastError=true)] public static extern bool FreeLibrary(IntPtr hModule);
    [DllImport("kernel32.dll", SetLastError=true)] public static extern uint GetLastError();
  }
}
"@

$nativeCom = @"
using System;
using System.Runtime.InteropServices;
namespace Probe {
  public static class NativeCom {
    [DllImport("ole32.dll")] public static extern int CoInitializeEx(IntPtr pvReserved, uint dwCoInit);
    [DllImport("ole32.dll")] public static extern void CoUninitialize();
    [DllImport("ole32.dll")] public static extern int CoCreateInstance(ref Guid rclsid, IntPtr pUnkOuter, uint dwClsContext, ref Guid riid, out IntPtr ppv);
  }
}
"@

Add-Type -TypeDefinition $nativeDll -Language CSharp
Add-Type -TypeDefinition $nativeCom -Language CSharp

$dll = (Resolve-Path "$PSScriptRoot\\gitPrimeShell.dll").Path
$h = [Probe.NativeDll]::LoadLibrary($dll)
Write-Output ("HMODULE=" + $h)
if ($h -eq [IntPtr]::Zero) {
    Write-Output ('GLE=0x{0:X8}' -f [Probe.NativeDll]::GetLastError())
    exit 0
}

foreach ($name in 'DllGetClassObject', 'DllCanUnloadNow') {
    $proc = [Probe.NativeDll]::GetProcAddress($h, $name)
    Write-Output ($name + '=' + $proc)
}

[Probe.NativeDll]::FreeLibrary($h) | Out-Null

$clsid = [Guid]'A4E91B5A-9E77-4F6C-9EC6-6D7B5A8D32E1'
$iid = [Guid]'00000000-0000-0000-C000-000000000046'
[Probe.NativeCom]::CoInitializeEx([IntPtr]::Zero, 2) | Out-Null
$ptr = [IntPtr]::Zero
$hr = [Probe.NativeCom]::CoCreateInstance([ref]$clsid, [IntPtr]::Zero, 1, [ref]$iid, [ref]$ptr)
Write-Output ('CoCreateInstance HRESULT=0x{0:X8}' -f ($hr -band 0xffffffff))
Write-Output ('IUnknown=' + $ptr)
if ($ptr -ne [IntPtr]::Zero) {
    [Runtime.InteropServices.Marshal]::Release($ptr) | Out-Null
}
[Probe.NativeCom]::CoUninitialize()
