using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Interop;

namespace GameDiary.Views;

/// <summary>Вмикає темний системний заголовок вікна (Windows 10 20H1+ / Windows 11).</summary>
internal static class WindowTheme
{
    private const int DwmUseImmersiveDarkMode = 20;
    private const int DwmUseImmersiveDarkModeOld = 19;

    [DllImport("dwmapi.dll")]
    private static extern int DwmSetWindowAttribute(IntPtr hwnd, int attribute, ref int value, int size);

    public static void ApplyDarkTitleBar(Window window)
    {
        try
        {
            var hwnd = new WindowInteropHelper(window).Handle;
            int enabled = 1;
            if (DwmSetWindowAttribute(hwnd, DwmUseImmersiveDarkMode, ref enabled, sizeof(int)) != 0)
                DwmSetWindowAttribute(hwnd, DwmUseImmersiveDarkModeOld, ref enabled, sizeof(int));
        }
        catch
        {
            // Старіші системи: залишається звичайний заголовок — не критично.
        }
    }
}
