using System;
using System.Runtime.InteropServices;

namespace Titanium.Interop;

public static class NativeTitanium
{
    private const string Library = "titanium";

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr titanium_compiler_version();

    [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
    private static extern int titanium_validate_source(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string source,
        byte[] errorBuffer,
        UIntPtr errorBufferSize);

    public static string Version =>
        Marshal.PtrToStringUTF8(titanium_compiler_version()) ?? "unknown";

    public static void Validate(string source)
    {
        var error = new byte[2048];
        var status = titanium_validate_source(source, error, (UIntPtr)error.Length);
        if (status != 0)
            throw new ArgumentException(
                System.Text.Encoding.UTF8.GetString(error).TrimEnd('\0'), nameof(source));
    }
}
