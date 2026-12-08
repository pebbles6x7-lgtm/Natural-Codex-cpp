#pragma once

#include "match_process.hpp"

#include <objidl.h>
#include <propidl.h>
#include <gdiplus.h>

namespace desktop {

enum class Mark { Empty, Closed, Fungi, Plant, Animal, Insect, Feather, Potion, Scroll, Starter };

void drawMark(HDC dc, RECT area, Mark mark, COLORREF color, COLORREF paper);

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
