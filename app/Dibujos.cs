// Dibujos.cs: the controllers, drawn here (no image files): on the window's cards and on the GamePad's screen.
using System;
using System.Globalization;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

static class Dibujos
{
    public const int W = 854, H = 480;
    static readonly Typeface Normal = new Typeface("Segoe UI"), Fuerte = new Typeface(new FontFamily("Segoe UI"), FontStyles.Normal, FontWeights.SemiBold, FontStretches.Normal);

    public static Color C(string s) { return (Color)ColorConverter.ConvertFromString(s); }
    static Brush B(string s) { var b = new SolidColorBrush(C(s)); b.Freeze(); return b; }
    static Pen P(string s, double w) { return new Pen(B(s), w) { StartLineCap = PenLineCap.Round, EndLineCap = PenLineCap.Round, LineJoin = PenLineJoin.Round }; }
    static Brush Vertical(string a, string b) { return new LinearGradientBrush(C(a), C(b), 90); }

    static void Text(DrawingContext d, string s, Typeface f, double size, Brush b, double cx, double cy)
    {
#pragma warning disable 618
        var t = new FormattedText(s, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, f, size, b);
#pragma warning restore 618
        d.DrawText(t, new Point(cx - t.Width / 2, cy - t.Height / 2));
    }

    // The right half of an outline, from the top middle to the bottom middle, and its mirror image.
    static Geometry Mirrored(string half)
    {
        var right = Geometry.Parse(half + " Z").Clone();
        var left = right.Clone();
        left.Transform = new ScaleTransform(-1, 1);
        var g = Geometry.Combine(right, left, GeometryCombineMode.Union, null, 0.05, ToleranceType.Absolute);
        g.Freeze();
        return g;
    }

    static void Stick(DrawingContext d, double x, double y, double r, string ring, string top)
    {
        d.DrawEllipse(B(ring), P("#66000000", 1.5), new Point(x, y), r, r);
        d.DrawEllipse(Vertical(top, "#15181E"), P("#55000000", 1), new Point(x, y - 1), r * 0.76, r * 0.76);
        d.DrawEllipse(null, P("#33FFFFFF", 1.2), new Point(x, y - 1), r * 0.52, r * 0.52);
    }

    static void Cross(DrawingContext d, double x, double y, double r, double w, string fill, string edge)
    {
        var g = Geometry.Combine(new RectangleGeometry(new Rect(x - r, y - w, 2 * r, 2 * w), 4, 4),
                                 new RectangleGeometry(new Rect(x - w, y - r, 2 * w, 2 * r), 4, 4), GeometryCombineMode.Union, null);
        d.DrawGeometry(B(fill), P(edge, 1.5), g);
    }

    static readonly string[] Letters = { "A", "B", "X", "Y" }, Colours = { "#7CC443", "#E8483F", "#3D8BE0", "#F2B632" };

    // The four buttons as they are under the thumb on the GamePad. The place of each letter is the layout's.
    public static void Rombo(DrawingContext d, bool xbox, double x, double y, double off, double r)
    {
        // which place (0 bottom, 1 right, 2 left, 3 top) A, B, X, Y have
        int[] at = xbox ? new[] { 0, 1, 2, 3 } : new[] { 1, 0, 3, 2 };
        for (int i = 0; i < 4; i++)
        {
            double bx = x + (at[i] == 1 ? off : at[i] == 2 ? -off : 0), by = y + (at[i] == 0 ? off : at[i] == 3 ? -off : 0);
            d.DrawEllipse(Vertical("#2B313B", "#14171C"), P(Colours[i], r * 0.13), new Point(bx, by), r, r);
            Text(d, Letters[i], Fuerte, r * 1.25, B(Colours[i]), bx, by);
        }
    }

    public static void Figuras(DrawingContext d, double x, double y, double off, double r)
    {
        d.DrawEllipse(Vertical("#2B313B", "#14171C"), P("#4A5360", 1.2), new Point(x, y + off), r, r);
        d.DrawEllipse(Vertical("#2B313B", "#14171C"), P("#4A5360", 1.2), new Point(x + off, y), r, r);
        d.DrawEllipse(Vertical("#2B313B", "#14171C"), P("#4A5360", 1.2), new Point(x - off, y), r, r);
        d.DrawEllipse(Vertical("#2B313B", "#14171C"), P("#4A5360", 1.2), new Point(x, y - off), r, r);
        double s = r * 0.42, w = r * 0.16;
        d.DrawLine(P("#7FA8F0", w), new Point(x - s, y + off - s), new Point(x + s, y + off + s));
        d.DrawLine(P("#7FA8F0", w), new Point(x - s, y + off + s), new Point(x + s, y + off - s));
        d.DrawEllipse(null, P("#F0686C", w), new Point(x + off, y), s * 1.1, s * 1.1);
        d.DrawRectangle(null, P("#E58CC0", w), new Rect(x - off - s, y - s, 2 * s, 2 * s));
        d.DrawGeometry(null, P("#45CDB1", w), Geometry.Parse(string.Format(CultureInfo.InvariantCulture, "M{0},{1} L{2},{3} L{4},{3} Z",
            x, y - off - s * 1.2, x + s * 1.15, y - off + s * 0.8, x - s * 1.15)));
    }

    static readonly Geometry CuerpoXbox = Mirrored("M0,-84 L62,-84 C82,-84 92,-98 122,-97 C156,-96 176,-78 188,-46 C208,8 232,84 214,122 C202,146 176,140 156,116 C138,95 126,76 100,72 C70,68 40,70 0,70"),
        GatillosXbox = Mirrored("M0,-70 L64,-88 C70,-112 92,-126 118,-122 C146,-118 160,-100 162,-78 L120,-60 L0,-60"),
        CuerpoPs4 = Mirrored("M0,-80 L84,-80 C92,-92 104,-96 124,-96 C150,-96 166,-90 174,-70 C196,-14 226,74 210,118 C200,142 174,138 160,112 C148,88 138,68 126,58 C114,50 96,52 82,56 C64,62 40,58 0,58"),
        GatillosPs4 = Mirrored("M90,-70 L92,-96 C94,-112 104,-118 124,-118 C144,-118 158,-112 162,-96 L164,-70 L90,-70");

    public static void Xbox(DrawingContext d, bool layoutXbox)
    {
        d.DrawGeometry(Vertical("#4A515D", "#262B33"), P("#11141A", 2), GatillosXbox);
        d.DrawGeometry(Vertical("#F3F5F8", "#B9C1CC"), P("#8A94A2", 2), CuerpoXbox);
        Stick(d, -118, -30, 33, "#8E97A4", "#4A515D");
        d.DrawEllipse(B("#A7B0BC"), P("#7E8896", 1.2), new Point(-56, 32), 32, 32);
        Cross(d, -56, 32, 24, 8, "#3A414C", "#20252D");
        Stick(d, 56, 32, 33, "#8E97A4", "#4A515D");
        Rombo(d, layoutXbox, 118, -30, 25, 13.5);
        d.DrawEllipse(Vertical("#FFFFFF", "#C5CDD8"), P("#8A94A2", 1.5), new Point(0, -38), 21, 21);
        d.DrawEllipse(null, P("#7CC443", 4), new Point(0, -38), 14, 14);
        d.DrawEllipse(B("#7CC443"), null, new Point(0, -38), 5, 5);
        d.DrawGeometry(B("#5B6470"), null, Geometry.Parse("M-52,-38 L-41,-45 L-41,-31 Z M52,-38 L41,-45 L41,-31 Z"));
    }

    public static void Ps4(DrawingContext d)
    {
        d.DrawGeometry(Vertical("#3A414D", "#171B22"), P("#0B0E13", 2), GatillosPs4);
        d.DrawGeometry(Vertical("#3B424E", "#1B2028"), P("#59636F", 2), CuerpoPs4);
        d.DrawRoundedRectangle(B("#4FA3FF"), null, new Rect(-52, -84, 104, 6), 3, 3);
        d.DrawRoundedRectangle(Vertical("#2C323C", "#1E232B"), P("#626D7B", 1.5), new Rect(-62, -76, 124, 68), 7, 7);
        d.DrawEllipse(B("#2A303A"), P("#525C69", 1.2), new Point(-124, -30), 36, 36);
        Cross(d, -124, -30, 25, 8.5, "#12151A", "#6B7685");
        Figuras(d, 124, -30, 25, 13.5);
        Stick(d, -58, 30, 31, "#0F1217", "#4A515D");
        Stick(d, 58, 30, 31, "#0F1217", "#4A515D");
        d.DrawRoundedRectangle(B("#0F1217"), P("#525C69", 1), new Rect(-82, -72, 9, 20), 4.5, 4.5);
        d.DrawRoundedRectangle(B("#0F1217"), P("#525C69", 1), new Rect(73, -72, 9, 20), 4.5, 4.5);
        d.DrawEllipse(B("#0F1217"), P("#6B7685", 1.5), new Point(0, 30), 9, 9);
    }

    // what the GamePad shows in "Solo mando"
    static DrawingVisual Pantalla(bool ps4, bool layoutXbox)
    {
        var v = new DrawingVisual();
        using (var d = v.RenderOpen())
        {
            d.DrawRectangle(B("#0B121F"), null, new Rect(0, 0, W, H));
            d.DrawEllipse(new RadialGradientBrush(C(ps4 ? "#3A2F6FD0" : "#3A4FA83A"), C(ps4 ? "#002F6FD0" : "#004FA83A")), null, new Point(W / 2, 215), 400, 260);
            d.PushTransform(new TranslateTransform(W / 2, 205));
            d.PushTransform(new ScaleTransform(1.18, 1.18));
            if (ps4) Ps4(d); else Xbox(d, layoutXbox);
            d.Pop(); d.Pop();
            Text(d, T.S(ps4 ? "g_ps4" : "g_xbox"), Fuerte, 30, B("#EFF7FF"), W / 2, 396);
            Text(d, T.S("g_toca"), Normal, 18, B("#93A6BD"), W / 2, 436);
        }
        return v;
    }

    static BitmapSource Render(Visual v)
    {
        var b = new RenderTargetBitmap(W, H, 96, 96, PixelFormats.Pbgra32);
        b.Render(v);
        return b;
    }

    public static byte[] PantallaBgra(bool ps4, bool layoutXbox)
    {
        var px = new byte[W * H * 4];
        Render(Pantalla(ps4, layoutXbox)).CopyPixels(px, W * 4, 0);
        return px;
    }

    public static ImageSource Mando(bool ps4, bool layoutXbox)
    {
        var g = new DrawingGroup();
        using (var d = g.Open()) { if (ps4) Ps4(d); else Xbox(d, layoutXbox); }
        g.Freeze();
        return new DrawingImage(g);
    }

    public static ImageSource Botones(int kind)            // 0 Xbox, 1 Nintendo, 2 PS4
    {
        var g = new DrawingGroup();
        using (var d = g.Open()) { if (kind == 2) Figuras(d, 0, 0, 25, 13.5); else Rombo(d, kind == 0, 0, 0, 25, 13.5); }
        g.Freeze();
        return new DrawingImage(g);
    }

    public static void Guardar(string folder)              // --dibujos FOLDER: to look at them
    {
        for (int i = 0; i < 3; i++)
        {
            var e = new PngBitmapEncoder();
            e.Frames.Add(BitmapFrame.Create(Render(Pantalla(i == 2, i == 0))));
            using (var f = System.IO.File.Create(System.IO.Path.Combine(folder, new[] { "logo_xbox.png", "logo_nintendo.png", "logo_ps4.png" }[i]))) e.Save(f);
        }
    }
}
