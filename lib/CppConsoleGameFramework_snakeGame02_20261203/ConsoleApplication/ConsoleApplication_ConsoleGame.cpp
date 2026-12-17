#include "MyUtil.h"
#include <cwchar>
#define _USE_MATH_DEFINES
#include <cmath>
#include "KMatrix2.h"
#include <complex>
#include <Windows.h>
#include <WinUser.h>
#include <strsafe.h>
#include "KInput.h"
#include <vector>

double g_drawScale = 1.0;

void DrawLine(double x, double y, double x2, double y2, char ch)
{
    KVector2 center{ g_width / 2.0, g_height / 2.0 };
    ScanLine(int(x * g_drawScale + center.x), int(-y * g_drawScale + center.y)
        , int(x2 * g_drawScale + center.x), int(-y2 * g_drawScale + center.y), ch);
}

void DrawLine(KVector2 v0, KVector2 v1, char ch)
{
    KVector2 center{ g_width / 2.0, g_height / 2.0 };
    ScanLine(int(v0.x * g_drawScale + center.x), int(-v0.y * g_drawScale + center.y)
        , int(v1.x * g_drawScale + center.x), int(-v1.y * g_drawScale + center.y), ch);
}

class KSnake
{
private:
    KVector2 _pos;
    KVector2 _velocity;
    std::vector<KVector2>   _body;
    int     _length;

private:
    void _UpdateSnake(KVector2 headPos) {
        for (int i = _length - 2; i >= 0; --i) {
            _body[i + 1] = _body[i];
        }
        _body[0] = headPos;
    }
public:
    void Initialize(KVector2 pos, KVector2 vel) {
        _pos = pos;
        _velocity = vel;
        _length = 5;
        _body.reserve(_length);
        for (int i = 0; i < _length; ++i) {
            _body.push_back(_pos);
        }
    }
    void Update(double elapsedTime) {
        const double speed = _velocity.Length();
        if (Input.GetKeyDown(VK_LEFT)) {
            _velocity = KVector2(-speed, 0);
        }
        if (Input.GetKeyDown(VK_RIGHT)) {
            _velocity = KVector2(+speed, 0);
        }
        if (Input.GetKeyDown(VK_UP)) {
            _velocity = KVector2(0, -speed);
        }
        if (Input.GetKeyDown(VK_DOWN)) {
            _velocity = KVector2(0, +speed);
        }

        KVector2 oldPos = _pos;
        _pos = _pos + _velocity * elapsedTime;
        if (int(_pos.x) != int(oldPos.x) || int(_pos.y) != int(oldPos.y)) {
            _UpdateSnake(_pos);
        }
    }
    void Draw() {
        for (int i = 1; i < _length; ++i) {
            const KVector2& pos = _body[i];
            PutText(int(pos.x), int(pos.y), "o");
        }
        PutText(int(_body[0].x), int(_body[0].y), "O");
    }
    void AddTail(int newTailCount) {
        KVector2 lastPos = _body[_length - 1];
        for (int i = 0; i < newTailCount; ++i) {
            _body.push_back(lastPos);
        }
        _length += newTailCount;
    }
};

class KApple
{
private:
    KVector2 _pos;
public:
    KApple(KVector2 pos = KVector2::zero) {
        _pos = pos;
    }
    void SetPosition(KVector2 pos) {
        _pos = pos;
    }
    void Update(double elapsedTime) {
        // do nothing
    }
    void Draw() {
        PutCh(_pos.x, _pos.y, '@');
    }
};


KSnake g_snake;
KApple g_apple;

void Update(double elapsedTime)
{
    g_drawScale = 1.0;
    DrawLine(-g_width / 2, 0, g_width / 2, 0, '.');
    DrawLine(0, -g_height / 2, 0, g_height / 2, '.');
    PutTextf(0, 0, "%g", elapsedTime);

    if (Input.GetKeyDown(VK_SPACE)) {
        g_snake.AddTail(3);
    }

    g_apple.Update(elapsedTime);
    g_snake.Update(elapsedTime);
}

void DrawGameWorld() {
    g_apple.Draw();
    g_snake.Draw();
    DrawBuffer();
}

void GenerateApple() {
    KVector2 pos;
    pos.x = rand() % g_width;
    pos.y = rand() % g_height;
    g_apple.SetPosition(pos);
}

int main(void)
{
    srand(time(NULL));

    g_hwndConsole = GetConsoleWindow();
    g_hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    ShowCursor(false);

    bool isGameLoop = true;
    clock_t prevClock = clock();
    clock_t currClock = prevClock;
    int i = 1;

    g_snake.Initialize(KVector2(5, 5), KVector2(2, 0));
    GenerateApple();
    while (isGameLoop == true)
    {
        if (Input.GetKeyDown(VK_ESCAPE)) {
            isGameLoop = false;
        }
        prevClock = currClock;
        currClock = clock();
        const double elapsedTime = ((double)currClock - (double)prevClock) / CLOCKS_PER_SEC;
        ClearBuffer();
        Input.Update(elapsedTime);
        Update(elapsedTime);
        Sleep(10);
        DrawGameWorld();
    }
}
