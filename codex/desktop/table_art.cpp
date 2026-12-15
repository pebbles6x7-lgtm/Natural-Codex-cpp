#include "table_art.hpp"

#include <shlwapi.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace desktop {

namespace {

using namespace Gdiplus;

Color rgb(COLORREF value, BYTE alpha = 255) {
    return Color(alpha, GetRValue(value), GetGValue(value), GetBValue(value));
}

Color darken(const Color& color, float factor) {
    return Color(color.GetA(),
                 static_cast<BYTE>(std::clamp(color.GetR() * factor, 0.0f, 255.0f)),
                 static_cast<BYTE>(std::clamp(color.GetG() * factor, 0.0f, 255.0f)),
                 static_cast<BYTE>(std::clamp(color.GetB() * factor, 0.0f, 255.0f)));
}

float stroke(REAL width, float scale) {
    return std::max(1.0f, width * scale);
}

void addRounded(GraphicsPath& path, REAL x, REAL y, REAL w, REAL h, REAL radius) {
    radius = std::min(radius, std::min(w, h) * 0.5f);
    const REAL d = radius * 2.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void fillRound(Graphics& g, const Color& color, REAL x, REAL y, REAL w, REAL h, REAL radius) {
    GraphicsPath path;
    addRounded(path, x, y, w, h, radius);
    SolidBrush brush(color);
    g.FillPath(&brush, &path);
}

void outlineRound(Graphics& g, const Color& color, REAL width, REAL x, REAL y, REAL w, REAL h, REAL radius) {
    GraphicsPath path;
    addRounded(path, x, y, w, h, radius);
    Pen pen(color, width);
    g.DrawPath(&pen, &path);
}

void centeredText(Graphics& g, const wchar_t* text, REAL x, REAL y, REAL w, REAL h,
                  REAL size, const Color& color, bool bold, const wchar_t* family) {
    Font font(family, size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
    SolidBrush brush(color);
    g.DrawString(text, -1, &font, RectF(x, y, w, h), &format, &brush);
}

void paintMark(Graphics& g, RectF area, Mark mark, const Color& color, const Color& paper) {
    const float x = area.X;
    const float y = area.Y;
    const float w = area.Width;
    const float h = area.Height;
    const float px = std::max(1.0f, w * 0.055f);
    SolidBrush solid(color);
    SolidBrush cut(paper);
    Pen edge(color, px);
    Pen paperPen(paper, std::max(1.0f, w * 0.045f));

    auto ellipse = [&](float a, float b, float c, float d) {
        g.FillEllipse(&solid, x + w * a, y + h * b, w * c, h * d);
    };
    auto cutEllipse = [&](float a, float b, float c, float d) {
        g.FillEllipse(&cut, x + w * a, y + h * b, w * c, h * d);
    };
    auto line = [&](Pen& pen, float a, float b, float c, float d) {
        g.DrawLine(&pen, x + w * a, y + h * b, x + w * c, y + h * d);
    };

    switch (mark) {
        case Mark::Empty:
            fillRound(g, rgb(RGB(245, 225, 160)), x + w * 0.12f, y + h * 0.16f,
                      w * 0.76f, h * 0.68f, w * 0.14f);
            outlineRound(g, color, px, x + w * 0.12f, y + h * 0.16f,
                         w * 0.76f, h * 0.68f, w * 0.14f);
            break;
        case Mark::Closed:
            fillRound(g, color, x + w * 0.10f, y + h * 0.14f, w * 0.80f, h * 0.72f, w * 0.16f);
            break;
        case Mark::Fungi:
            g.FillRectangle(&solid, x + w * 0.39f, y + h * 0.42f, w * 0.22f, h * 0.47f);
            g.FillEllipse(&solid, x + w * 0.08f, y + h * 0.10f, w * 0.84f, h * 0.48f);
            g.FillRectangle(&cut, x + w * 0.24f, y + h * 0.53f, w * 0.52f, h * 0.055f);
            cutEllipse(0.28f, 0.20f, 0.11f, 0.10f);
            cutEllipse(0.54f, 0.15f, 0.12f, 0.11f);
            cutEllipse(0.45f, 0.34f, 0.09f, 0.08f);
            cutEllipse(0.66f, 0.34f, 0.08f, 0.07f);
            break;
        case Mark::Plant: {
            GraphicsPath leaf;
            leaf.StartFigure();
            leaf.AddBezier(x + w * 0.18f, y + h * 0.80f,
                           x + w * 0.02f, y + h * 0.52f,
                           x + w * 0.30f, y + h * 0.10f,
                           x + w * 0.88f, y + h * 0.12f);
            leaf.AddBezier(x + w * 0.88f, y + h * 0.12f,
                           x + w * 0.86f, y + h * 0.56f,
                           x + w * 0.60f, y + h * 0.85f,
                           x + w * 0.18f, y + h * 0.80f);
            leaf.CloseFigure();
            g.FillPath(&solid, &leaf);
            line(paperPen, 0.27f, 0.74f, 0.74f, 0.26f);
            line(paperPen, 0.44f, 0.55f, 0.57f, 0.51f);
            g.DrawLine(&edge, x + w * 0.08f, y + h * 0.92f, x + w * 0.28f, y + h * 0.73f);
            break;
        }
        case Mark::Animal:
            ellipse(0.08f, 0.14f, 0.38f, 0.35f);
            ellipse(0.54f, 0.14f, 0.38f, 0.35f);
            ellipse(0.17f, 0.46f, 0.31f, 0.36f);
            ellipse(0.52f, 0.46f, 0.31f, 0.36f);
            g.FillEllipse(&solid, x + w * 0.46f, y + h * 0.22f, w * 0.08f, h * 0.55f);
            cutEllipse(0.22f, 0.23f, 0.10f, 0.10f);
            cutEllipse(0.68f, 0.23f, 0.10f, 0.10f);
            cutEllipse(0.25f, 0.56f, 0.07f, 0.07f);
            cutEllipse(0.68f, 0.56f, 0.07f, 0.07f);
            line(paperPen, 0.48f, 0.24f, 0.38f, 0.06f);
            line(paperPen, 0.52f, 0.24f, 0.62f, 0.06f);
            break;
        case Mark::Insect:
            ellipse(0.35f, 0.24f, 0.30f, 0.58f);
            ellipse(0.42f, 0.06f, 0.16f, 0.18f);
            for (int n = 0; n < 3; ++n) {
                line(edge, 0.36f, 0.36f + n * 0.13f, 0.04f, 0.25f + n * 0.18f);
                line(edge, 0.64f, 0.36f + n * 0.13f, 0.96f, 0.25f + n * 0.18f);
            }
            line(paperPen, 0.50f, 0.26f, 0.50f, 0.74f);
            line(paperPen, 0.46f, 0.46f, 0.54f, 0.46f);
            line(paperPen, 0.46f, 0.60f, 0.54f, 0.60f);
            break;
        case Mark::Feather: {
            GraphicsPath feather;
            feather.StartFigure();
            feather.AddBezier(x + w * 0.20f, y + h * 0.84f,
                              x + w * 0.08f, y + h * 0.54f,
                              x + w * 0.36f, y + h * 0.16f,
                              x + w * 0.88f, y + h * 0.08f);
            feather.AddBezier(x + w * 0.88f, y + h * 0.08f,
                              x + w * 0.86f, y + h * 0.48f,
                              x + w * 0.62f, y + h * 0.73f,
                              x + w * 0.20f, y + h * 0.84f);
            feather.CloseFigure();
            g.FillPath(&solid, &feather);
            line(paperPen, 0.26f, 0.78f, 0.73f, 0.22f);
            line(paperPen, 0.45f, 0.55f, 0.60f, 0.50f);
            g.DrawLine(&edge, x + w * 0.10f, y + h * 0.94f, x + w * 0.28f, y + h * 0.75f);
            break;
        }
        case Mark::Potion:
            g.FillEllipse(&solid, x + w * 0.17f, y + h * 0.42f, w * 0.66f, h * 0.50f);
            g.FillRectangle(&solid, x + w * 0.38f, y + h * 0.12f, w * 0.24f, h * 0.38f);
            g.FillRectangle(&cut, x + w * 0.33f, y + h * 0.08f, w * 0.34f, h * 0.055f);
            g.FillEllipse(&cut, x + w * 0.27f, y + h * 0.55f, w * 0.46f, h * 0.10f);
            cutEllipse(0.42f, 0.78f, 0.09f, 0.07f);
            break;
        case Mark::Scroll:
            fillRound(g, color, x + w * 0.16f, y + h * 0.10f, w * 0.68f, h * 0.80f, w * 0.12f);
            line(paperPen, 0.28f, 0.32f, 0.72f, 0.32f);
            line(paperPen, 0.28f, 0.50f, 0.72f, 0.50f);
            line(paperPen, 0.28f, 0.68f, 0.62f, 0.68f);
            break;
        case Mark::Spirit: {
            const Color petals[] = {
                rgb(RGB(214, 90, 68)), rgb(RGB(141, 94, 155)),
                rgb(RGB(106, 157, 85)), rgb(RGB(91, 143, 181))
            };
            const float cx = x + w * 0.5f;
            const float cy = y + h * 0.5f;
            for (int i = 0; i < 4; ++i) {
                const float angle = static_cast<float>(i) * 1.5707963f - 1.5707963f;
                SolidBrush petal(petals[i]);
                g.FillEllipse(&petal, cx + std::cos(angle) * w * 0.23f - w * 0.17f,
                              cy + std::sin(angle) * h * 0.23f - h * 0.21f,
                              w * 0.34f, h * 0.42f);
            }
            g.FillEllipse(&cut, cx - w * 0.08f, cy - h * 0.10f, w * 0.16f, h * 0.20f);
            break;
        }
        case Mark::Starter: {
            PointF points[] = {
                PointF(x + w * 0.50f, y + h * 0.04f),
                PointF(x + w * 0.94f, y + h * 0.50f),
                PointF(x + w * 0.50f, y + h * 0.96f),
                PointF(x + w * 0.06f, y + h * 0.50f)
            };
            Pen outline(color, std::max(1.0f, w * 0.075f));
            g.DrawPolygon(&outline, points, 4);
            g.FillEllipse(&solid, x + w * 0.40f, y + h * 0.38f, w * 0.20f, h * 0.24f);
            break;
        }
    }
}

struct Palette {
    Color field;
    Color deep;
    Color emblem;
};

Palette paletteFor(Mark emblem, bool starter) {
    COLORREF field = RGB(214, 90, 68);
    switch (emblem) {
        case Mark::Plant: field = RGB(106, 157, 85); break;
        case Mark::Animal: field = RGB(91, 143, 181); break;
        case Mark::Insect: field = RGB(141, 94, 155); break;
        case Mark::Fungi: field = RGB(214, 90, 68); break;
        case Mark::Spirit: field = RGB(112, 137, 126); break;
        default: field = RGB(224, 205, 165); break;
    }
    if (starter) field = RGB(224, 205, 165);
    const Color color = rgb(field);
    return {color, darken(color, 0.48f), darken(color, 0.72f)};
}

const Color kPaper = rgb(RGB(243, 232, 204));
const Color kInk = rgb(RGB(43, 36, 28));
const Color kGold = rgb(RGB(200, 155, 60));
const Color kPale = rgb(RGB(245, 225, 160));
const Color kBlocked = rgb(RGB(71, 58, 42));

void drawSpiritCard(Graphics& g, REAL x, REAL y, REAL scale, bool selected) {
    const auto X = [&](REAL value) { return x + value * scale; };
    const auto Y = [&](REAL value) { return y + value * scale; };
    const REAL w = 300.0f * scale;
    const REAL h = 200.0f * scale;
    const REAL s = scale;

    fillRound(g, Color(55, 20, 30, 22), X(3), Y(4), w, h, 12 * s);
    fillRound(g, rgb(RGB(252, 249, 241)), X(0), Y(0), w, h, 12 * s);
    outlineRound(g, kGold, stroke(2.2f, s), X(0), Y(0), w, h, 12 * s);
    outlineRound(g, Color(180, 200, 155, 60), stroke(1.0f, s),
                 X(8), Y(8), 284 * s, 184 * s, 9 * s);

    const Color cornerColors[] = {
        rgb(RGB(214, 90, 68)), rgb(RGB(106, 157, 85)),
        rgb(RGB(91, 143, 181)), rgb(RGB(141, 94, 155))
    };
    const float cornerX[] = {18.0f, 232.0f, 18.0f, 232.0f};
    const float cornerY[] = {18.0f, 18.0f, 122.0f, 122.0f};
    for (int i = 0; i < 4; ++i) {
        fillRound(g, cornerColors[i], X(cornerX[i]), Y(cornerY[i]), 50 * s, 42 * s, 7 * s);
        outlineRound(g, rgb(RGB(252, 249, 241)), stroke(1.2f, s),
                     X(cornerX[i]), Y(cornerY[i]), 50 * s, 42 * s, 7 * s);
    }

    const Pen ring(Color(150, 186, 143, 71), stroke(1.3f, s));
    g.DrawEllipse(&ring, X(84), Y(34), 132 * s, 132 * s);
    g.DrawEllipse(&ring, X(94), Y(44), 112 * s, 112 * s);

    auto petal = [&](const Color& color, REAL px, REAL py, REAL pw, REAL ph) {
        SolidBrush brush(color);
        g.FillEllipse(&brush, X(px), Y(py), pw * s, ph * s);
    };
    petal(rgb(RGB(214, 90, 68)), 132, 48, 36, 48);
    petal(rgb(RGB(106, 157, 85)), 166, 80, 48, 36);
    petal(rgb(RGB(91, 143, 181)), 132, 114, 36, 48);
    petal(rgb(RGB(141, 94, 155)), 86, 80, 48, 36);
    SolidBrush white(rgb(RGB(252, 249, 241)));
    g.FillEllipse(&white, X(133), Y(82), 34 * s, 34 * s);
    outlineRound(g, kGold, stroke(1.3f, s), X(133), Y(82), 34 * s, 34 * s, 17 * s);
    outlineRound(g, kGold, stroke(1.0f, s), X(144), Y(93), 12 * s, 12 * s, 6 * s);

    centeredText(g, L"Spirit", X(30), Y(170), 240 * s, 24 * s,
                 std::max(8.0f, 15.0f * s), darken(kGold, 0.72f), true,
                 s > 0.55f ? L"Georgia" : L"Segoe UI");

    if (selected) {
        outlineRound(g, kGold, std::max(2.0f, 2.3f * s), X(1), Y(1), w - 2 * s, h - 2 * s, 11 * s);
    }
}

} // namespace

void drawMark(HDC dc, RECT area, Mark mark, COLORREF color, COLORREF paper) {
    POINT points[] = {{area.left, area.top}, {area.right, area.bottom}};
    LPtoDP(dc, points, 2);
    const int saved = SaveDC(dc);
    SetMapMode(dc, MM_TEXT);
    {
        Graphics g(dc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
        paintMark(g, RectF(static_cast<REAL>(points[0].x), static_cast<REAL>(points[0].y),
                           static_cast<REAL>(points[1].x - points[0].x),
                           static_cast<REAL>(points[1].y - points[0].y)),
                  mark, rgb(color), rgb(paper));
        g.Flush();
    }
    RestoreDC(dc, saved);
}

void drawCard(HDC dc, RECT area, const CardArt& art, bool selected, bool compact) {
    POINT points[] = {{area.left, area.top}, {area.right, area.bottom}};
    LPtoDP(dc, points, 2);
    const REAL aw = static_cast<REAL>(points[1].x - points[0].x);
    const REAL ah = static_cast<REAL>(points[1].y - points[0].y);
    REAL cw = aw;
    REAL ch = cw * 2.0f / 3.0f;
    if (ch > ah) {
        ch = ah;
        cw = ch * 1.5f;
    }
    if (cw < 4.0f || ch < 4.0f) return;
    const REAL cx = static_cast<REAL>(points[0].x) + (aw - cw) * 0.5f;
    const REAL cy = static_cast<REAL>(points[0].y) + (ah - ch) * 0.5f;
    const REAL s = cw / 300.0f;

    const int saved = SaveDC(dc);
    SetMapMode(dc, MM_TEXT);
    {
        Graphics g(dc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

        const auto X = [&](REAL value) { return cx + value * s; };
        const auto Y = [&](REAL value) { return cy + value * s; };
        const REAL w = 300.0f * s;
        const REAL h = 200.0f * s;

        const Palette palette = paletteFor(art.emblem, art.starter);
        const Color field = art.gold ? darken(palette.field, 0.88f) : palette.field;
        const Color iconColor = art.gold ? rgb(RGB(126, 92, 42)) : palette.deep;

        fillRound(g, Color(60, 20, 28, 16), X(3), Y(4), w, h, 12 * s);

        if (art.gold) {
            LinearGradientBrush goldBrush(
                PointF(X(0), Y(0)), PointF(X(300), Y(200)),
                Color(255, 231, 197, 118), Color(255, 153, 106, 47));
            GraphicsPath outer;
            addRounded(outer, X(0), Y(0), w, h, 12 * s);
            g.FillPath(&goldBrush, &outer);
            outlineRound(g, Color(255, 105, 70, 27), stroke(1.6f, s),
                         X(0), Y(0), w, h, 12 * s);
            fillRound(g, kPaper, X(7), Y(7), 286 * s, 186 * s, 9 * s);
            outlineRound(g, Color(160, 115, 55, 25), stroke(1.0f, s),
                         X(7), Y(7), 286 * s, 186 * s, 9 * s);
        } else {
            fillRound(g, kPaper, X(0), Y(0), w, h, 12 * s);
            outlineRound(g, Color(255, 113, 92, 60), stroke(1.5f, s),
                         X(0), Y(0), w, h, 12 * s);
        }

        const REAL fieldX = X(art.gold ? 14.0f : 9.0f);
        const REAL fieldY = Y(art.gold ? 14.0f : 9.0f);
        const REAL fieldW = (art.gold ? 272 : 282) * s;
        const REAL fieldH = (compact ? (art.gold ? 172 : 182) : (art.gold ? 150 : 158)) * s;
        const RectF fieldRect(fieldX, fieldY, fieldW, fieldH);

        GraphicsPath fieldPath;
        addRounded(fieldPath, fieldX, fieldY, fieldW, fieldH, 6 * s);
        g.SetClip(&fieldPath);
        {
            SolidBrush fill(field);
            g.FillRectangle(&fill, fieldRect);
            LinearGradientBrush shade(PointF(X(0), Y(0)), PointF(X(0), Y(200)),
                                      Color(0, 0, 0, 0), Color(45, 0, 0, 0));
            g.FillRectangle(&shade, fieldRect);

            const bool lightField = art.starter || art.back;
            const float spacing = std::max(4.0f, 16.0f * s);
            const float dot = std::max(0.55f, 1.35f * s);
            SolidBrush dots(lightField ? Color(50, 71, 58, 42) : Color(58, 255, 255, 255));
            for (float py = fieldY + spacing; py < fieldY + fieldH; py += spacing) {
                for (float px2 = fieldX + spacing; px2 < fieldX + fieldW; px2 += spacing) {
                    g.FillEllipse(&dots, px2 - dot, py - dot, dot * 2.0f, dot * 2.0f);
                }
            }
        }
        g.ResetClip();
        outlineRound(g, darken(field, 0.52f), stroke(1.4f, s),
                     fieldX, fieldY, fieldW, fieldH, 6 * s);
        if (art.gold) {
            outlineRound(g, Color(160, 230, 200, 130), stroke(0.9f, s),
                         X(18), Y(18), 264 * s, (compact ? 164 : 142) * s, 4 * s);
        }

        const REAL boxW = 68.0f * s;
        const REAL boxH = 46.0f * s;
        const REAL pad = 5.0f * s;
        for (int i = 0; i < 4; ++i) {
            const REAL bx = (i % 2 == 0) ? fieldX + pad : fieldX + fieldW - pad - boxW;
            const REAL by = (i < 2) ? fieldY + pad : fieldY + fieldH - pad - boxH;
            const Mark mark = art.corners[static_cast<std::size_t>(i)];
            if (mark == Mark::Closed) {
                fillRound(g, kBlocked, bx, by, boxW, boxH, 7 * s);
                outlineRound(g, Color(160, 30, 24, 16), stroke(1.0f, s),
                             bx, by, boxW, boxH, 7 * s);
            } else if (mark == Mark::Empty) {
                fillRound(g, kPale, bx, by, boxW, boxH, 7 * s);
                outlineRound(g, Color(255, 128, 100, 62), stroke(1.1f, s),
                             bx, by, boxW, boxH, 7 * s);
            } else {
                fillRound(g, rgb(RGB(250, 243, 226)), bx, by, boxW, boxH, 7 * s);
                outlineRound(g, Color(255, 128, 100, 62), stroke(1.1f, s),
                             bx, by, boxW, boxH, 7 * s);
                paintMark(g, RectF(bx + boxW * 0.13f, by + boxH * 0.08f,
                                   boxW * 0.74f, boxH * 0.84f),
                          mark,
                          art.gold ? rgb(RGB(126, 92, 42)) : palette.deep,
                          rgb(RGB(250, 243, 226)));
            }
        }

        const float emblemSize = std::min(fieldW, fieldH) * 0.56f;
        const REAL emblemX = fieldX + (fieldW - emblemSize) * 0.5f;
        const REAL emblemY = fieldY + (fieldH - emblemSize) * 0.5f;
        if (art.back) {
            SolidBrush medallion(Color(65, 255, 255, 255));
            g.FillEllipse(&medallion, emblemX - emblemSize * 0.17f,
                          emblemY - emblemSize * 0.17f,
                          emblemSize * 1.34f, emblemSize * 1.34f);
            Pen ring(Color(150, 255, 255, 255), stroke(1.1f, s));
            g.DrawEllipse(&ring, emblemX - emblemSize * 0.17f,
                          emblemY - emblemSize * 0.17f,
                          emblemSize * 1.34f, emblemSize * 1.34f);
        }
        if (art.emblem != Mark::Empty) {
            const Color emblemColor = art.gold ? rgb(RGB(236, 214, 157))
                                               : (art.starter ? darken(field, 0.42f) : kPaper);
            paintMark(g, RectF(emblemX, emblemY, emblemSize, emblemSize),
                      art.emblem, emblemColor, field);
        }

        if (art.points) {
            const wchar_t number[] = {art.points, 0};
            const REAL badgeW = std::clamp(cw * 0.105f, 15.0f, 34.0f);
            const REAL badgeH = std::clamp(ch * 0.12f, 13.0f, 24.0f);
            const REAL badgeX = cx + (cw - badgeW) * 0.5f;
            const REAL badgeY = cy + std::max(1.5f, 2.0f * s);
            fillRound(g, art.gold ? rgb(RGB(176, 128, 52)) : kInk,
                      badgeX, badgeY, badgeW, badgeH, badgeH * 0.32f);
            if (art.gold) {
                outlineRound(g, Color(170, 255, 236, 184), stroke(1.0f, s),
                             badgeX, badgeY, badgeW, badgeH, badgeH * 0.32f);
            }
            centeredText(g, number, badgeX - 1.0f, badgeY - 1.0f,
                         badgeW + 2.0f, badgeH + 2.0f,
                         std::clamp(ch * 0.15f, 8.0f, 24.0f), kPaper, true, L"Segoe UI");
        }

        if (!compact) {
            const wchar_t* label = art.back ? L"Card back" : art.name;
            if (label && label[0]) {
                const REAL labelTop = art.gold ? Y(171) : Y(170);
                const REAL labelH = Y(195) - labelTop;
                centeredText(g, label, X(10), labelTop, 280 * s, labelH,
                             std::max(8.0f, 15.0f * s),
                             art.gold ? rgb(RGB(91, 64, 28)) : darken(field, 0.42f),
                             true, cw > 220.0f ? L"Georgia" : L"Segoe UI");
            }
        }

        if (selected) {
            outlineRound(g, kGold, std::max(2.0f, 2.4f * s),
                         X(1), Y(1), w - 2 * s, h - 2 * s, 11 * s);
        }

        g.Flush();
    }
    RestoreDC(dc, saved);
}

MycologyPlate::MycologyPlate() {
    const HMODULE module = GetModuleHandleW(nullptr);
    const HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (!resource) return;
    const HGLOBAL data = LoadResource(module, resource);
    if (!data) return;
    stream = SHCreateMemStream(static_cast<const BYTE*>(LockResource(data)),
                               SizeofResource(module, resource));
    if (stream) image = Gdiplus::Image::FromStream(stream);
}

MycologyPlate::~MycologyPlate() {
    delete image;
    if (stream) stream->Release();
}

void MycologyPlate::paint(HDC dc, RECT area) const {
    if (!image || image->GetLastStatus() != Gdiplus::Ok) return;
    POINT points[] = {{area.left, area.top}, {area.right, area.bottom}};
    LPtoDP(dc, points, 2);
    const int context = SaveDC(dc);
    SetMapMode(dc, MM_TEXT);
    {
        Gdiplus::Graphics painter(dc);
        painter.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        painter.DrawImage(image, points[0].x, points[0].y,
                          points[1].x - points[0].x, points[1].y - points[0].y);
    }
    RestoreDC(dc, context);
}

} // namespace desktop
