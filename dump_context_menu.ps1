[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Path,

    [string]$Match
)

$resolvedPath = Resolve-Path -LiteralPath $Path -ErrorAction Stop

$source = @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

public static class ContextMenuDump
{
    private const uint CMF_NORMAL = 0x00000000;
    private const uint MF_BYPOSITION = 0x00000400;
    private const uint MF_SEPARATOR = 0x00000800;
    private const uint MIIM_BITMAP = 0x00000080;

    [StructLayout(LayoutKind.Sequential)]
    private struct BITMAP
    {
        public int bmType;
        public int bmWidth;
        public int bmHeight;
        public int bmWidthBytes;
        public ushort bmPlanes;
        public ushort bmBitsPixel;
        public IntPtr bmBits;
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct BITMAPINFOHEADER
    {
        public uint biSize;
        public int biWidth;
        public int biHeight;
        public ushort biPlanes;
        public ushort biBitCount;
        public uint biCompression;
        public uint biSizeImage;
        public int biXPelsPerMeter;
        public int biYPelsPerMeter;
        public uint biClrUsed;
        public uint biClrImportant;
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct DIBSECTION
    {
        public BITMAP dsBm;
        public BITMAPINFOHEADER dsBmih;
        public uint dsBitfields0;
        public uint dsBitfields1;
        public uint dsBitfields2;
        public IntPtr dshSection;
        public uint dsOffset;
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct MENUITEMINFO
    {
        public uint cbSize;
        public uint fMask;
        public uint fType;
        public uint fState;
        public uint wID;
        public IntPtr hSubMenu;
        public IntPtr hbmpChecked;
        public IntPtr hbmpUnchecked;
        public IntPtr dwItemData;
        public IntPtr dwTypeData;
        public uint cch;
        public IntPtr hbmpItem;
    }

    [ComImport]
    [InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    [Guid("000214E6-0000-0000-C000-000000000046")]
    private interface IShellFolder
    {
        [PreserveSig] int ParseDisplayName(IntPtr hwnd, IntPtr pbc, [MarshalAs(UnmanagedType.LPWStr)] string pszDisplayName, ref uint pchEaten, out IntPtr ppidl, ref uint pdwAttributes);
        [PreserveSig] int EnumObjects(IntPtr hwnd, int grfFlags, out IntPtr ppenumIDList);
        [PreserveSig] int BindToObject(IntPtr pidl, IntPtr pbc, ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out object ppv);
        [PreserveSig] int BindToStorage(IntPtr pidl, IntPtr pbc, ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out object ppv);
        [PreserveSig] int CompareIDs(IntPtr lParam, IntPtr pidl1, IntPtr pidl2);
        [PreserveSig] int CreateViewObject(IntPtr hwndOwner, ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out object ppv);
        [PreserveSig] int GetAttributesOf(uint cidl, [MarshalAs(UnmanagedType.LPArray)] IntPtr[] apidl, ref uint rgfInOut);
        [PreserveSig] int GetUIObjectOf(IntPtr hwndOwner, uint cidl, [MarshalAs(UnmanagedType.LPArray)] IntPtr[] apidl, ref Guid riid, IntPtr rgfReserved, out IntPtr ppv);
        [PreserveSig] int GetDisplayNameOf(IntPtr pidl, uint uFlags, out IntPtr pName);
        [PreserveSig] int SetNameOf(IntPtr hwnd, IntPtr pidl, [MarshalAs(UnmanagedType.LPWStr)] string pszName, uint uFlags, out IntPtr ppidlOut);
    }

    [ComImport]
    [InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    [Guid("000214E4-0000-0000-C000-000000000046")]
    private interface IContextMenu
    {
        [PreserveSig] int QueryContextMenu(IntPtr hmenu, uint indexMenu, uint idCmdFirst, uint idCmdLast, uint uFlags);
        [PreserveSig] int InvokeCommand(IntPtr pici);
        [PreserveSig] int GetCommandString(UIntPtr idCmd, uint uType, IntPtr pReserved, StringBuilder pszName, uint cchMax);
    }

    [DllImport("shell32.dll", CharSet = CharSet.Unicode)]
    private static extern int SHParseDisplayName(string name, IntPtr pbc, out IntPtr ppidl, uint sfgaoIn, out uint psfgaoOut);

    [DllImport("shell32.dll")]
    private static extern int SHBindToParent(IntPtr pidl, ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out IShellFolder ppv, out IntPtr ppidlLast);

    [DllImport("user32.dll")]
    private static extern IntPtr CreatePopupMenu();

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool DestroyMenu(IntPtr hMenu);

    [DllImport("user32.dll")]
    private static extern int GetMenuItemCount(IntPtr hMenu);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    private static extern int GetMenuStringW(IntPtr hMenu, uint uIDItem, StringBuilder lpString, int cchMax, uint flags);

    [DllImport("user32.dll")]
    private static extern uint GetMenuState(IntPtr hMenu, uint uId, uint uFlags);

    [DllImport("user32.dll")]
    private static extern IntPtr GetSubMenu(IntPtr hMenu, int nPos);

    [DllImport("user32.dll")]
    private static extern uint GetMenuItemID(IntPtr hMenu, int nPos);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool GetMenuItemInfoW(IntPtr hMenu, uint uItem, [MarshalAs(UnmanagedType.Bool)] bool fByPosition, ref MENUITEMINFO lpmii);

    [DllImport("gdi32.dll", EntryPoint = "GetObjectW")]
    private static extern int GetObjectW(IntPtr hgdiobj, int cbBuffer, IntPtr lpvObject);

    [DllImport("ole32.dll")]
    private static extern void CoTaskMemFree(IntPtr pv);

    private static string DescribeMenuItemIcon(IntPtr hMenu, int position)
    {
        var info = new MENUITEMINFO();
        info.cbSize = (uint)Marshal.SizeOf(typeof(MENUITEMINFO));
        info.fMask = MIIM_BITMAP;
        if (!GetMenuItemInfoW(hMenu, (uint)position, true, ref info) || info.hbmpItem == IntPtr.Zero)
        {
            return "";
        }

        int dibSize = Marshal.SizeOf(typeof(DIBSECTION));
        IntPtr buffer = Marshal.AllocHGlobal(dibSize);
        try
        {
            if (GetObjectW(info.hbmpItem, dibSize, buffer) < dibSize)
            {
                return " [icon: unreadable]";
            }

            var dib = (DIBSECTION)Marshal.PtrToStructure(buffer, typeof(DIBSECTION));
            if (dib.dsBm.bmBits == IntPtr.Zero || dib.dsBm.bmWidth <= 0 || dib.dsBm.bmHeight <= 0)
            {
                return " [icon: unreadable]";
            }

            int green = 0;
            int orange = 0;
            int neutral = 0;
            int other = 0;
            int pixels = dib.dsBm.bmWidth * dib.dsBm.bmHeight;
            for (int i = 0; i < pixels; i++)
            {
                uint pixel = unchecked((uint)Marshal.ReadInt32(dib.dsBm.bmBits, i * 4));
                int alpha = (int)(pixel >> 24);
                if (alpha < 40)
                {
                    continue;
                }

                int red = (int)((pixel >> 16) & 0xFF);
                int grn = (int)((pixel >> 8) & 0xFF);
                int blue = (int)(pixel & 0xFF);
                if (grn > red + 20 && grn > blue + 20) { green++; }
                else if (red > grn + 20 && red > blue + 20) { orange++; }
                else if (red == grn && grn == blue) { neutral++; }
                else { other++; }
            }

            string tone;
            if (orange > 0 && orange > green * 4) { tone = "orange"; }
            else if (green > 0 && green > orange * 4) { tone = "green"; }
            else if (green == 0 && orange == 0) { tone = "neutral"; }
            else { tone = "mixed"; }
            return string.Format(" [icon: {0} green={1} orange={2} neutral={3} other={4}]", tone, green, orange, neutral, other);
        }
        finally
        {
            Marshal.FreeHGlobal(buffer);
        }
    }

    public static string DumpForPath(string path)
    {
        IntPtr absolutePidl = IntPtr.Zero;
        IntPtr childPidl = IntPtr.Zero;
        IntPtr menu = IntPtr.Zero;
        IntPtr contextMenuPtr = IntPtr.Zero;
        IShellFolder parentFolder = null;
        IContextMenu contextMenu = null;

        try
        {
            uint attrs;
            int hr = SHParseDisplayName(path, IntPtr.Zero, out absolutePidl, 0, out attrs);
            Marshal.ThrowExceptionForHR(hr);

            Guid shellFolderGuid = new Guid("000214E6-0000-0000-C000-000000000046");
            hr = SHBindToParent(absolutePidl, ref shellFolderGuid, out parentFolder, out childPidl);
            Marshal.ThrowExceptionForHR(hr);

            Guid contextMenuGuid = new Guid("000214E4-0000-0000-C000-000000000046");
            hr = parentFolder.GetUIObjectOf(IntPtr.Zero, 1, new[] { childPidl }, ref contextMenuGuid, IntPtr.Zero, out contextMenuPtr);
            Marshal.ThrowExceptionForHR(hr);

            contextMenu = (IContextMenu)Marshal.GetObjectForIUnknown(contextMenuPtr);
            menu = CreatePopupMenu();
            if (menu == IntPtr.Zero)
            {
                throw new InvalidOperationException("CreatePopupMenu failed.");
            }

            hr = contextMenu.QueryContextMenu(menu, 0, 1, 0x7FFF, CMF_NORMAL);
            Marshal.ThrowExceptionForHR(hr);

            var lines = new List<string>();
            DumpMenuRecursive(menu, "", lines);
            return string.Join(Environment.NewLine, lines);
        }
        finally
        {
            if (contextMenuPtr != IntPtr.Zero)
            {
                Marshal.Release(contextMenuPtr);
            }

            if (contextMenu != null)
            {
                Marshal.ReleaseComObject(contextMenu);
            }

            if (parentFolder != null)
            {
                Marshal.ReleaseComObject(parentFolder);
            }

            if (menu != IntPtr.Zero)
            {
                DestroyMenu(menu);
            }

            if (absolutePidl != IntPtr.Zero)
            {
                CoTaskMemFree(absolutePidl);
            }
        }
    }

    private static void DumpMenuRecursive(IntPtr menu, string indent, List<string> lines)
    {
        int count = GetMenuItemCount(menu);
        for (int i = 0; i < count; i++)
        {
            uint state = GetMenuState(menu, (uint)i, MF_BYPOSITION);
            string label;

            if ((state & MF_SEPARATOR) != 0)
            {
                label = "<separator>";
            }
            else
            {
                var buffer = new StringBuilder(512);
                int copied = GetMenuStringW(menu, (uint)i, buffer, buffer.Capacity, MF_BYPOSITION);
                label = copied > 0 ? buffer.ToString().Replace("&", "") : "<unnamed>";
            }

            uint commandId = GetMenuItemID(menu, i);
            IntPtr subMenu = GetSubMenu(menu, i);
            string suffix = subMenu != IntPtr.Zero ? " ->" : "";
            string idText = commandId == 0xFFFFFFFF ? "" : string.Format(" [id={0}]", commandId);
            string iconText = (state & MF_SEPARATOR) != 0 ? "" : DescribeMenuItemIcon(menu, i);

            lines.Add(string.Format("{0}{1}: {2}{3}{4}{5}", indent, i, label, idText, suffix, iconText));

            if (subMenu != IntPtr.Zero)
            {
                DumpMenuRecursive(subMenu, indent + "  ", lines);
            }
        }
    }
}
'@

Add-Type -TypeDefinition $source -Language CSharp

$dump = [ContextMenuDump]::DumpForPath($resolvedPath.Path)

Write-Output "Context menu for: $($resolvedPath.Path)"
Write-Output ""

if ([string]::IsNullOrWhiteSpace($Match)) {
    Write-Output $dump
    exit 0
}

$lines = $dump -split "`r?`n"
$matched = $lines | Where-Object { $_ -match [regex]::Escape($Match) }

if ($matched.Count -eq 0) {
    Write-Output "No menu entries matched: $Match"
    exit 0
}

Write-Output "Matching entries for: $Match"
$matched
