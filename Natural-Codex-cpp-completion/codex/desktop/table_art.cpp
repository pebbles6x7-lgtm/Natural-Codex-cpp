#include "table_art.hpp"

#include <shlwapi.h>

namespace desktop {

void drawMark(HDC dc, RECT area, Mark mark, COLORREF color, COLORREF paper) {
    const auto x = [&](int n) { return area.left + n * (area.right - area.left) / 32; };
    const auto y = [&](int n) { return area.top + n * (area.bottom - area.top) / 32; };
    const auto ellipse = [&](int a, int b, int c, int d) {
        Ellipse(dc, x(a), y(b), x(c), y(d));
    };
    const auto line = [&](int a, int b, int c, int d) {
        MoveToEx(dc, x(a), y(b), nullptr);
        LineTo(dc, x(c), y(d));
    };
    HBRUSH tint = CreateSolidBrush(color);
    HBRUSH light = CreateSolidBrush(paper);
    HPEN edge = CreatePen(PS_SOLID, 1, color);
    HPEN contrast = CreatePen(PS_SOLID, 1, paper);
    const HGDIOBJ oldBrush = SelectObject(dc, tint);
    const HGDIOBJ oldPen = SelectObject(dc, edge);

    switch (mark) {
        case Mark::Empty:
            SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
            ellipse(11, 11, 21, 21);
            break;
        case Mark::Closed:
            line(9, 9, 23, 23);
            line(23, 9, 9, 23);
            break;
        case Mark::Fungi: {
            const POINT stem[] = {{x(14),y(17)},{x(18),y(17)},{x(21),y(28)},{x(11),y(28)}};
            Polygon(dc, stem, 4);
            Pie(dc, x(2), y(4), x(30), y(30), x(31), y(17), x(1), y(17));
            SelectObject(dc, light);
            SelectObject(dc, contrast);
            ellipse(11, 10, 14, 13);
            ellipse(19, 8, 22, 11);
            break;
        }
        case Mark::Plant: {
            const POINT leaf[] = {{x(4),y(23)},{x(6),y(12)},{x(15),y(5)},
                                  {x(29),y(4)},{x(26),y(17)},{x(19),y(23)},{x(9),y(26)}};
            Polygon(dc, leaf, 7);
            SelectObject(dc, contrast);
            line(8, 23, 24, 8);
            SelectObject(dc, edge);
            line(4, 28, 12, 20);
            break;
        }
        case Mark::Animal:
            ellipse(3, 5, 16, 20);
            ellipse(16, 5, 29, 20);
            ellipse(6, 16, 16, 27);
            ellipse(16, 16, 26, 27);
            line(16, 10, 13, 4);
            line(16, 10, 20, 4);
            break;
        case Mark::Insect:
            ellipse(8, 9, 24, 27);
            ellipse(12, 5, 20, 13);
            for (int n=0;n<3;++n) {
                line(9, 13+n*5, 4, 10+n*7);
                line(23, 13+n*5, 28, 10+n*7);
            }
            SelectObject(dc, contrast);
            line(16, 12, 16, 24);
            break;
        case Mark::Feather: {
            const POINT quill[] = {{x(6),y(25)},{x(10),y(12)},{x(18),y(6)},
                                   {x(28),y(3)},{x(25),y(14)},{x(18),y(22)}};
            Polygon(dc, quill, 6);
            SelectObject(dc, contrast);
            line(10, 22, 24, 7);
            SelectObject(dc, edge);
            line(5, 28, 12, 20);
            break;
        }
        case Mark::Potion: {
            const POINT flask[] = {{x(12),y(7)},{x(20),y(7)},{x(20),y(13)},
                {x(26),y(25)},{x(23),y(28)},{x(9),y(28)},{x(6),y(25)},{x(12),y(13)}};
            Polygon(dc, flask, 8);
            line(11, 5, 21, 5);
            SelectObject(dc, contrast);
            line(11, 20, 21, 20);
            break;
        }
        case Mark::Scroll:
            RoundRect(dc, x(7), y(5), x(25), y(27), x(5)-x(0), y(5)-y(0));
            SelectObject(dc, contrast);
            for (int n=0;n<3;++n) line(11, 11+n*5, 22, 11+n*5);
            break;
        case Mark::Starter: {
            const POINT diamond[] = {{x(16),y(3)},{x(29),y(16)},{x(16),y(29)},{x(3),y(16)}};
            SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
            Polygon(dc, diamond, 4);
            SelectObject(dc, tint);
            ellipse(13, 13, 19, 19);
            break;
        }
    }
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(contrast);
    DeleteObject(edge);
    DeleteObject(light);
    DeleteObject(tint);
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
    POINT points[] = {{area.left,area.top},{area.right,area.bottom}};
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
