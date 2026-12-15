#pragma once

#include "match_process.hpp"

#include <array>
#include <objidl.h>
#include <propidl.h>
#include <gdiplus.h>

namespace desktop {

enum class Mark { Empty, Closed, Fungi, Plant, Animal, Insect, Feather, Potion, Scroll, Spirit, Starter };

void drawMark(HDC dc, RECT area, Mark mark, COLORREF color, COLORREF paper);

struct CardArt {
    const wchar_t* name = L"";
    Mark emblem = Mark::Empty;
    std::array<Mark, 4> corners{Mark::Empty, Mark::Empty, Mark::Empty, Mark::Empty};
    wchar_t points = 0;
    bool gold = false;
    bool starter = false;
    bool back = false;
    bool spirit = false;
};

void drawCard(HDC dc, RECT area, const CardArt& art, bool selected, bool compact);

class MycologyPlate {
public:
    MycologyPlate();
    ~MycologyPlate();
    MycologyPlate(const MycologyPlate&) = delete;
    MycologyPlate& operator=(const MycologyPlate&) = delete;

    void paint(HDC dc, RECT area) const;

private:
    IStream* stream = nullptr;
    Gdiplus::Image* image = nullptr;
};

} // namespace desktop
