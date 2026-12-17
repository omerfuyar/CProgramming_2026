//=============================================================================
// ConsoleApplication_ConsoleGame.cpp
// SNAKE - Programming Method final project
//
// Built on top of the CppConsoleGameFramework (snakeGame02). The framework
// files (MyUtil, KVector2, KMatrix2, KInput) are used unchanged; every game
// system lives in this file:
//
//   KRenderer        colored, flicker-free double buffer (WriteConsoleOutputW)
//   KConsoleSession  console setup / restore (own screen buffer, window size)
//   KKeyboard        edge-detected keyboard ("pressed this frame")
//   KMap             arena: border, inner walls, portals, wrap-around
//   KSnake           body, direction queue, growth, self collision
//   KFood            normal apple and timed golden apple
//   KPopup           floating "+10" score texts (uses KVector2::Lerp)
//   KMenu            reusable vertical menu widget
//   KHighScore       best score saved in a text file
//   KGame            state machine that ties everything together
//=============================================================================
#include "MyUtil.h"
#include "KVector2.h"
#include <strsafe.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <deque>

//-----------------------------------------------------------------------------
// Colors
//-----------------------------------------------------------------------------
namespace Color {
    enum : WORD {
        Black = 0, DarkBlue = 1, DarkGreen = 2, DarkCyan = 3,
        DarkRed = 4, DarkMagenta = 5, DarkYellow = 6, Gray = 7,
        DarkGray = 8, Blue = 9, Green = 10, Cyan = 11,
        Red = 12, Magenta = 13, Yellow = 14, White = 15
    };
}

// Console attribute = foreground in the low 4 bits, background in the next 4.
inline WORD Attr(WORD fg, WORD bg = Color::Black)
{
    return WORD((fg & 0x0F) | ((bg & 0x0F) << 4));
}

//-----------------------------------------------------------------------------
// Small helpers
//-----------------------------------------------------------------------------
static int RandomInt(int n)
{
    return (n <= 0) ? 0 : rand() % n;
}

static int MaxInt(int a, int b) { return (a > b) ? a : b; }

// true for the first half of every period: used for blinking things
static bool Blink(double time, double hz)
{
    return fmod(time * hz, 1.0) < 0.5;
}

//-----------------------------------------------------------------------------
// Grid cell and direction
//-----------------------------------------------------------------------------
struct KCell
{
    int x, y;
    KCell(int x_ = 0, int y_ = 0) : x(x_), y(y_) {}
    bool operator==(const KCell& o) const { return x == o.x && y == o.y; }
    bool operator!=(const KCell& o) const { return !(*this == o); }
    KCell operator+(const KCell& o) const { return KCell(x + o.x, y + o.y); }
};

enum EDir { Dir_Up = 0, Dir_Right, Dir_Down, Dir_Left };

static KCell DirOffset(EDir d)
{
    switch (d) {
    case Dir_Up:    return KCell(0, -1);
    case Dir_Right: return KCell(1, 0);
    case Dir_Down:  return KCell(0, 1);
    default:        return KCell(-1, 0);
    }
}

static EDir Opposite(EDir d) { return EDir((d + 2) % 4); }
static char DirGlyph(EDir d) { return "^>v<"[d]; }

//=============================================================================
// KRenderer: the screen is an array of CHAR_INFO (character + color).
// Everything is drawn into this array, then Present() copies the whole frame
// to the console with ONE WriteConsoleOutputW call, so there is no flicker
// and each cell can have its own foreground and background color.
//=============================================================================
class KRenderer
{
private:
    int _w = 0;
    int _h = 0;
    std::vector<CHAR_INFO> _cells;

public:
    void Initialize(int w, int h)
    {
        _w = w;
        _h = h;
        _cells.resize(size_t(w * h));
        Clear();
    }
    int Width() const { return _w; }
    int Height() const { return _h; }

    void Clear(WORD attr = Attr(Color::Gray))
    {
        for (size_t i = 0; i < _cells.size(); ++i) {
            _cells[i].Char.UnicodeChar = L' ';
            _cells[i].Attributes = attr;
        }
    }

    void Put(int x, int y, char ch, WORD attr)
    {
        if (x < 0 || y < 0 || x >= _w || y >= _h)
            return; // clipping: drawing outside the screen is ignored
        CHAR_INFO& cell = _cells[size_t(y * _w + x)];
        cell.Char.UnicodeChar = WCHAR((unsigned char)ch);
        cell.Attributes = attr;
    }

    void Print(int x, int y, const char* text, WORD attr)
    {
        for (int i = 0; text[i] != 0; ++i)
            Put(x + i, y, text[i], attr);
    }

    // printf-style; returns the printed length so callers can chain text
    int Printf(int x, int y, WORD attr, const char* format, ...)
    {
        char buffer[256];
        va_list args;
        va_start(args, format);
        StringCchVPrintfA(buffer, 256, format, args);
        va_end(args);
        Print(x, y, buffer, attr);
        return (int)strlen(buffer);
    }

    void PrintCentered(int y, const char* text, WORD attr)
    {
        Print((_w - (int)strlen(text)) / 2, y, text, attr);
    }

    void Fill(int x, int y, int w, int h, char ch, WORD attr)
    {
        for (int row = y; row < y + h; ++row)
            for (int col = x; col < x + w; ++col)
                Put(col, row, ch, attr);
    }

    void Frame(int x, int y, int w, int h, WORD attr)
    {
        for (int col = x + 1; col < x + w - 1; ++col) {
            Put(col, y, '-', attr);
            Put(col, y + h - 1, '-', attr);
        }
        for (int row = y + 1; row < y + h - 1; ++row) {
            Put(x, row, '|', attr);
            Put(x + w - 1, row, '|', attr);
        }
        Put(x, y, '+', attr);
        Put(x + w - 1, y, '+', attr);
        Put(x, y + h - 1, '+', attr);
        Put(x + w - 1, y + h - 1, '+', attr);
    }

    // filled box with a frame and an optional title in the top edge
    void Panel(int x, int y, int w, int h, WORD frameAttr, WORD fillAttr, const char* title)
    {
        Fill(x, y, w, h, ' ', fillAttr);
        Frame(x, y, w, h, frameAttr);
        if (title != NULL && title[0] != 0) {
            const int len = (int)strlen(title) + 2;
            const int tx = x + (w - len) / 2;
            Put(tx, y, ' ', frameAttr);
            Print(tx + 1, y, title, frameAttr);
            Put(tx + len - 1, y, ' ', frameAttr);
        }
    }

    void Present() const
    {
        COORD bufferSize = { SHORT(_w), SHORT(_h) };
        COORD bufferOrigin = { 0, 0 };
        SMALL_RECT region = { 0, 0, SHORT(_w - 1), SHORT(_h - 1) };
        WriteConsoleOutputW(g_hConsole, _cells.data(), bufferSize, bufferOrigin, &region);
    }
};

//=============================================================================
// KConsoleSession: prepares the console when the game starts and restores
// it when the game ends.
//  - uses a separate screen buffer, so the old console text comes back on exit
//  - tries to make the window exactly g_width x g_height (no scroll bars)
//  - turns off Quick Edit, so a mouse click does not freeze the game
//=============================================================================
class KConsoleSession
{
private:
    HANDLE _originalOutput = INVALID_HANDLE_VALUE;
    HANDLE _gameOutput = INVALID_HANDLE_VALUE;
    DWORD  _originalInputMode = 0;
    bool   _hasInputMode = false;

    void _FitWindow(int w, int h)
    {
        CONSOLE_SCREEN_BUFFER_INFO info;
        if (!GetConsoleScreenBufferInfo(g_hConsole, &info))
            return;
        // the buffer can never be smaller than the window, so: grow buffer,
        // shrink window, then shrink buffer. Failures are harmless (for
        // example Windows Terminal decides the size by itself).
        COORD big = { SHORT(MaxInt(info.dwSize.X, w)), SHORT(MaxInt(info.dwSize.Y, h)) };
        SetConsoleScreenBufferSize(g_hConsole, big);
        SMALL_RECT window = { 0, 0, SHORT(w - 1), SHORT(h - 1) };
        SetConsoleWindowInfo(g_hConsole, TRUE, &window);
        COORD exact = { SHORT(w), SHORT(h) };
        SetConsoleScreenBufferSize(g_hConsole, exact);
    }

public:
    void Begin(int w, int h)
    {
        _originalOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        _gameOutput = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
        if (_gameOutput != INVALID_HANDLE_VALUE && SetConsoleActiveScreenBuffer(_gameOutput))
            g_hConsole = _gameOutput;   // framework global: all drawing goes here
        else
            g_hConsole = _originalOutput;

        _FitWindow(w, h);
        ShowCursor(false);              // framework function
        SetConsoleTitleW(L"SNAKE - Final Project");

        HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
        if (GetConsoleMode(input, &_originalInputMode)) {
            _hasInputMode = true;
            SetConsoleMode(input, (_originalInputMode | ENABLE_EXTENDED_FLAGS) & ~DWORD(ENABLE_QUICK_EDIT_MODE));
        }
    }

    void End()
    {
        HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
        FlushConsoleInputBuffer(input); // keys pressed in game must not leak to the shell
        if (_hasInputMode)
            SetConsoleMode(input, _originalInputMode);
        if (g_hConsole == _gameOutput) {
            SetConsoleActiveScreenBuffer(_originalOutput);
            CloseHandle(_gameOutput);
        }
        g_hConsole = _originalOutput;
    }
};

//=============================================================================
// KKeyboard: GetAsyncKeyState high bit = "key is held now". Comparing with the
// previous frame gives a reliable "pressed this frame" edge, so one key press
// is exactly one action (menus do not skip, turns are not lost).
// (The framework's KInput::GetKeyDown uses the low bit of GetAsyncKeyState,
// which Microsoft documents as unreliable, so the game uses its own class.)
//=============================================================================
class KKeyboard
{
private:
    bool _down[256];
    bool _pressed[256];

    static bool _HasFocus()
    {
        HWND console = GetConsoleWindow();
        // In Windows Terminal the console window is hidden and we cannot tell
        // which window is focused, so input is always accepted there.
        if (console == NULL || !IsWindowVisible(console))
            return true;
        return GetForegroundWindow() == console;
    }

public:
    KKeyboard()
    {
        memset(_down, 0, sizeof(_down));
        memset(_pressed, 0, sizeof(_pressed));
    }

    void Update()
    {
        const bool focused = _HasFocus();
        for (int vk = 1; vk < 256; ++vk) {
            const bool down = focused && (GetAsyncKeyState(vk) & 0x8000) != 0;
            _pressed[vk] = down && !_down[vk];
            _down[vk] = down;
        }
    }

    bool IsDown(int vk) const { return _down[vk & 0xFF]; }
    bool WasPressed(int vk) const { return _pressed[vk & 0xFF]; }

    bool Confirm() const { return WasPressed(VK_RETURN) || WasPressed(VK_SPACE); }
    bool Back() const { return WasPressed(VK_ESCAPE); }
    bool Up() const { return WasPressed(VK_UP) || WasPressed('W'); }
    bool Down() const { return WasPressed(VK_DOWN) || WasPressed('S'); }
    bool Left() const { return WasPressed(VK_LEFT) || WasPressed('A'); }
    bool Right() const { return WasPressed(VK_RIGHT) || WasPressed('D'); }
};

//-----------------------------------------------------------------------------
// global systems
//-----------------------------------------------------------------------------
KRenderer g_renderer;
KKeyboard g_keyboard;

//=============================================================================
// KMap: the play field. Coordinates are "arena cells" (0..w-1, 0..h-1);
// (_ox, _oy) is where cell (0,0) is on the screen. The border is drawn
// around the arena, it is not part of it.
//=============================================================================
struct KPortal
{
    KCell a;
    KCell b;
    WORD  color;
};

class KMap
{
private:
    int  _w = 0;
    int  _h = 0;
    int  _ox = 0;
    int  _oy = 0;
    bool _wrap = false;
    std::vector<unsigned char> _walls;  // 1 = wall
    std::vector<KPortal> _portals;

public:
    void Create(int w, int h, int ox, int oy, bool wrap)
    {
        _w = w;
        _h = h;
        _ox = ox;
        _oy = oy;
        _wrap = wrap;
        _walls.assign(size_t(w * h), 0);
        _portals.clear();
    }

    int  Width() const { return _w; }
    int  Height() const { return _h; }
    bool IsWrap() const { return _wrap; }

    bool InBounds(KCell c) const
    {
        return c.x >= 0 && c.y >= 0 && c.x < _w && c.y < _h;
    }

    // wrap-around mode: leaving one side enters from the opposite side
    KCell Wrap(KCell c) const
    {
        return KCell(((c.x % _w) + _w) % _w, ((c.y % _h) + _h) % _h);
    }

    bool IsWall(KCell c) const
    {
        return InBounds(c) && _walls[size_t(c.y * _w + c.x)] != 0;
    }

    void AddWallRect(int x, int y, int w, int h)
    {
        for (int row = y; row < y + h; ++row)
            for (int col = x; col < x + w; ++col)
                if (InBounds(KCell(col, row)))
                    _walls[size_t(row * _w + col)] = 1;
    }

    void AddPortal(KCell a, KCell b, WORD color)
    {
        KPortal p;
        p.a = a;
        p.b = b;
        p.color = color;
        _portals.push_back(p);
    }

    bool IsPortal(KCell c) const
    {
        for (size_t i = 0; i < _portals.size(); ++i)
            if (_portals[i].a == c || _portals[i].b == c)
                return true;
        return false;
    }

    // if c is a portal, returns true and the partner portal cell in *exit
    bool FindPortalExit(KCell c, KCell* exit) const
    {
        for (size_t i = 0; i < _portals.size(); ++i) {
            if (_portals[i].a == c) { *exit = _portals[i].b; return true; }
            if (_portals[i].b == c) { *exit = _portals[i].a; return true; }
        }
        return false;
    }

    KCell ToScreen(KCell c) const { return KCell(c.x + _ox, c.y + _oy); }

    void Draw(KRenderer& r, double time) const
    {
        const WORD wallAttr = Attr(Color::DarkGray, Color::Gray);

        // border around the arena
        const int bx = _ox - 1, by = _oy - 1, bw = _w + 2, bh = _h + 2;
        if (_wrap) {
            // passable border: dotted, with a hint
            for (int col = bx; col < bx + bw; ++col) {
                r.Put(col, by, ':', Attr(Color::DarkCyan));
                r.Put(col, by + bh - 1, ':', Attr(Color::DarkCyan));
            }
            for (int row = by; row < by + bh; ++row) {
                r.Put(bx, row, ':', Attr(Color::DarkCyan));
                r.Put(bx + bw - 1, row, ':', Attr(Color::DarkCyan));
            }
            r.Print(bx + bw / 2 - 8, by, " ~ WRAP BORDER ~ ", Attr(Color::Cyan));
        }
        else {
            for (int col = bx; col < bx + bw; ++col) {
                r.Put(col, by, '#', wallAttr);
                r.Put(col, by + bh - 1, '#', wallAttr);
            }
            for (int row = by; row < by + bh; ++row) {
                r.Put(bx, row, '#', wallAttr);
                r.Put(bx + bw - 1, row, '#', wallAttr);
            }
        }

        // inner walls
        for (int y = 0; y < _h; ++y)
            for (int x = 0; x < _w; ++x)
                if (_walls[size_t(y * _w + x)] != 0)
                    r.Put(x + _ox, y + _oy, '#', wallAttr);

        // portals: spinning glyph, both ends of a pair share one color
        static const char spinner[] = "|/-\\";
        const int frame = int(time * 8.0);
        for (size_t i = 0; i < _portals.size(); ++i) {
            const WORD attr = Attr(Color::White, _portals[i].color);
            const KCell a = ToScreen(_portals[i].a);
            const KCell b = ToScreen(_portals[i].b);
            r.Put(a.x, a.y, spinner[(frame + int(i)) % 4], attr);
            r.Put(b.x, b.y, spinner[(frame + int(i) + 2) % 4], attr);
        }
    }
};

//=============================================================================
// KSnake: body[0] is the head. Moving = push a new head to the front and pop
// the tail; while growing the tail is not popped.
//=============================================================================
class KSnake
{
private:
    std::deque<KCell> _body;
    std::deque<EDir>  _turns;   // queued turns, max 3
    EDir _dir = Dir_Right;
    int  _grow = 0;             // segments still to be added

public:
    void Reset(KCell head, EDir dir, int length)
    {
        _body.clear();
        _turns.clear();
        _dir = dir;
        _grow = 0;
        const KCell back = DirOffset(Opposite(dir));
        KCell c = head;
        for (int i = 0; i < length; ++i) {
            _body.push_back(c);
            c = c + back;
        }
    }

    // Each key press is queued, so two quick presses between two steps
    // (e.g. UP then LEFT) are both performed. A turn equal to or opposite of
    // the previous direction is ignored: reversing would bite the neck.
    void QueueTurn(EDir d)
    {
        const EDir last = _turns.empty() ? _dir : _turns.back();
        if (d == last || d == Opposite(last))
            return;
        if (_turns.size() < 3)
            _turns.push_back(d);
    }

    // used before the first step of a level
    bool SetDirection(EDir d)
    {
        if (d == Opposite(_dir))
            return false;
        _dir = d;
        _turns.clear();
        return true;
    }

    // called once per step: applies the next queued turn
    EDir TakeNextDirection()
    {
        if (!_turns.empty()) {
            _dir = _turns.front();
            _turns.pop_front();
        }
        return _dir;
    }

    EDir Direction() const { return _dir; }
    const KCell& Head() const { return _body.front(); }
    const std::deque<KCell>& Body() const { return _body; }
    int  Length() const { return (int)_body.size(); }
    bool WillGrow() const { return _grow > 0; }
    void Grow(int n) { _grow += n; }

    // ignoreTail: the tail cell is free if the tail moves away in this step
    bool Occupies(KCell c, bool ignoreTail) const
    {
        size_t n = _body.size();
        if (ignoreTail && n > 0)
            --n;
        for (size_t i = 0; i < n; ++i)
            if (_body[i] == c)
                return true;
        return false;
    }

    void MoveTo(KCell newHead)
    {
        _body.push_front(newHead);
        if (_grow > 0)
            --_grow;
        else
            _body.pop_back();
    }

    void Draw(KRenderer& r, const KMap& map, bool dead, double time) const
    {
        const bool flash = dead && Blink(time, 6.0);
        // tail first, so the head is drawn on top
        for (int i = (int)_body.size() - 1; i >= 1; --i) {
            WORD bg;
            if (dead)
                bg = flash ? Color::Red : Color::DarkRed;
            else
                bg = (i % 2 == 0) ? Color::Green : Color::DarkGreen; // stripes
            const KCell s = map.ToScreen(_body[size_t(i)]);
            r.Put(s.x, s.y, ' ', Attr(Color::Black, bg));
        }
        const KCell h = map.ToScreen(_body.front());
        if (dead)
            r.Put(h.x, h.y, 'X', Attr(Color::White, Color::Red));
        else
            r.Put(h.x, h.y, DirGlyph(_dir), Attr(Color::Black, Color::Yellow));
    }
};

//=============================================================================
// Food and popups
//=============================================================================
enum EFoodType { Food_Apple, Food_Golden };

struct KFood
{
    KCell     pos;
    EFoodType type = Food_Apple;
    bool      active = false;
    double    lifeLeft = 0.0;   // only the golden apple expires
};

struct KPopup
{
    KVector2    start;  // screen position (framework vector)
    std::string text;
    WORD        attr;
    double      age;
    double      life;
};

//=============================================================================
// KMenu: list of lines, one is selected. Up/Down (or W/S) moves the cursor.
//=============================================================================
class KMenu
{
private:
    std::vector<std::string> _items;
    int _selected = 0;

public:
    void SetCount(int n)
    {
        _items.resize(size_t(n));
        if (_selected >= n)
            _selected = 0;
    }
    void SetItem(int i, const std::string& text) { _items[size_t(i)] = text; }
    int  Selected() const { return _selected; }
    void SetSelected(int i) { _selected = i; }

    void HandleNavigation(const KKeyboard& kb)
    {
        const int n = (int)_items.size();
        if (n == 0)
            return;
        if (kb.Up())
            _selected = (_selected + n - 1) % n;
        if (kb.Down())
            _selected = (_selected + 1) % n;
    }

    void Draw(KRenderer& r, int y, double time, WORD normalAttr = Attr(Color::Gray)) const
    {
        for (int i = 0; i < (int)_items.size(); ++i) {
            if (i == _selected) {
                std::string line = (Blink(time, 2.0) ? ">> " : " > ") + _items[size_t(i)] + (Blink(time, 2.0) ? " <<" : " < ");
                r.PrintCentered(y + i, line.c_str(), Attr(Color::Black, Color::Green));
            }
            else {
                r.PrintCentered(y + i, _items[size_t(i)].c_str(), normalAttr);
            }
        }
    }
};

//=============================================================================
// KHighScore: best score in a small text file next to the executable's
// working directory.
//=============================================================================
class KHighScore
{
private:
    static const char* _FileName() { return "snake_highscore.txt"; }

public:
    static int Load()
    {
        FILE* file = NULL;
        int value = 0;
        if (fopen_s(&file, _FileName(), "r") == 0 && file != NULL) {
            if (fscanf_s(file, "%d", &value) != 1 || value < 0)
                value = 0;
            fclose(file);
        }
        return value;
    }

    static void Save(int value)
    {
        FILE* file = NULL;
        if (fopen_s(&file, _FileName(), "w") == 0 && file != NULL) {
            fprintf(file, "%d\n", value);
            fclose(file);
        }
    }
};

//=============================================================================
// Level data. The arena is 78 x 21 cells (80 x 25 screen minus border, HUD
// and footer). Walls are rectangles, portals are pairs of cells.
//=============================================================================
struct KRect { int x, y, w, h; };
struct KPortalDef { int ax, ay, bx, by; };

struct KLevelDef
{
    const char* name;
    int         goal;       // apples needed to clear the level
    double      stepTime;   // seconds per horizontal step at the start
    KCell       start;
    EDir        startDir;
    int         wallCount;
    KRect       walls[10];
    int         portalCount;
    KPortalDef  portals[3];
};

static const int kArenaW = 78;
static const int kArenaH = 21;
static const int kArenaX = 1;   // screen position of arena cell (0,0)
static const int kArenaY = 2;
static const int kStartLength = 4;

static const KLevelDef g_levels[] = {
    { "Open Field", 8, 0.110, KCell(20, 10), Dir_Right,
      0, {},
      1, { { 15, 4, 62, 16 } } },

    { "Four Pillars", 10, 0.100, KCell(30, 10), Dir_Right,
      4, { { 14, 4, 8, 3 }, { 56, 4, 8, 3 }, { 14, 14, 8, 3 }, { 56, 14, 8, 3 } },
      2, { { 5, 10, 72, 10 }, { 38, 2, 38, 18 } } },

    { "Corridors", 12, 0.095, KCell(38, 10), Dir_Right,
      3, { { 0, 6, 30, 1 }, { 48, 6, 30, 1 }, { 16, 14, 46, 1 } },
      2, { { 3, 2, 74, 18 }, { 74, 2, 3, 18 } } },

    { "Fortress", 15, 0.090, KCell(12, 19), Dir_Right,
      10, { { 28, 6, 9, 1 }, { 41, 6, 9, 1 }, { 28, 14, 9, 1 }, { 41, 14, 9, 1 },
            { 28, 7, 1, 7 }, { 49, 7, 1, 7 },
            { 6, 3, 14, 1 }, { 58, 3, 14, 1 }, { 6, 17, 14, 1 }, { 58, 17, 14, 1 } },
      2, { { 33, 10, 4, 10 }, { 44, 10, 73, 10 } } },
};
static const int kLevelCount = int(sizeof(g_levels) / sizeof(g_levels[0]));

static const WORD kPortalColors[3] = { Color::DarkCyan, Color::DarkMagenta, Color::Blue };

static const char*  kSpeedNames[3] = { "Slow", "Normal", "Fast" };
static const double kSpeedFactors[3] = { 1.35, 1.0, 0.70 };   // multiplies step time

// a console cell is about twice as tall as it is wide, so vertical steps take
// longer to make the snake look equally fast in both directions
static const double kVerticalStepFactor = 1.6;

static const double kGoldenLifetime = 7.0;
static const int    kGoldenChance = 25;   // percent, after each apple

//=============================================================================
// KGame: game state machine
//=============================================================================
enum EGameState
{
    State_Title,
    State_HowTo,
    State_Playing,
    State_Paused,
    State_Dying,
    State_GameOver,
    State_LevelClear,
    State_Victory
};

class KGame
{
private:
    bool       _running = true;
    EGameState _state = State_Title;
    double     _time = 0.0;         // total time (animations)
    double     _stateTime = 0.0;    // time since the current state began

    // settings chosen in the title menu
    int  _startLevel = 0;
    int  _speedIndex = 1;
    bool _wrap = false;

    // the current run
    int    _level = 0;
    int    _score = 0;
    int    _highScore = 0;
    bool   _newRecord = false;
    int    _applesThisLevel = 0;
    int    _levelBonus = 0;
    double _stepTimer = 0.0;
    bool   _waitingStart = true;
    std::string _deathReason;

    KMap   _map;
    KSnake _snake;
    KFood  _apple;
    KFood  _golden;
    std::vector<KPopup> _popups;

    std::string _message;
    double      _messageTime = 0.0;

    KMenu _titleMenu;
    KMenu _pauseMenu;
    KMenu _endMenu;

public:
    bool IsRunning() const { return _running; }

    void Initialize()
    {
        _highScore = KHighScore::Load();
        _titleMenu.SetCount(6);
        _pauseMenu.SetCount(3);
        _pauseMenu.SetItem(0, "Resume");
        _pauseMenu.SetItem(1, "Restart");
        _pauseMenu.SetItem(2, "Main Menu");
        _endMenu.SetCount(2);
        _endMenu.SetItem(0, "Play Again");
        _endMenu.SetItem(1, "Main Menu");
        _ChangeState(State_Title);
    }

    void Update(double dt)
    {
        _time += dt;
        _stateTime += dt;
        _messageTime -= dt;

        switch (_state) {
        case State_Title:      _UpdateTitle(); break;
        case State_HowTo:      _UpdateHowTo(); break;
        case State_Playing:    _UpdatePlaying(dt); break;
        case State_Paused:     _UpdatePaused(); break;
        case State_Dying:      _UpdateDying(dt); break;
        case State_GameOver:   _UpdateEndScreen(); break;
        case State_LevelClear: _UpdateLevelClear(dt); break;
        case State_Victory:    _UpdateEndScreen(); break;
        }
    }

    void Draw()
    {
        KRenderer& r = g_renderer;
        r.Clear(Attr(Color::Gray));

        switch (_state) {
        case State_Title:
            _DrawTitle();
            break;
        case State_HowTo:
            _DrawHowTo();
            break;
        default:
            _DrawArena();
            if (_state == State_Playing && _waitingStart) _DrawReadyPanel();
            if (_state == State_Paused)     _DrawPausePanel();
            if (_state == State_GameOver)   _DrawEndPanel(false);
            if (_state == State_Victory)    _DrawEndPanel(true);
            if (_state == State_LevelClear) _DrawLevelClearPanel();
            break;
        }
        r.Present();
    }

private:
    //-------------------------------------------------------------------------
    // state helpers
    //-------------------------------------------------------------------------
    void _ChangeState(EGameState s)
    {
        _state = s;
        _stateTime = 0.0;
    }

    void _SetMessage(const std::string& msg)
    {
        _message = msg;
        _messageTime = 2.5;
    }

    void _StartNewGame()
    {
        _score = 0;
        _newRecord = false;
        _LoadLevel(_startLevel);
        _ChangeState(State_Playing);
    }

    void _LoadLevel(int index)
    {
        _level = index;
        const KLevelDef& def = g_levels[index];

        _map.Create(kArenaW, kArenaH, kArenaX, kArenaY, _wrap);
        for (int i = 0; i < def.wallCount; ++i)
            _map.AddWallRect(def.walls[i].x, def.walls[i].y, def.walls[i].w, def.walls[i].h);
        for (int i = 0; i < def.portalCount; ++i) {
            const KPortalDef& p = def.portals[i];
            _map.AddPortal(KCell(p.ax, p.ay), KCell(p.bx, p.by), kPortalColors[i % 3]);
        }

        _snake.Reset(def.start, def.startDir, kStartLength);
        _applesThisLevel = 0;
        _stepTimer = 0.0;
        _waitingStart = true;
        _golden.active = false;
        _apple.active = false;
        _popups.clear();
        _message.clear();
        _messageTime = 0.0;
        _SpawnApple();
    }

    // the snake speeds up a little with every apple, down to 55% step time
    double _StepInterval() const
    {
        const double base = g_levels[_level].stepTime * kSpeedFactors[_speedIndex];
        double t = base * pow(0.97, _applesThisLevel);
        if (t < base * 0.55)
            t = base * 0.55;
        const EDir d = _snake.Direction();
        if (d == Dir_Up || d == Dir_Down)
            t *= kVerticalStepFactor;
        return t;
    }

    void _FinishRun()
    {
        if (_score > _highScore) {
            _highScore = _score;
            _newRecord = true;
            KHighScore::Save(_highScore);
        }
        _endMenu.SetSelected(0);
    }

    //-------------------------------------------------------------------------
    // Apple generation: collect every free cell (no wall, portal, snake or
    // other food) and pick one at random, so every free cell has the same
    // chance and food never appears inside something. Cells right next to the
    // head are avoided when possible so food does not pop up in your mouth.
    //-------------------------------------------------------------------------
    bool _FindFreeCell(KCell* out) const
    {
        const int w = _map.Width();
        const int h = _map.Height();
        std::vector<unsigned char> blocked(size_t(w * h), 0);

        const std::deque<KCell>& body = _snake.Body();
        for (size_t i = 0; i < body.size(); ++i)
            if (_map.InBounds(body[i]))
                blocked[size_t(body[i].y * w + body[i].x)] = 1;
        if (_apple.active)
            blocked[size_t(_apple.pos.y * w + _apple.pos.x)] = 1;
        if (_golden.active)
            blocked[size_t(_golden.pos.y * w + _golden.pos.x)] = 1;

        std::vector<KCell> anyFree;
        std::vector<KCell> preferred;
        const KCell head = _snake.Head();
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const KCell c(x, y);
                if (blocked[size_t(y * w + x)] || _map.IsWall(c) || _map.IsPortal(c))
                    continue;
                anyFree.push_back(c);
                if (abs(c.x - head.x) + abs(c.y - head.y) >= 4)
                    preferred.push_back(c);
            }
        }

        const std::vector<KCell>& pool = preferred.empty() ? anyFree : preferred;
        if (pool.empty())
            return false;   // board is full
        *out = pool[size_t(RandomInt((int)pool.size()))];
        return true;
    }

    void _SpawnApple()
    {
        KCell c;
        if (_FindFreeCell(&c)) {
            _apple.pos = c;
            _apple.type = Food_Apple;
            _apple.active = true;
        }
        else {
            _apple.active = false;
        }
    }

    void _SpawnGolden()
    {
        KCell c;
        if (_FindFreeCell(&c)) {
            _golden.pos = c;
            _golden.type = Food_Golden;
            _golden.active = true;
            _golden.lifeLeft = kGoldenLifetime;
            _SetMessage("A golden apple appeared! Be quick!");
        }
    }

    void _AddPopup(KCell arenaCell, const std::string& text, WORD attr)
    {
        const KCell s = _map.ToScreen(arenaCell);
        KPopup p;
        p.start = KVector2(s.x - (double)text.size() / 2.0 + 0.5, s.y - 1);
        p.text = text;
        p.attr = attr;
        p.age = 0.0;
        p.life = 0.9;
        _popups.push_back(p);
    }

    //-------------------------------------------------------------------------
    // Title / How to play
    //-------------------------------------------------------------------------
    void _UpdateTitle()
    {
        const KKeyboard& kb = g_keyboard;
        _titleMenu.HandleNavigation(kb);
        const int sel = _titleMenu.Selected();

        // Left/Right change the option under the cursor
        int delta = 0;
        if (kb.Left()) delta = -1;
        if (kb.Right()) delta = +1;
        if (kb.Confirm() && sel >= 1 && sel <= 3) delta = +1;
        if (delta != 0) {
            if (sel == 1) _startLevel = (_startLevel + delta + kLevelCount) % kLevelCount;
            if (sel == 2) _speedIndex = (_speedIndex + delta + 3) % 3;
            if (sel == 3) _wrap = !_wrap;
        }

        if (kb.Confirm()) {
            if (sel == 0) _StartNewGame();
            if (sel == 4) _ChangeState(State_HowTo);
            if (sel == 5) _running = false;
        }
        if (kb.Back())
            _running = false;
    }

    void _UpdateHowTo()
    {
        if (g_keyboard.Back() || g_keyboard.Confirm())
            _ChangeState(State_Title);
    }

    //-------------------------------------------------------------------------
    // Playing
    //-------------------------------------------------------------------------
    void _ReadDirectionInput()
    {
        const KKeyboard& kb = g_keyboard;
        EDir pressed[4];
        int count = 0;
        if (kb.Up())    pressed[count++] = Dir_Up;
        if (kb.Right()) pressed[count++] = Dir_Right;
        if (kb.Down())  pressed[count++] = Dir_Down;
        if (kb.Left())  pressed[count++] = Dir_Left;

        for (int i = 0; i < count; ++i) {
            if (_waitingStart) {
                // first key of a level picks the direction and starts moving
                if (_snake.SetDirection(pressed[i])) {
                    _waitingStart = false;
                    _stepTimer = _StepInterval(); // take the first step now
                }
            }
            else {
                _snake.QueueTurn(pressed[i]);
            }
        }
    }

    void _UpdatePlaying(double dt)
    {
        if (g_keyboard.Back() || g_keyboard.WasPressed('P')) {
            _pauseMenu.SetSelected(0);
            _ChangeState(State_Paused);
            return;
        }

        _ReadDirectionInput();
        _UpdatePopups(dt);
        if (_waitingStart)
            return;

        if (_golden.active) {
            _golden.lifeLeft -= dt;
            if (_golden.lifeLeft <= 0.0) {
                _golden.active = false;
                _SetMessage("The golden apple rotted away...");
            }
        }

        // fixed-time steps: the snake moves one cell every _StepInterval()
        _stepTimer += dt;
        int guard = 0;
        while (_state == State_Playing && _stepTimer >= _StepInterval() && guard++ < 4) {
            _stepTimer -= _StepInterval();
            _StepSnake();
        }
    }

    void _StepSnake()
    {
        const EDir dir = _snake.TakeNextDirection();
        KCell next = _snake.Head() + DirOffset(dir);

        // 1) border: wall or wrap
        if (!_map.InBounds(next)) {
            if (!_map.IsWrap()) { _Kill("You crashed into the border!"); return; }
            next = _map.Wrap(next);
        }

        // 2) portal: come out of the partner portal, same direction
        KCell exitCell;
        if (_map.FindPortalExit(next, &exitCell)) {
            next = exitCell + DirOffset(dir);
            if (!_map.InBounds(next)) {
                if (!_map.IsWrap()) { _Kill("You came out of a portal into the border!"); return; }
                next = _map.Wrap(next);
            }
            _SetMessage("Whoosh! Through the portal.");
        }

        // 3) walls and own body (the tail cell is free unless we are growing)
        if (_map.IsWall(next)) { _Kill("You crashed into a wall!"); return; }
        if (_snake.Occupies(next, !_snake.WillGrow())) { _Kill("You bit your own tail!"); return; }

        _snake.MoveTo(next);

        // 4) food
        if (_apple.active && next == _apple.pos)
            _EatApple();
        else if (_golden.active && next == _golden.pos)
            _EatGolden();
    }

    void _EatApple()
    {
        const int points = 10 * (_level + 1);
        _score += points;
        _snake.Grow(2);
        ++_applesThisLevel;
        _AddPopup(_apple.pos, "+" + std::to_string(points), Attr(Color::Yellow));
        _apple.active = false;

        if (_applesThisLevel >= g_levels[_level].goal) {
            _golden.active = false;
            _levelBonus = 100 * (_level + 1);
            _score += _levelBonus;
            _ChangeState(State_LevelClear);
            return;
        }

        _SpawnApple();
        if (!_apple.active) {   // no free cell left: the board is full
            _levelBonus = 100 * (_level + 1);
            _score += _levelBonus;
            _ChangeState(State_LevelClear);
            return;
        }
        if (!_golden.active && RandomInt(100) < kGoldenChance)
            _SpawnGolden();
    }

    void _EatGolden()
    {
        const int points = 50 * (_level + 1);
        _score += points;
        _snake.Grow(3);
        _AddPopup(_golden.pos, "+" + std::to_string(points) + "!", Attr(Color::Yellow, Color::DarkYellow));
        _golden.active = false;
        _SetMessage("Delicious golden apple!");
    }

    void _Kill(const char* reason)
    {
        _deathReason = reason;
        _SetMessage(reason);
        _ChangeState(State_Dying);
    }

    void _UpdatePopups(double dt)
    {
        for (size_t i = 0; i < _popups.size();) {
            _popups[i].age += dt;
            if (_popups[i].age >= _popups[i].life)
                _popups.erase(_popups.begin() + (ptrdiff_t)i);
            else
                ++i;
        }
    }

    //-------------------------------------------------------------------------
    // Pause / dying / end screens
    //-------------------------------------------------------------------------
    void _UpdatePaused()
    {
        _pauseMenu.HandleNavigation(g_keyboard);
        if (g_keyboard.WasPressed('P')) {
            _ChangeState(State_Playing);
            return;
        }
        if (g_keyboard.Back()) {
            _ChangeState(State_Title);
            return;
        }
        if (g_keyboard.Confirm()) {
            switch (_pauseMenu.Selected()) {
            case 0: _ChangeState(State_Playing); break;
            case 1: _StartNewGame(); break;
            case 2: _ChangeState(State_Title); break;
            }
        }
    }

    void _UpdateDying(double dt)
    {
        _UpdatePopups(dt);
        if (_stateTime >= 1.5) {   // let the blinking red snake play out
            _FinishRun();
            _ChangeState(State_GameOver);
        }
    }

    void _UpdateLevelClear(double dt)
    {
        _UpdatePopups(dt);
        if (_stateTime < 0.5)
            return;    // ignore keys that were still held from playing
        if (_stateTime >= 3.0 || g_keyboard.Confirm()) {
            if (_level + 1 >= kLevelCount) {
                _FinishRun();
                _ChangeState(State_Victory);
            }
            else {
                _LoadLevel(_level + 1);
                _ChangeState(State_Playing);
            }
        }
    }

    void _UpdateEndScreen()
    {
        _endMenu.HandleNavigation(g_keyboard);
        if (g_keyboard.Back()) {
            _ChangeState(State_Title);
            return;
        }
        if (g_keyboard.Confirm()) {
            if (_endMenu.Selected() == 0)
                _StartNewGame();
            else
                _ChangeState(State_Title);
        }
    }

    //=========================================================================
    // Drawing
    //=========================================================================
    void _DrawArena()
    {
        KRenderer& r = g_renderer;
        _map.Draw(r, _time);

        if (_apple.active) {
            const KCell s = _map.ToScreen(_apple.pos);
            r.Put(s.x, s.y, '@', Attr(Color::Red));
        }
        if (_golden.active) {
            // blinks during the last 2 seconds
            if (_golden.lifeLeft > 2.0 || Blink(_time, 6.0)) {
                const KCell s = _map.ToScreen(_golden.pos);
                r.Put(s.x, s.y, '$', Attr(Color::Yellow));
            }
        }

        const bool dead = (_state == State_Dying || _state == State_GameOver);
        _snake.Draw(r, _map, dead, _time);

        // floating score texts move up using KVector2::Lerp from the framework
        for (size_t i = 0; i < _popups.size(); ++i) {
            const KPopup& p = _popups[i];
            const KVector2 end = p.start + KVector2(0, -2);
            const KVector2 pos = KVector2::Lerp(p.start, end, p.age / p.life);
            r.Print(int(pos.x), int(pos.y), p.text.c_str(), p.attr);
        }

        _DrawHud();
        _DrawFooter();
    }

    void _DrawHud()
    {
        KRenderer& r = g_renderer;
        const WORD bar = Attr(Color::White, Color::DarkBlue);
        r.Fill(0, 0, r.Width(), 1, ' ', bar);

        int x = 0;
        x += r.Printf(x, 0, Attr(Color::Black, Color::Green), " SNAKE ");
        x += r.Printf(x, 0, bar, " L%d:%s ", _level + 1, g_levels[_level].name);
        x += r.Printf(x, 0, Attr(Color::Yellow, Color::DarkBlue), " Score %06d ", _score);
        x += r.Printf(x, 0, Attr(Color::Cyan, Color::DarkBlue), " Best %06d ", MaxInt(_score, _highScore));
        x += r.Printf(x, 0, Attr(Color::Red, Color::DarkBlue), " Apples %d/%d ", _applesThisLevel, g_levels[_level].goal);
        x += r.Printf(x, 0, Attr(Color::Green, Color::DarkBlue), " Len %d ", _snake.Length());
        if (_golden.active)
            r.Printf(x, 0, Attr(Color::Black, Color::Yellow), " $ %.1fs ", _golden.lifeLeft);
    }

    void _DrawFooter()
    {
        KRenderer& r = g_renderer;
        const int y = r.Height() - 1;
        r.Print(1, y, "Arrows/WASD: move   P: pause   Esc: menu", Attr(Color::DarkGray));
        if (_state == State_Playing && _waitingStart) {
            if (Blink(_time, 1.5))
                r.Print(44, y, ">> press a direction to start <<", Attr(Color::Yellow));
        }
        else if (_messageTime > 0.0) {
            const int len = (int)_message.size();
            r.Print(r.Width() - 1 - len, y, _message.c_str(), Attr(Color::Cyan));
        }
    }

    // the intro card is drawn in the half of the arena away from the snake
    void _DrawReadyPanel()
    {
        KRenderer& r = g_renderer;
        const KLevelDef& def = g_levels[_level];
        const int w = 40, h = 6;
        const int x = (r.Width() - w) / 2;
        const int y = (_map.ToScreen(_snake.Head()).y >= 12) ? 4 : 15;
        char title[64];
        StringCchPrintfA(title, 64, "LEVEL %d", _level + 1);
        r.Panel(x, y, w, h, Attr(Color::Yellow, Color::DarkBlue), Attr(Color::White, Color::DarkBlue), title);
        r.Printf(x + (w - (int)strlen(def.name)) / 2, y + 1, Attr(Color::White, Color::DarkBlue), "%s", def.name);
        char goal[64];
        StringCchPrintfA(goal, 64, "Eat %d apples to clear the level", def.goal);
        r.Print(x + (w - (int)strlen(goal)) / 2, y + 2, goal, Attr(Color::Gray, Color::DarkBlue));
        const char* hint = "Press a direction key to start";
        r.Print(x + (w - (int)strlen(hint)) / 2, y + 4, hint,
                Blink(_time, 1.5) ? Attr(Color::Yellow, Color::DarkBlue) : Attr(Color::DarkYellow, Color::DarkBlue));
    }

    void _DrawPausePanel()
    {
        KRenderer& r = g_renderer;
        const int w = 30, h = 8;
        const int x = (r.Width() - w) / 2, y = 8;
        r.Panel(x, y, w, h, Attr(Color::White, Color::DarkBlue), Attr(Color::Gray, Color::DarkBlue), "PAUSED");
        _pauseMenu.Draw(r, y + 2, _time, Attr(Color::Gray, Color::DarkBlue));
        r.PrintCentered(y + h - 2, "P: resume  Esc: menu", Attr(Color::DarkGray, Color::DarkBlue));
    }

    void _DrawLevelClearPanel()
    {
        KRenderer& r = g_renderer;
        const int w = 40, h = 8;
        const int x = (r.Width() - w) / 2, y = 8;
        r.Panel(x, y, w, h, Attr(Color::Black, Color::Green), Attr(Color::White, Color::DarkGreen), "LEVEL CLEAR!");
        char line[80];
        StringCchPrintfA(line, 80, "Level bonus  +%d", _levelBonus);
        r.PrintCentered(y + 2, line, Attr(Color::Yellow, Color::DarkGreen));
        StringCchPrintfA(line, 80, "Score  %d", _score);
        r.PrintCentered(y + 3, line, Attr(Color::White, Color::DarkGreen));
        if (_level + 1 < kLevelCount)
            StringCchPrintfA(line, 80, "Next: %s", g_levels[_level + 1].name);
        else
            StringCchPrintfA(line, 80, "That was the final level!");
        r.PrintCentered(y + 5, line, Attr(Color::White, Color::DarkGreen));
        // progress bar until the next level starts automatically
        const int barW = w - 4;
        int filled = int(barW * (_stateTime / 3.0));
        if (filled > barW) filled = barW;
        r.Fill(x + 2, y + 6, filled, 1, ' ', Attr(Color::Black, Color::Green));
    }

    void _DrawEndPanel(bool victory)
    {
        KRenderer& r = g_renderer;
        const int w = 46, h = 11;
        const int x = (r.Width() - w) / 2, y = 6;
        const WORD bg = victory ? Color::DarkGreen : Color::DarkRed;
        r.Panel(x, y, w, h, Attr(Color::White, bg), Attr(Color::Gray, bg), victory ? "YOU WIN!" : "GAME OVER");

        if (victory)
            r.PrintCentered(y + 2, "You cleared every level. Well played!", Attr(Color::Yellow, bg));
        else
            r.PrintCentered(y + 2, _deathReason.c_str(), Attr(Color::Yellow, bg));

        char line[80];
        StringCchPrintfA(line, 80, "Score %d     Best %d", _score, _highScore);
        r.PrintCentered(y + 4, line, Attr(Color::White, bg));
        if (_newRecord && Blink(_time, 2.0))
            r.PrintCentered(y + 5, "*** NEW HIGH SCORE ***", Attr(Color::Black, Color::Yellow));

        _endMenu.Draw(r, y + 7, _time, Attr(Color::Gray, bg));
    }

    //-------------------------------------------------------------------------
    // Title screen: big block letters with a moving highlight, an animated
    // snake running around the screen edge, and the main menu.
    //-------------------------------------------------------------------------
    void _DrawTitle()
    {
        KRenderer& r = g_renderer;
        static const char* font[5][5] = {
            { " ####", "#    ", " ### ", "    #", "#### " },  // S
            { "#   #", "##  #", "# # #", "#  ##", "#   #" },  // N
            { " ### ", "#   #", "#####", "#   #", "#   #" },  // A
            { "#   #", "#  # ", "###  ", "#  # ", "#   #" },  // K
            { "#####", "#    ", "#### ", "#    ", "#####" },  // E
        };
        const int letterW = 12;               // 5 cells * 2 columns + 2 spacing
        const int left = (r.Width() - (5 * letterW - 2)) / 2;
        const int top = 2;
        const int shine = int(_time * 25.0) % 90;
        for (int letter = 0; letter < 5; ++letter) {
            for (int row = 0; row < 5; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (font[letter][row][col] != '#')
                        continue;
                    const int sx = left + letter * letterW + col * 2;
                    const int d = sx + row - shine;
                    const WORD bg = (d >= 0 && d < 6) ? Color::Yellow : Color::Green;
                    r.Put(sx, top + row, ' ', Attr(Color::Black, bg));
                    r.Put(sx + 1, top + row, ' ', Attr(Color::Black, bg));
                }
            }
        }
        r.PrintCentered(top + 6, "a console game  -  C++ Console Game Framework", Attr(Color::DarkGreen));

        // animated snake around the edge of the screen
        const int perimeter = 2 * (r.Width() + r.Height()) - 4;
        const int headIndex = int(_time * 22.0);
        for (int i = 13; i >= 0; --i) {
            const KCell c = _PerimeterCell(((headIndex - i) % perimeter + perimeter) % perimeter);
            if (i == 0)
                r.Put(c.x, c.y, 'O', Attr(Color::Black, Color::Yellow));
            else
                r.Put(c.x, c.y, ' ', Attr(Color::Black, (i % 2) ? Color::DarkGreen : Color::Green));
        }

        // menu (texts rebuilt every frame because options change)
        char line[64];
        _titleMenu.SetItem(0, "Start Game");
        StringCchPrintfA(line, 64, "Level  < %d: %s >", _startLevel + 1, g_levels[_startLevel].name);
        _titleMenu.SetItem(1, line);
        StringCchPrintfA(line, 64, "Speed  < %s >", kSpeedNames[_speedIndex]);
        _titleMenu.SetItem(2, line);
        _titleMenu.SetItem(3, _wrap ? "Border < Wrap Around >" : "Border < Solid Walls >");
        _titleMenu.SetItem(4, "How to Play");
        _titleMenu.SetItem(5, "Quit");
        _titleMenu.Draw(r, 11, _time);

        StringCchPrintfA(line, 64, "High score: %d", _highScore);
        r.PrintCentered(18, line, Attr(Color::Cyan));
        r.PrintCentered(21, "Up/Down: choose   Left/Right: change   Enter: select", Attr(Color::DarkGray));
    }

    // index 0..perimeter-1 walks clockwise around the screen edge
    KCell _PerimeterCell(int i) const
    {
        const int w = g_renderer.Width(), h = g_renderer.Height();
        if (i < w) return KCell(i, 0);
        i -= w;
        if (i < h - 1) return KCell(w - 1, i + 1);
        i -= h - 1;
        if (i < w - 1) return KCell(w - 2 - i, h - 1);
        i -= w - 1;
        return KCell(0, h - 2 - i);
    }

    void _DrawHowTo()
    {
        KRenderer& r = g_renderer;
        const WORD bg = Color::Black;
        const WORD head = Attr(Color::Cyan, bg);
        const WORD text = Attr(Color::Gray, bg);
        r.Panel(2, 1, r.Width() - 4, r.Height() - 2, Attr(Color::Green), text, "HOW TO PLAY");

        int y = 3;
        r.Print(5, y++, "CONTROLS", head);
        r.Print(7, y++, "Arrow keys / W A S D   steer the snake (quick double turns work)", text);
        r.Print(7, y++, "P or Esc               pause the game", text);
        r.Print(7, y++, "Enter / Space          confirm in menus", text);
        ++y;
        r.Print(5, y++, "THINGS ON THE FIELD", head);

        r.Put(7, y, '>', Attr(Color::Black, Color::Yellow));
        r.Put(8, y, ' ', Attr(Color::Black, Color::DarkGreen));
        r.Put(9, y, ' ', Attr(Color::Black, Color::Green));
        r.Print(14, y++, "your snake - do not bite your own body!", text);

        r.Put(7, y, '@', Attr(Color::Red));
        r.Print(14, y++, "apple: +10 x level, grow by 2", text);

        r.Put(7, y, '$', Attr(Color::Yellow));
        r.Print(14, y++, "golden apple: +50 x level, grow by 3, rots after 7 seconds", text);

        r.Print(7, y, "###", Attr(Color::DarkGray, Color::Gray));
        r.Print(14, y++, "wall: crashing into it ends the game", text);

        r.Put(7, y, '|', Attr(Color::White, Color::DarkCyan));
        r.Put(9, y, '/', Attr(Color::White, Color::DarkMagenta));
        r.Print(14, y++, "portals: enter one, come out of its twin (same color)", text);
        ++y;
        r.Print(5, y++, "RULES", head);
        r.Print(7, y++, "Eat the required number of apples to clear a level (4 levels).", text);
        r.Print(7, y++, "Every apple makes the snake a little faster.", text);
        r.Print(7, y++, "'Wrap Around' border: leave one side, enter from the other side.", text);

        r.PrintCentered(r.Height() - 2, " Press Enter or Esc to go back ", Attr(Color::Black, Color::Green));
    }
};

KGame g_game;

//=============================================================================
// main: same loop structure as the framework (clock based elapsed time,
// Sleep(10) per frame), with input -> update -> draw.
//=============================================================================
int main(void)
{
    srand((unsigned)time(NULL));

    g_hwndConsole = GetConsoleWindow();
    g_hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    KConsoleSession console;
    console.Begin(g_width, g_height);
    g_renderer.Initialize(g_width, g_height);
    g_game.Initialize();

    clock_t prevClock = clock();
    clock_t currClock = prevClock;
    while (g_game.IsRunning())
    {
        prevClock = currClock;
        currClock = clock();
        double elapsedTime = ((double)currClock - (double)prevClock) / CLOCKS_PER_SEC;
        if (elapsedTime > 0.1)
            elapsedTime = 0.1;  // e.g. after dragging the window: no big jumps

        g_keyboard.Update();
        g_game.Update(elapsedTime);
        g_game.Draw();
        Sleep(10);
    }

    console.End();
    return 0;
}
