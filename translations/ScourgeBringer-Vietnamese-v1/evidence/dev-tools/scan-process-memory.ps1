param(
    [Parameter(Mandatory = $true)][int]$ProcessId,
    [Parameter(Mandatory = $true)][string[]]$Needles,
    [int]$MaxHits = 20
)

Add-Type @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public static class MemoryScanner
{
    const uint PROCESS_QUERY_INFORMATION = 0x0400;
    const uint PROCESS_VM_READ = 0x0010;
    const uint MEM_COMMIT = 0x1000;
    const uint PAGE_GUARD = 0x100;
    const uint PAGE_NOACCESS = 0x01;

    [StructLayout(LayoutKind.Sequential)]
    struct MEMORY_BASIC_INFORMATION
    {
        public IntPtr BaseAddress;
        public IntPtr AllocationBase;
        public uint AllocationProtect;
        public IntPtr RegionSize;
        public uint State;
        public uint Protect;
        public uint Type;
    }

    [DllImport("kernel32.dll", SetLastError = true)]
    static extern IntPtr OpenProcess(uint access, bool inherit, int pid);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool CloseHandle(IntPtr handle);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern IntPtr VirtualQueryEx(IntPtr process, IntPtr address, out MEMORY_BASIC_INFORMATION info, IntPtr length);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool ReadProcessMemory(IntPtr process, IntPtr address, byte[] buffer, IntPtr size, out IntPtr read);

    public static List<string> Scan(int pid, string[] needles)
    {
        var results = new List<string>();
        var patterns = new List<KeyValuePair<string, byte[]>>();
        foreach (var needle in needles)
        {
            patterns.Add(new KeyValuePair<string, byte[]>(needle + " [utf8]", System.Text.Encoding.UTF8.GetBytes(needle)));
            patterns.Add(new KeyValuePair<string, byte[]>(needle + " [utf16]", System.Text.Encoding.Unicode.GetBytes(needle)));
        }

        IntPtr process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, false, pid);
        if (process == IntPtr.Zero) throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());
        try
        {
            IntPtr address = IntPtr.Zero;
            var info = new MEMORY_BASIC_INFORMATION();
            long maxAddress = IntPtr.Size == 8 ? 0x7FFFFFFFFFFFL : 0x7FFFFFFFL;
            int mbiSize = Marshal.SizeOf(typeof(MEMORY_BASIC_INFORMATION));
            while ((long)address < maxAddress)
            {
                if (VirtualQueryEx(process, address, out info, (IntPtr)mbiSize) == IntPtr.Zero) break;
                long regionSize = (long)info.RegionSize;
                bool readable = info.State == MEM_COMMIT
                    && (info.Protect & PAGE_GUARD) == 0
                    && (info.Protect & PAGE_NOACCESS) == 0;
                if (readable && regionSize > 0 && regionSize < int.MaxValue)
                {
                    byte[] buffer = new byte[(int)regionSize];
                    IntPtr read;
                    if (ReadProcessMemory(process, info.BaseAddress, buffer, (IntPtr)buffer.Length, out read) && (long)read > 0)
                    {
                        int length = (int)read;
                        foreach (var pattern in patterns)
                        {
                            int start = 0;
                            while (start <= length - pattern.Value.Length)
                            {
                                int index = Array.IndexOf(buffer, pattern.Value[0], start);
                                if (index < 0 || index > length - pattern.Value.Length) break;
                                bool match = true;
                                for (int i = 1; i < pattern.Value.Length; i++)
                                {
                                    if (buffer[index + i] != pattern.Value[i]) { match = false; break; }
                                }
                                if (match)
                                {
                                    results.Add(string.Format("{0} @ 0x{1:X} (region 0x{2:X}, size 0x{3:X})",
                                        pattern.Key, (long)info.BaseAddress + index, (long)info.BaseAddress, regionSize));
                                    if (results.Count >= 200) return results;
                                }
                                start = index + 1;
                            }
                        }
                    }
                }
                long next = (long)info.BaseAddress + regionSize;
                if (next <= (long)address) break;
                address = (IntPtr)next;
            }
        }
        finally
        {
            CloseHandle(process);
        }
        return results;
    }
}
'@

$hits = [MemoryScanner]::Scan($ProcessId, $Needles)
$hits | Select-Object -First $MaxHits
"TOTAL_HITS=$($hits.Count)"
