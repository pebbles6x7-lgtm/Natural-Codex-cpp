#include "match_process.hpp"
#include "table_art.hpp"

#include <windowsx.h>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr int width = 1240;
constexpr int height = 780;
constexpr COLORREF background = RGB(238, 233, 221);
constexpr COLORREF panel = RGB(252, 249, 241);
constexpr COLORREF raised = RGB(232, 224, 207);
constexpr COLORREF border = RGB(198, 187, 164);
constexpr COLORREF ink = RGB(37, 46, 39);
constexpr COLORREF secondary = RGB(92, 94, 77);
constexpr COLORREF accent = RGB(143, 53, 38);
constexpr COLORREF accentHover = RGB(119, 42, 28);
constexpr COLORREF emphasis = RGB(248, 229, 212);
constexpr COLORREF felt = RGB(42, 69, 57);
constexpr COLORREF feltEdge = RGB(70, 96, 77);
constexpr COLORREF antiqueGold = RGB(218, 182, 112);

RECT box(int x, int y, int w, int h) { return RECT{x, y, x + w, y + h}; }

struct Paint {
    HDC dc;

    void shape(RECT r, COLORREF color, COLORREF outline = CLR_INVALID, int radius = 0) const {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = outline == CLR_INVALID ? static_cast<HPEN>(GetStockObject(NULL_PEN))
                                         : CreatePen(PS_SOLID, 1, outline);
        HGDIOBJ oldBrush = SelectObject(dc, brush);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        if (radius) RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
        else Rectangle(dc, r.left, r.top, r.right, r.bottom);
        SelectObject(dc, oldPen);
        SelectObject(dc, oldBrush);
        if (outline != CLR_INVALID) DeleteObject(pen);
        DeleteObject(brush);
    }

    void text(std::wstring_view message, RECT r, int size, COLORREF color = ink,
              int weight = FW_NORMAL, const wchar_t* face = L"Segoe UI",
              UINT align = DT_LEFT | DT_SINGLELINE | DT_VCENTER) const {
        HFONT font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                DEFAULT_PITCH, face);
        HGDIOBJ previous = SelectObject(dc, font);
        SetTextColor(dc, color);
        SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, message.data(), static_cast<int>(message.size()), &r, align | DT_NOPREFIX);
        SelectObject(dc, previous);
        DeleteObject(font);
    }

};

enum class Page { Menu, Local, Host, Join, Help, Match };
enum class Stage { Lobby, Handoff, Choice, Spirit, Observe, Place, Draw, Waiting, Result, Ended };

constexpr int localAction = 256;
constexpr int hostAction = 257;
constexpr int joinAction = 258;
constexpr int menuAction = 259;
constexpr int helpAction = 260;
constexpr int startAction = 261;
constexpr int seatAction = 270;

struct Target {
    RECT rect;
    int action;
};

class Window {
public:
    explicit Window(HWND handle) : handle(handle) {}
    ~Window() { DeleteObject(editFont); DeleteObject(editBrush); }
    LRESULT dispatch(UINT message, WPARAM wparam, LPARAM lparam);

private:
    void paint(HDC dc, int w, int h);
    void header(const Paint& p, bool matchPage);
    void landing(const Paint& p);
    void setup(const Paint& p);
    void help(const Paint& p);
    void match(const Paint& p);
    void arena(const Paint& p);
    void details(const Paint& p);
    void overlay(const Paint& p, Stage stage);
    void controls(const Paint& p, Stage stage);
    void button(const Paint& p, RECT r, std::wstring_view label, int action, bool primary = false);
    void switchPage(Page next);
    void arrangeFields();
    HWND field(const wchar_t* value, int length);
    std::wstring input(HWND edit) const;
    void action(int value);
    void launch(const std::string& menuInput);
    void submit();
    void timer();
    void leave(bool closeWindow = false);
    Stage stage() const;
    POINT logical(POINT pt) const;

    HWND handle;
    HWND name = nullptr, address = nullptr, port = nullptr;
    HFONT editFont = nullptr;
    HBRUSH editBrush = CreateSolidBrush(raised);
    Page page = Page::Menu;
    int seats = 2;
    std::wstring message;
    desktop::MatchProcess engine;
    desktop::MycologyPlate plate;
    bool ended = false;
    bool closeAfterMatch = false;
    Stage captionStage = Stage::Ended;
    ULONGLONG leaving = 0;
    POINT mouse{-1, -1};
    std::vector<Target> targets;
};

void Window::button(const Paint& p, RECT r, std::wstring_view label, int actionCode, bool primary) {
    const bool hot = PtInRect(&r, mouse);
    p.shape(r, primary ? (hot ? accentHover : accent) : (hot ? raised : panel),
            primary ? CLR_INVALID : border, 6);
    p.text(label, r, 16, primary ? panel : ink, FW_SEMIBOLD, L"Segoe UI",
           DT_CENTER | DT_SINGLELINE | DT_VCENTER);
    targets.push_back({r, actionCode});
}

void Window::header(const Paint& p, bool matchPage) {
    p.shape(box(0, 0, width, 72), felt);
    p.shape(box(0, 68, width, 4), antiqueGold);
    desktop::drawMark(p.dc,box(34,21,28,28),desktop::Mark::Plant,antiqueGold,felt);
    p.text(L"Codex Naturalis", box(72, 14, 280, 40), 26, panel, FW_NORMAL, L"Georgia");
    if (matchPage) button(p, box(1046, 16, 154, 39), ended ? L"Main menu" : L"Leave match", menuAction);
    else if (page == Page::Menu) button(p, box(1046, 16, 154, 39), L"How to play", helpAction);
    else button(p, box(1046, 16, 154, 39), L"Main menu", menuAction);
}

void Window::landing(const Paint& p) {
    p.text(L"Start a game", box(67, 115, 580, 62), 51, ink, FW_NORMAL, L"Georgia");
    struct Entry {
        const wchar_t* title;
        const wchar_t* description;
        desktop::Mark mark;
        int key;
        RECT area;
    };
    const Entry entries[] = {
        {L"Solo expedition", L"Play against Tybor.", desktop::Mark::Fungi, 's',box(67,206,549,123)},
        {L"Pass & play", L"2–4 players on this computer", desktop::Mark::Animal,localAction,box(67,350,549,97)},
        {L"Host a LAN room", L"2–4 players on a network", desktop::Mark::Plant,hostAction,box(67,472,262,111)},
        {L"Join a LAN room", L"Enter the host’s address", desktop::Mark::Insect,joinAction,box(352,472,264,111)}
    };
    for (int i = 0; i < 4; ++i) {
        const auto& entry=entries[i];
        const RECT r=entry.area;
        const int x=r.left, y=r.top, w=r.right-x, h=r.bottom-y;
        const bool primary=i==0;
        const auto surface=primary?(PtInRect(&r,mouse)?accentHover:accent)
                                  :(PtInRect(&r,mouse)?raised:panel);
        p.shape(box(x+3,y+4,w,h),RGB(215,203,178),CLR_INVALID,12);
        p.shape(r,surface,primary?CLR_INVALID:border,12);
        if (i<2) {
            const int medallion=primary?60:49;
            const int centerY=y+(h-medallion)/2;
            p.shape(box(x+22,centerY,medallion,medallion),primary?RGB(164,76,57):raised,
                    primary?RGB(186,112,74):border,medallion);
            desktop::drawMark(p.dc,box(x+31,centerY+9,medallion-18,medallion-18),entry.mark,
                              primary?panel:felt,primary?accent:raised);
            p.text(entry.title,box(x+105,y+(primary?27:19),w-146,37),primary?30:23,
                   primary?panel:ink,FW_SEMIBOLD);
            p.text(entry.description,box(x+106,y+(primary?72:55),w-145,25),17,
                   primary?RGB(255,225,203):secondary);
        } else {
            desktop::drawMark(p.dc,box(x+18,y+15,21,21),entry.mark,felt,panel);
            p.text(entry.title,box(x+15,y+43,w-32,27),19,ink,FW_SEMIBOLD);
            p.text(entry.description,box(x+15,y+73,w-26,24),15,secondary);
        }
        p.text(L"›",box(r.right-37,y+(i<2?h/2-18:14),24,38),28,primary?panel:accent,FW_SEMIBOLD);
        targets.push_back({r,entry.key});
    }
    p.shape(box(678,128,494,495),RGB(215,203,178),CLR_INVALID,8);
    p.shape(box(667,115,495,496),RGB(255,255,255),border,6);
    plate.paint(p.dc,box(687,140,454,367));
    p.shape(box(687,520,454,2),border);
    p.text(L"Amanita muscaria",box(688,535,451,35),25,ink,FW_NORMAL,L"Georgia");
    p.text(L"Anna Maria Hussey  ·  1847",box(689,573,450,24),14,secondary);
}

void Window::setup(const Paint& p) {
    const bool local = page == Page::Local;
    const bool host = page == Page::Host;
    p.text(local ? L"Pass & play" : host ? L"Host a LAN room" : L"Join a LAN room",
           box(63,105,1000,82), 45, ink, FW_NORMAL, L"Georgia");
    p.shape(box(65,213,675,445), panel, border, 6);
    if (local || host) {
        p.text(L"Number of players",box(98,243,320,26),18,secondary,FW_SEMIBOLD);
        for (int n=2; n<=4; ++n) {
            button(p, box(98+(n-2)*77,281,62,45), std::to_wstring(n), seatAction+n, seats==n);
        }
    }
    if (!local) {
        p.text(host ? L"Host name" : L"Host IPv4 address",box(98,host?349:245,290,24),17,secondary);
        p.text(host ? L"TCP port" : L"Player name",box(98,host?443:339,290,24),17,secondary);
        if (!host) p.text(L"TCP port",box(420,339,173,24),17,secondary);
    }
    button(p,box(98,570,252,48),local ? L"Start match" : host ? L"Create room" : L"Join room",startAction,true);
    const wchar_t* instruction = local
        ? L"When the turn changes, pass the keyboard. The next player reveals their private view."
        : host ? L"Share your computer’s LAN IPv4 address and the port with the other players."
               : L"Enter the same TCP port as the host. Use 127.0.0.1 only for a room on this computer.";
    p.text(instruction,box(785,243,368,188),24,secondary,FW_NORMAL,L"Segoe UI",DT_LEFT|DT_WORDBREAK);
    if (!message.empty()) p.text(message,box(98,624,610,26),15,accent);
}

void Window::help(const Paint& p) {
    p.text(L"How to play",box(62,104,800,84),45,ink,FW_NORMAL,L"Georgia");
    p.shape(box(63,220,1100,415),panel,border,6);
    const wchar_t* rules[] = {L"Choose one of your two secret objectives.",
        L"Select a card and turn it over if you want to play its back.",
        L"Move to a legal placement, then confirm.",
        L"Choose an open market card or a deck, then draw.",
        L"The final screen shows the scores and every tied winner."};
    for (int i=0; i<5; ++i) {
        p.text(std::to_wstring(i+1),box(98,251+i*65,58,44),23,accent,FW_SEMIBOLD);
        p.text(rules[i],box(152,251+i*65,980,44),22);
    }
}

Stage Window::stage() const {
    if (ended) return Stage::Ended;
    const auto& screen = engine.screen();
    if (!screen.hasFrame()) return Stage::Lobby;
    for (int row = 0; row < desktop::Screen::rows; ++row) {
        if (screen.line(row).find(L"spirit card:") != screen.line(row).npos) return Stage::Spirit;
    }
    const auto top = screen.line(0);
    if (top.find(L" /  OBSERVE") != top.npos) return Stage::Observe;
    if (top.find(L" /  PLACE") != top.npos) return Stage::Place;
    if (top.find(L" /  DRAW") != top.npos) return Stage::Draw;
    if (top.find(L"RESULTS") != top.npos) return Stage::Result;
    if (top.find(L"keep one secret") != top.npos) return Stage::Choice;
    if (screen.line(6).find(L"HANDOVER") != top.npos) return Stage::Handoff;
    if (screen.line(7).find(L"WAITING FOR") != top.npos) return Stage::Waiting;
    return Stage::Lobby;
}

COLORREF cellColor(int code) {
    switch (code) {
        case 30: return secondary;
        case 31: return RGB(169,79,72);
        case 32: return RGB(77,119,81);
        case 33: return RGB(146,99,36);
        case 34: return RGB(69,111,147);
        case 35: return RGB(131,94,143);
        case 36: return RGB(55,112,107);
        case 90: return RGB(131,123,111);
        default: return ink;
    }
}

using desktop::Mark;

Mark markOf(const desktop::Screen::Cell& cell) {
    const auto& symbol=cell.symbol;
    if (!symbol[1]) return symbol[0]==L'█'?Mark::Closed:Mark::Empty;
    const unsigned code = 0x10000u + ((symbol[0] - 0xd800u) << 10) + (symbol[1] - 0xdc00u);
    switch (code) {
        case 0x1f344: return Mark::Fungi;
        case 0x1f33f: return Mark::Plant;
        case 0x1f98b: return Mark::Animal;
        case 0x1f41b: return Mark::Insect;
        case 0x1f58b: return Mark::Feather;
        case 0x1f9ea: return Mark::Potion;
        case 0x1f4dc: return Mark::Scroll;
        default: return Mark::Empty;
    }
}

struct CardPalette {
    const wchar_t* name;
    Mark emblem;
};

CardPalette cardPalette(int color) {
    switch (color) {
        case 31: return {L"Fungi",Mark::Fungi};
        case 32: return {L"Plant",Mark::Plant};
        case 34: return {L"Animal",Mark::Animal};
        case 35: return {L"Insect",Mark::Insect};
        case 36: return {L"Spirit",Mark::Spirit};
        default: return {L"Starter",Mark::Starter};
    }
}

const desktop::Screen::Cell& readCell(const desktop::Screen& screen,int x,int y) {
    static const desktop::Screen::Cell blank{};
    if (x<0 || x>=desktop::Screen::columns || y<0 || y>=desktop::Screen::rows) return blank;
    return screen.at(x,y);
}

desktop::CardArt readFace(const desktop::Screen& screen,int x,int y) {
    const auto& upper=readCell(screen,x+4,y);
    const auto& stripe=upper.symbol[0]==L'█'?upper:readCell(screen,x+4,y+2);
    const auto& score=readCell(screen,x+4,y+1);
    const wchar_t point=score.symbol[0]>=L'0' && score.symbol[0]<=L'9'?score.symbol[0]:0;
    const auto palette=cardPalette(stripe.color);
    desktop::CardArt art;
    art.name=palette.name;
    art.emblem=palette.emblem;
    art.points=point;
    art.gold=point && score.color==33;
    art.starter=palette.emblem==Mark::Starter;
    art.back=point==0 && !art.starter;
    art.corners={markOf(readCell(screen,x,y)),markOf(readCell(screen,x+8,y)),
                 markOf(readCell(screen,x,y+2)),markOf(readCell(screen,x+8,y+2))};
    return art;
}

void cardFace(const Paint& p,const desktop::CardArt& face,RECT area,int slot,bool selected) {
    const bool compact=slot==0;
    desktop::drawCard(p.dc,area,face,selected,compact);
    if (!compact) {
        p.text(std::to_wstring(slot),box(area.left-16,area.top+26,16,20),12,secondary,FW_SEMIBOLD,
               L"Segoe UI",DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
}

bool boardCard(const desktop::Screen& screen,int center,int row) {
    const auto left=center>=4?screen.at(center-4,row).symbol[0]:L' ';
    const auto right=center+4<74?screen.at(center+4,row).symbol[0]:L' ';
    if (left!=L'█' && right!=L'█') return false;
    const auto stripe=[&](int y) {
        return y>=1 && y<=16 && screen.at(center-1,y).symbol[0]==L'█' &&
               screen.at(center,y).symbol[0]==L'█' && screen.at(center+1,y).symbol[0]==L'█';
    };
    return stripe(row-1) || stripe(row+1);
}

std::optional<RECT> tabletop(const Paint& p,const desktop::Screen& screen) {
    const RECT area=box(44,165,594,249);
    p.shape(area,felt,feltEdge,8);
    p.shape(box(50,171,582,237),felt,feltEdge,5);
    const int previous=SaveDC(p.dc);
    IntersectClipRect(p.dc,51,172,631,407);
    for (int y=184;y<404;y+=19) for (int x=56;x<632;x+=19) {
        p.shape(box(x,y,2,2),feltEdge);
    }
    for (int y=1;y<=16;++y) for (int x=2;x<72;++x) {
        if (screen.at(x,y).symbol[0]==L'·') {
            p.shape(box(52+x*8,162+y*16,5,5),RGB(139,161,124),CLR_INVALID,5);
        }
    }
    struct Preview { desktop::CardArt face; RECT tile; };
    std::optional<Preview> preview;
    for (int y=1;y<=16;++y) for (int x=2;x<72;++x) {
        const bool marked=screen.at(x-1,y).symbol[0]==L'[' && screen.at(x+1,y).symbol[0]==L']';
        if (boardCard(screen,x,y)) {
            const RECT tile=box(50+(x-4)*8,157+(y-1)*16,72,48);
            const auto face=readFace(screen,x-4,y-1);
            if (marked) preview=Preview{face,tile};
            else cardFace(p,face,tile,0,false);
        } else if (marked) {
            p.shape(box(47+x*8,161+y*16,10,10),antiqueGold,CLR_INVALID,10);
        }
    }
    if (preview) cardFace(p,preview->face,preview->tile,0,true);
    RestoreDC(p.dc,previous);
    return preview?std::optional<RECT>{preview->tile}:std::nullopt;
}

void Window::details(const Paint& p) {
    const auto& screen = engine.screen();
    auto sideText=[&](int row,int first=75,int end=100) {
        std::wstring value;
        for (int x=first;x<end;++x) {
            const auto& symbol=screen.at(x,row).symbol;
            if (symbol[0]!=L'│') value+=symbol;
        }
        const auto last=value.find_last_not_of(L' ');
        return last==value.npos?L"":value.substr(0,last+1);
    };
    p.shape(box(649,170,229,473),panel,border,5);
    p.text(L"Card details",box(666,182,196,26),17,ink,FW_SEMIBOLD);
    for (int i=0;i<3;++i) {
        auto fact=sideText(i+2,76);
        if (i==0 && fact.rfind(L"res ",0)==0) fact=L"Resource · "+fact.substr(4);
        if (i==0 && fact.rfind(L"gold ",0)==0) fact=L"Gold · "+fact.substr(5);
        p.text(fact,box(666,213+i*21,196,21),14,i?secondary:ink);
    }
    p.shape(box(665,282,197,1),border);
    p.text(L"Scores",box(666,293,196,26),17,ink,FW_SEMIBOLD);
    p.text(sideText(7),box(666,327,142,24),16);
    p.text(sideText(8),box(810,327,48,24),16,accent,FW_SEMIBOLD,L"Segoe UI",
           DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
    const auto opponent=sideText(14);
    const bool solo=opponent.rfind(L"tybor ",0)==0;
    if (solo) {
        p.text(L"Tybor",box(666,353,142,22),15);
        p.text(opponent.substr(6),box(810,353,48,22),15,ink,FW_NORMAL,L"Segoe UI",
               DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
        const auto resources=sideText(15);
        if (resources.size()>4) {
            p.text(L"Tybor resources  "+resources.substr(4),box(666,377,196,21),13,secondary);
        }
    }
    const auto decks=sideText(9);
    if (decks.size()>5) p.text(L"Resources / Gold  "+decks.substr(5),
                               box(666,405,196,21),13,secondary);
    p.shape(box(665,434,197,1),border);
    p.text(L"Objectives",box(666,445,195,27),17,ink,FW_SEMIBOLD);
    const int start=solo?18:15;
    for (int i=0;i<3;++i) {
        const int row=start+i, y=477+i*45;
        if (screen.at(75,row).symbol[0]==L' ') continue;
        const bool secret=screen.at(78,row).color==33;
        p.shape(box(667,y+7,4,11),cellColor(screen.at(75,row).color));
        p.shape(box(672,y+7,4,11),cellColor(screen.at(76,row).color));
        p.text(sideText(row,78,96),box(682,y,177,24),15,secret?accent:ink);
        for (int part=0;part<4;++part) {
            const bool filled=screen.at(96+part,row).symbol[0]==L'█';
            p.shape(box(683+part*12,y+25,9,4),filled?accent:border);
        }
        if (secret) p.text(L"Secret",box(743,y+18,105,19),12,accent);
    }
}

void Window::arena(const Paint& p) {
    const auto& screen = engine.screen();
    p.shape(box(35,155,858,505),panel,border,6);
    const auto preview=tabletop(p,screen);
    if (preview && stage()==Stage::Place) {
        RECT hit{};
        const RECT mat=box(51,172,580,235);
        if (IntersectRect(&hit,&*preview,&mat)) targets.push_back({hit,' '});
    }
    p.shape(box(44,423,594,94),RGB(236,226,206),CLR_INVALID,6);
    p.shape(box(44,519,594,95),RGB(236,226,206),CLR_INVALID,6);
    auto cards=[&](int row, int top, int count, bool canSelect) {
        for (int i=0;i<count;++i) {
            const int slot=10+15*i;
            const auto& badge=screen.at(slot-3,row+2);
            if (badge.symbol[0]==L' ') continue;
            RECT tile=box(144+119*i,top,105,76);
            const bool marked=screen.at(slot-2,row).symbol[0]==L'┌' || badge.color==33 ||
                              (canSelect && PtInRect(&tile,mouse));
            cardFace(p,readFace(screen,slot,row+1),tile,i+1,marked);
            if (canSelect) targets.push_back({tile,'1'+i});
        }
    };
    cards(17,434,4,stage()==Stage::Draw);
    cards(22,530,3,stage()==Stage::Observe);
    details(p);
    p.text(L"Market",box(59,456,74,27),16,ink,FW_SEMIBOLD);
    p.text(L"Your hand",box(59,552,82,27),16,ink,FW_SEMIBOLD);
    p.text(screen.line(28),box(53,622,580,27),14,accent);
    struct Legend { Mark mark; const wchar_t* label; int color; };
    const Legend legend[]={{Mark::Fungi,L"Fungi",31},{Mark::Plant,L"Plant",32},
        {Mark::Animal,L"Animal",34},{Mark::Insect,L"Insect",35},
        {Mark::Feather,L"Feather",33},{Mark::Potion,L"Potion",33},{Mark::Scroll,L"Scroll",33}};
    auto countDigits=[&](int row) {
        std::wstring digits;
        for (int x=75;x<100;++x) {
            const wchar_t symbol=screen.at(x,row).symbol[0];
            if (symbol>=L'0' && symbol<=L'9') digits+=symbol;
        }
        return digits;
    };
    const auto firstRow=countDigits(12), secondRow=countDigits(13);
    for (int i=0;i<7;++i) {
        const int x=45+i*119;
        const auto& item=legend[i];
        desktop::drawMark(p.dc,box(x,681,19,19),item.mark,cellColor(item.color),background);
        std::wstring label=item.label;
        const auto& digits=i<4?firstRow:secondRow;
        const int index=i<4?i:i-4;
        label+=L"  ";
        if (index<static_cast<int>(digits.size())) label+=digits[index];
        else label+=L'0';
        p.text(label,box(x+26,678,87,25),14,secondary);
    }
    desktop::drawMark(p.dc,box(48,711,18,18),Mark::Empty,ink,background);
    p.text(L"Placeable corner",box(73,708,160,25),13,secondary);
    desktop::drawMark(p.dc,box(243,711,18,18),Mark::Closed,ink,background);
    p.text(L"Blocked corner",box(268,708,150,25),13,secondary);
}

void Window::controls(const Paint& p, Stage current) {
    p.shape(box(918,155,282,505),panel,border,6);
    p.shape(box(919,156,280,67),felt,CLR_INVALID,5);
    const wchar_t* title=current==Stage::Observe ? L"Choose a card" : current==Stage::Place ? L"Place your card" : L"Draw a card";
    p.text(title,box(941,170,229,37),25,panel,FW_NORMAL,L"Georgia");
    if (current==Stage::Observe) {
        for (int i=0;i<3;++i) button(p,box(941+i*78,246,68,44),std::to_wstring(i+1),'1'+i);
        button(p,box(941,326,233,45),L"Flip card  ·  R",'r');
        button(p,box(941,384,233,45),L"Hint  ·  H",'h');
    } else if (current==Stage::Place) {
        button(p,box(1019,246,70,43),L"↑",'U');
        button(p,box(941,301,70,43),L"←",'L');
        button(p,box(1019,301,70,43),L"↓",'D');
        button(p,box(1097,301,70,43),L"→",'R');
        button(p,box(941,376,233,45),L"Place card  ·  Space",' ',true);
        button(p,box(941,439,112,42),L"Flip",'r');
        button(p,box(1062,439,112,42),L"Cancel",'w');
    } else {
        const auto hint=engine.screen().line(27);
        const auto selection=hint.find(L"Source: ");
        const std::wstring_view options[]={L"Market 1",L"Market 2",L"Market 3",L"Market 4",L"Resources",L"Gold"};
        for (int i=0;i<6;++i) {
            const bool active=selection!=hint.npos && hint.substr(selection+8)==options[i];
            button(p,box(941+(i%2)*120,246+(i/2)*53,112,43),options[i],'1'+i,active);
        }
        button(p,box(941,419,233,45),L"Draw card  ·  Space",' ',true);
    }
}

void Window::overlay(const Paint& p, Stage current) {
    const auto& screen=engine.screen();
    p.shape(box(65,169,1110,493),panel,border,7);
    if (current==Stage::Spirit) {
        p.text(L"Declare your spirit cards",box(108,204,1000,60),38,ink,FW_NORMAL,L"Georgia");
        p.text(L"Choose one kingdom shared by all your placed spirit cards. It counts for colour objectives only.",
               box(109,268,1000,34),19,secondary);
        desktop::CardArt art;
        art.name=L"Spirit";
        art.emblem=Mark::Spirit;
        art.corners={Mark::Closed,Mark::Closed,Mark::Empty,Mark::Empty};
        art.points=L'0';
        desktop::drawCard(p.dc,box(112,326,300,200),art,true,false);
        p.text(L"Spirit card",box(112,538,300,28),16,secondary,FW_NORMAL,L"Georgia",
               DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        const wchar_t* labels[]={L"Fungi",L"Plant",L"Animal",L"Insect"};
        const COLORREF swatches[]={RGB(214,90,68),RGB(106,157,85),RGB(91,143,181),RGB(141,94,155)};
        for (int i=0;i<4;++i) {
            RECT r=box(470+(i%2)*300,326+(i/2)*68,270,54);
            p.shape(r,PtInRect(&r,mouse)?emphasis:background,border,7);
            p.shape(box(r.left+18,r.top+14,26,26),swatches[i],CLR_INVALID,5);
            p.text(labels[i],box(r.left+58,r.top,r.right-r.left-70,54),18,ink,FW_SEMIBOLD);
            targets.push_back({r,'1'+i});
        }
        p.text(screen.line(28),box(470,478,540,48),16,accent);
        p.text(L"1-4 choose   ·   Q leave match",
               box(470,548,540,28),15,secondary);
    } else if (current==Stage::Choice) {
        p.text(L"Choose a secret objective",box(108,209,1000,62),38,ink,FW_NORMAL,L"Georgia");
        p.text(screen.line(7),box(109,271,1000,34),19,secondary);
        for (int i=0;i<2;++i) {
            const int x=112+i*517, row=9+i*2;
            auto item=screen.line(row);
            auto score=screen.line(row+1);
            RECT card=box(x,339,480,178);
            p.shape(card,PtInRect(&card,mouse)?emphasis:background,border,6);
            p.shape(box(x+24,358,26,26),raised,CLR_INVALID,3);
            p.text(std::to_wstring(i+1),box(x+31,358,15,26),15,accent,FW_SEMIBOLD);
            p.text(item.size()>6?item.substr(6):item,box(x+25,394,422,37),27,ink,FW_NORMAL,L"Georgia");
            p.text(score.size()>6?score.substr(6):score,box(x+26,457,422,29),18,accent,FW_SEMIBOLD);
            targets.push_back({card,'1'+i});
        }
    } else if (current==Stage::Handoff) {
        p.text(L"Pass the keyboard",box(112,244,910,72),49,ink,FW_NORMAL,L"Georgia");
        p.text(screen.line(8),box(112,337,912,41),24,secondary);
        button(p,box(112,433,280,52),L"Reveal private view  ·  Enter",' ',true);
    } else {
        const wchar_t* title=current==Stage::Waiting ? L"Waiting for your turn" : current==Stage::Result ?
            L"Match results" : current==Stage::Ended ? (engine.exitCode()==0 ? L"Match closed" : L"Match interrupted")
                                                    : L"Connecting players";
        p.text(title,box(108,209,1000,62),43,ink,FW_NORMAL,L"Georgia");
        const int first=current==Stage::Waiting ? 7 : current==Stage::Result ? 9 : 0;
        const int last=current==Stage::Waiting ? 16 : current==Stage::Result ? 19 : desktop::Screen::rows-1;
        int lineY=286;
        for (int i=first;i<=last && lineY<580;++i) {
            const auto line=screen.line(i);
            if (line.empty()) continue;
            p.text(line,box(112,lineY,996,27),19,i==first?accent:secondary,
                   FW_NORMAL,current==Stage::Result?L"Consolas":L"Segoe UI");
            lineY+=30;
        }
        if (!screen.hasFrame() && lineY==286) p.text(L"Waiting for the game engine…",box(112,lineY,980,28),19,secondary);
        if (current==Stage::Result || current==Stage::Ended)
            button(p,box(112,593,224,42),L"Back to main menu",menuAction,true);
    }
}

void Window::match(const Paint& p) {
    const Stage current=stage();
    if (current==Stage::Observe || current==Stage::Place || current==Stage::Draw) {
        const auto title=engine.screen().line(0);
        const auto from=title.find(L"Turn ");
        const auto to=title.rfind(L"  /  ");
        p.text(from==title.npos || to==title.npos || to<from?title:title.substr(from,to-from),
               box(36,96,1162,42),23,ink,FW_SEMIBOLD);
        arena(p);
        controls(p,current);
    } else overlay(p,current);
}

void Window::paint(HDC dc, int w, int h) {
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,width,height,nullptr);
    SetViewportExtEx(dc,w,h,nullptr);
    Paint p{dc};
    p.shape(box(0,0,width,height),background);
    targets.clear();
    header(p,page==Page::Match);
    switch(page) {
        case Page::Menu: landing(p); break;
        case Page::Help: help(p); break;
        case Page::Match: match(p); break;
        default: setup(p); break;
    }
}

HWND Window::field(const wchar_t* value, int length) {
    HWND edit=CreateWindowExW(0,L"EDIT",value,WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,
                             0,0,10,10,handle,nullptr,GetModuleHandleW(nullptr),nullptr);
    SendMessageW(edit,EM_LIMITTEXT,length,0);
    SendMessageW(edit,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(10,8));
    return edit;
}

void Window::arrangeFields() {
    if (!name && !port && !address) return;
    RECT client{};
    GetClientRect(handle,&client);
    if (editFont) DeleteObject(editFont);
    editFont=CreateFontW(-std::max(13,static_cast<int>(19*client.bottom/height)),0,0,0,
                         FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    auto place=[&](HWND edit,int x,int y,int w) {
        if (!edit) return;
        MoveWindow(edit,x*client.right/width,y*client.bottom/height,
            w*client.right/width,36*client.bottom/height,TRUE);
        SendMessageW(edit,WM_SETFONT,reinterpret_cast<WPARAM>(editFont),TRUE);
    };
    place(address,98,277,470);
    place(name,98,page==Page::Host?381:370,page==Page::Host?470:300);
    place(port,page==Page::Host?98:420,page==Page::Host?475:370,147);
}

void Window::switchPage(Page next) {
    for (HWND edit : {name,address,port}) if (edit) DestroyWindow(edit);
    name=address=port=nullptr;
    page=next;
    if (next!=Page::Match) SetWindowTextW(handle,L"Codex Naturalis");
    message.clear();
    if (page==Page::Host || page==Page::Join) {
        if (page==Page::Join) address=field(L"127.0.0.1",15);
        name=field(page==Page::Host?L"Host":L"Guest",18);
        port=field(L"40426",5);
        arrangeFields();
    }
    SetFocus(address?address:name?name:handle);
    InvalidateRect(handle,nullptr,FALSE);
}

std::wstring Window::input(HWND edit) const {
    wchar_t value[64]{};
    GetWindowTextW(edit,value,64);
    return value;
}

void Window::launch(const std::string& menuInput) {
    if (engine.launch() && engine.send(menuInput)) {
        ended=false;
        closeAfterMatch=false;
        captionStage=Stage::Ended;
        leaving=0;
        switchPage(Page::Match);
    } else {
        engine.stop();
        MessageBoxW(handle,L"The game engine could not start. Keep codex.exe beside this application.",
                    L"Codex Naturalis",MB_OK|MB_ICONWARNING);
    }
}

std::string utf8(const std::wstring& value) {
    const int size=WideCharToMultiByte(CP_UTF8,0,value.data(),static_cast<int>(value.size()),
                                       nullptr,0,nullptr,nullptr);
    std::string result(static_cast<std::size_t>(std::max(0,size)),'\0');
    WideCharToMultiByte(CP_UTF8,0,value.data(),static_cast<int>(value.size()),
                        result.data(),size,nullptr,nullptr);
    return result;
}

void Window::submit() {
    if (page==Page::Local) {
        std::string menu=std::to_string(seats)+'\n';
        for (int seat=1; seat<=seats; ++seat) menu+="player "+std::to_string(seat)+'\n';
        launch(menu);
        return;
    }
    if (page!=Page::Host && page!=Page::Join) return;
    const auto value=input(name), number=input(port);
    const int bytes=static_cast<int>(utf8(value).size());
    if (value.find_first_not_of(L' ')==value.npos || bytes>18 || number.empty() ||
        number.find_first_not_of(L"0123456789")!=number.npos || std::stoul(number)==0 || std::stoul(number)>65535) {
        message=L"Use a short player name and a TCP port from 1 to 65535.";
        InvalidateRect(handle,nullptr,FALSE);
        return;
    }
    if (page==Page::Host) {
        launch("H\n"+std::to_string(seats)+'\n'+utf8(value)+'\n'+utf8(number)+'\n');
    } else {
        launch("J\n"+utf8(input(address))+'\n'+utf8(number)+'\n'+utf8(value)+'\n');
    }
}

void Window::leave(bool closeWindow) {
    if (ended) { engine.stop(); switchPage(Page::Menu); return; }
    const Stage current=stage();
    if (current!=Stage::Result &&
        MessageBoxW(handle,L"Leave the current match or lobby?",L"Leave match",MB_YESNO|MB_ICONQUESTION)!=IDYES) return;
    engine.send('Q');
    closeAfterMatch=closeWindow;
    leaving=GetTickCount64();
}

void Window::action(int value) {
    if (value==menuAction) {
        if (page==Page::Match) leave(); else switchPage(Page::Menu);
    } else if (value==helpAction) switchPage(Page::Help);
    else if (value==localAction) switchPage(Page::Local);
    else if (value==hostAction) switchPage(Page::Host);
    else if (value==joinAction) switchPage(Page::Join);
    else if (value==startAction) submit();
    else if (value>=seatAction+2 && value<=seatAction+4) {
        seats=value-seatAction;
        InvalidateRect(handle,nullptr,FALSE);
    } else if (page==Page::Menu && value=='s') launch("1\nplayer\n\n");
    else if (page==Page::Match && !ended && !leaving) {
        const Stage current=stage();
        if (value=='Q') { leave(); return; }
        if (current==Stage::Observe || current==Stage::Place || current==Stage::Draw ||
            (current==Stage::Choice && (value=='1'||value=='2')) ||
            (current==Stage::Spirit && value>='1' && value<='4') ||
            (current==Stage::Handoff && value==' ')) engine.send(static_cast<char>(value));
    }
}

void Window::timer() {
    if (page!=Page::Match) return;
    const bool changed=engine.collect();
    if (leaving && (!engine.alive() || GetTickCount64()-leaving>850)) {
        engine.stop();
        leaving=0;
        if (closeAfterMatch) DestroyWindow(handle);
        else switchPage(Page::Menu);
        return;
    }
    if (!engine.alive() && !ended) {
        engine.collect();
        ended=true;
        InvalidateRect(handle,nullptr,FALSE);
    } else if (changed) InvalidateRect(handle,nullptr,FALSE);
    const Stage current=stage();
    if (current!=captionStage) {
        captionStage=current;
        const wchar_t* descriptions[]={L"Lobby",L"Handover",L"Secret objective",L"Spirit card",
            L"Choose a card",L"Place a card",L"Draw a card",L"Waiting",L"Results",L"Match closed"};
        const auto caption=L"Codex Naturalis — "+std::wstring(descriptions[static_cast<int>(current)]);
        SetWindowTextW(handle,caption.c_str());
    }
}

POINT Window::logical(POINT pt) const {
    RECT r{};
    GetClientRect(handle,&r);
    return POINT{pt.x*width/std::max(1L,r.right),pt.y*height/std::max(1L,r.bottom)};
}

LRESULT Window::dispatch(UINT event, WPARAM wparam, LPARAM lparam) {
    switch(event) {
        case WM_GETMINMAXINFO: {
            auto* limits=reinterpret_cast<MINMAXINFO*>(lparam);
            limits->ptMinTrackSize={960,650}; return 0;
        }
        case WM_SIZE: arrangeFields(); InvalidateRect(handle,nullptr,FALSE); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_TIMER: timer(); return 0;
        case WM_MOUSEMOVE: {
            const POINT next=logical({GET_X_LPARAM(lparam),GET_Y_LPARAM(lparam)});
            bool changed=false;
            for (const auto& target:targets) changed|=PtInRect(&target.rect,mouse)!=PtInRect(&target.rect,next);
            mouse=next;
            TRACKMOUSEEVENT track{sizeof(TRACKMOUSEEVENT),TME_LEAVE,handle,0}; TrackMouseEvent(&track);
            if (changed) InvalidateRect(handle,nullptr,FALSE);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lparam)==HTCLIENT) {
                POINT cursor{};
                GetCursorPos(&cursor);
                ScreenToClient(handle,&cursor);
                const POINT point=logical(cursor);
                const bool over=std::any_of(targets.begin(),targets.end(),[&](const Target& target) {
                    return PtInRect(&target.rect,point)!=0;
                });
                SetCursor(LoadCursorW(nullptr,over?IDC_HAND:IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSELEAVE: mouse={-1,-1}; InvalidateRect(handle,nullptr,FALSE); return 0;
        case WM_LBUTTONUP: {
            const POINT pt=logical({GET_X_LPARAM(lparam),GET_Y_LPARAM(lparam)});
            for (const auto& target:targets) if (PtInRect(&target.rect,pt)) {
                action(target.action);
                break;
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (page==Page::Menu) {
                if (wparam=='1'||wparam=='S') action('s');
                if (wparam=='2') action(localAction);
                if (wparam=='H') action(hostAction);
                if (wparam=='J') action(joinAction);
            } else if (page==Page::Match) {
                switch (wparam) {
                    case 'Q': case VK_ESCAPE: action('Q'); break;
                    case VK_LEFT: action('L'); break;
                    case VK_RIGHT: action('R'); break;
                    case VK_UP: action('U'); break;
                    case VK_DOWN: action('D'); break;
                    case VK_SPACE: case VK_RETURN: action(' '); break;
                    case 'R': action('r'); break;
                    case 'H': action('h'); break;
                    case 'W': action('w'); break;
                    default: if (wparam>='0' && wparam<='6') action(static_cast<int>(wparam)); break;
                }
            } else if (wparam==VK_ESCAPE) action(menuAction);
            else if (wparam==VK_RETURN) submit();
            return 0;
        }
        case WM_CTLCOLOREDIT: {
            const HDC dc=reinterpret_cast<HDC>(wparam);
            SetTextColor(dc,ink);
            SetBkColor(dc,raised);
            return reinterpret_cast<LRESULT>(editBrush);
        }
        case WM_PAINT: {
            PAINTSTRUCT state{};
            HDC dc=BeginPaint(handle,&state);
            RECT r{};
            GetClientRect(handle,&r);
            if (r.right && r.bottom) {
                HDC buffer=CreateCompatibleDC(dc);
                HBITMAP bitmap=CreateCompatibleBitmap(dc,r.right,r.bottom);
                HGDIOBJ old=SelectObject(buffer,bitmap);
                paint(buffer,r.right,r.bottom);
                SetMapMode(buffer,MM_TEXT);
                BitBlt(dc,0,0,r.right,r.bottom,buffer,0,0,SRCCOPY);
                SelectObject(buffer,old);
                DeleteObject(bitmap);
                DeleteDC(buffer);
            }
            EndPaint(handle,&state);
            return 0;
        }
        case WM_PRINTCLIENT: {
            RECT r{}; GetClientRect(handle,&r);
            paint(reinterpret_cast<HDC>(wparam),r.right,r.bottom);
            return 0;
        }
        case WM_CLOSE:
            if (page==Page::Match && engine.alive()) { leave(true); return 0; }
            DestroyWindow(handle); return 0;
        case WM_DESTROY: KillTimer(handle,1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(handle,event,wparam,lparam);
}

LRESULT CALLBACK procedure(HWND hwnd, UINT event, WPARAM wparam, LPARAM lparam) {
    auto* window=reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if (event==WM_CREATE) {
        window=new Window(hwnd);
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(window));
        SetTimer(hwnd,1,32,nullptr);
    } else if (event==WM_NCDESTROY) {
        delete window;
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);
        window=nullptr;
    }
    return window?window->dispatch(event,wparam,lparam):DefWindowProcW(hwnd,event,wparam,lparam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    struct GraphicsRuntime {
        ULONG_PTR token=0;
        ~GraphicsRuntime() { if (token) Gdiplus::GdiplusShutdown(token); }
    } graphics;
    Gdiplus::GdiplusStartupInput options;
    if (Gdiplus::GdiplusStartup(&graphics.token,&options,nullptr)!=Gdiplus::Ok) return 1;
    WNDCLASSW windowClass{};
    windowClass.hInstance=instance;
    windowClass.lpfnWndProc=procedure;
    windowClass.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    windowClass.lpszClassName=L"CodexNaturalisDesktop";
    if (!RegisterClassW(&windowClass)) return 1;
    RECT frame=box(0,0,width,height);
    AdjustWindowRect(&frame,WS_OVERLAPPEDWINDOW,FALSE);
    HWND window=CreateWindowExW(0,windowClass.lpszClassName,L"Codex Naturalis",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,frame.right-frame.left,frame.bottom-frame.top,nullptr,nullptr,instance,nullptr);
    if (!window) return 1;
    ShowWindow(window,show);
    MSG message{};
    while (GetMessageW(&message,nullptr,0,0)>0) {
        // Handle Enter and Escape from the room fields without consuming regular typed text.
        if (message.hwnd!=window && IsChild(window,message.hwnd) && message.message==WM_KEYDOWN &&
            (message.wParam==VK_RETURN || message.wParam==VK_ESCAPE)) {
            SendMessageW(window,WM_KEYDOWN,message.wParam,message.lParam);
            continue;
        }
        if (message.hwnd!=window && IsChild(window,message.hwnd) && IsDialogMessageW(window,&message)) continue;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
