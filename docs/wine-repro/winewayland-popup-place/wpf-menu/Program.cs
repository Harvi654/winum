// A small WPF window without a taskbar button, and a popup on it. AI-assisted (Claude), original code; LGPL-2.1-or-later.
// It is 1x1, transparent and has no frame. WPF gives such a window an owner that is never shown.
// The small window has to be at 1000,740, the popup (100x300) right above it. popup-place.py looks for them on the screen.
using System;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Threading;

static class Program
{
    [DllImport("user32")] static extern IntPtr GetWindow(IntPtr h, int c);
    [DllImport("user32")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32")] static extern IntPtr GetActiveWindow();
    [DllImport("user32")] static extern int GetWindowLongW(IntPtr h, int i);
    static void Tell(string what, IntPtr h)
    {
        IntPtr o = GetWindow(h, 4);
        Console.Error.WriteLine($"{what}: style {GetWindowLongW(h, -16):x8} ex_style {GetWindowLongW(h, -20):x8} owner {(o == IntPtr.Zero ? "none" : IsWindowVisible(o) ? "visible" : "hidden")} active {GetActiveWindow() == h}");
    }
    static void Wait(int ms)
    {
        var f = new DispatcherFrame(); var t = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(ms) };
        t.Tick += (s, e) => { t.Stop(); f.Continue = false; }; t.Start(); Dispatcher.PushFrame(f);
    }
    [STAThread] static void Main(string[] args)
    {
        var main = new Window { Title = "main", Left = 0, Top = 0, Width = 1280, Height = 760, Background = new SolidColorBrush(Color.FromRgb(0, 0, 160)), WindowState = WindowState.Maximized };
        main.Show(); Wait(1500);
        foreach (bool activated in new[] { true, false })
        {
            var small = new Window { WindowStyle = WindowStyle.None, ResizeMode = ResizeMode.NoResize, AllowsTransparency = true, ShowInTaskbar = false, ShowActivated = activated,
                                     Left = 1000, Top = 740, Width = 1, Height = 1, MinWidth = 1, MinHeight = 1, Background = Brushes.Red };
            var place = new Grid(); small.Content = place;
            small.Show(); Wait(200);
            var popup = new Popup { PlacementTarget = place, Placement = PlacementMode.Top, StaysOpen = true, Width = 100, Height = 300, Child = new Border { Background = new SolidColorBrush(Color.FromRgb(0, 255, 0)) } };
            popup.IsOpen = true; Wait(500);
            Tell(activated ? "activated" : "not activated", new WindowInteropHelper(small).Handle);
            Console.WriteLine($"SHOT {(activated ? 'w' : 'x')}"); Console.Out.Flush(); Wait(1500);
            popup.IsOpen = false; small.Close(); Wait(300);
        }
        Console.WriteLine("DONE"); Environment.Exit(0);
    }
}
