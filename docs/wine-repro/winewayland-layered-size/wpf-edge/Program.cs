// A narrow transparent WPF window above the border of a pane. AI-assisted (Claude), original code; LGPL-2.1-or-later.
using System;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;

static class Program
{
    static TextWriter output;
    static void Say(string text) { output.WriteLine(text); output.Flush(); }

    [STAThread]
    static void Main(string[] args)
    {
        output = new StreamWriter(args[0]);
        string mode = args.Length > 1 ? args[1] : "grow";
        if (args.Length > 2 && args[2] == "software") RenderOptions.ProcessRenderMode = System.Windows.Interop.RenderMode.SoftwareOnly;
        var app = new Application();
        var main = new Window { WindowState = WindowState.Maximized, Background = Brushes.Navy, Title = "main" };
        Window edge = null;
        int moves = 0;
        main.Loaded += (s, e) => Later(1000, () =>
        {
            double W = double.Parse(Environment.GetEnvironmentVariable("EDGEW") ?? "5"), H0 = double.Parse(Environment.GetEnvironmentVariable("EDGEH") ?? "3");
            double z = PresentationSource.FromVisual(main).CompositionTarget.TransformToDevice.M11;
            Say("tier " + (RenderCapability.Tier >> 16) + " scale " + z);
            var line = new Border { Background = Brushes.Lime, Width = 3 / z, HorizontalAlignment = HorizontalAlignment.Center, Visibility = Visibility.Hidden };
            var grid = new Grid { Background = new SolidColorBrush(Color.FromArgb(1, 255, 255, 255)), Cursor = Cursors.SizeWE };
            grid.Children.Add(line);
            edge = new Window { WindowStyle = WindowStyle.None, AllowsTransparency = true, ResizeMode = ResizeMode.NoResize, ShowInTaskbar = false,
                                ShowActivated = false, Background = Brushes.Transparent, Owner = main, Content = grid,
                                Left = -1 / z, Top = -1 / z, Width = W / z, Height = mode == "full" ? 600 / z : H0 / z };
            grid.MouseEnter += (a, b) => { line.Visibility = Visibility.Visible; };
            grid.MouseLeave += (a, b) => { line.Visibility = Visibility.Hidden; };
            grid.MouseMove += (a, b) => { moves++; };
            edge.Show();
            Later(150, () => { edge.Left = 400 / z; edge.Top = 100 / z; edge.Height = 600 / z; });
            int[] at = { 5, 100, 300, 580 };
            string seen = "";
            for (int i = 0; i < 4; i++)
            {
                int k = i;
                Later(1500 + 900 * k, () => { moves = 0; Say("AT 402 " + (100 + at[k])); });
                Later(1500 + 900 * k + 800, () => { seen += moves > 0 ? "1" : "0"; });
            }
            Later(1500 + 3600 + 200, () => { Say("END mouse " + seen + " size " + edge.ActualWidth + "x" + edge.ActualHeight); app.Shutdown(); });
        });
        app.Run(main);
    }

    static void Later(int ms, Action action)
    {
        var timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(ms) };
        timer.Tick += (s, e) => { timer.Stop(); action(); };
        timer.Start();
    }
}
