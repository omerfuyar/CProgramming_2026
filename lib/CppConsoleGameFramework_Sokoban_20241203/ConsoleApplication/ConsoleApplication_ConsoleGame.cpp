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

#define EMPTY		0
#define WALL		1
#define BOX			2
#define GOAL		3

const char g_symbolLookup[] = { ".#$O" }; // empty, wall, box, goal
double g_drawScale = 1.0;
const int g_numRows = 10;
const int g_numCols = 10;
int g_iplayerx = 1; // C example(So doesn't used KVector2 class)
int g_iplayery = 1;
int g_iScore = 0;
int g_board[g_numRows][g_numCols] = { // Example before C structure(So doesn't used structure array)
	{1,0,1,1,1,1,1,1,1,1},
	{1,0,0,0,0,0,0,0,0,1},
	{1,0,0,0,0,0,0,0,0,1},
	{1,0,0,0,0,0,0,0,0,1},
	{1,0,0,0,0,0,0,0,0,1},
	{1,0,0,3,3,3,3,0,0,1},
	{1,0,0,0,0,0,0,0,0,1},
	{1,0,0,0,0,0,0,0,0,1},
	{1,0,0,0,0,0,0,0,0,1},
	{1,1,1,1,1,1,1,1,1,1},
};
int g_boardLayer2[g_numRows][g_numCols] = {
	{0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0},
	{0,0,0,2,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,2,2,2,0,0},
	{0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0},
};
bool isScoreModified = true;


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

void DrawBoard(int board[g_numRows][g_numCols], int layer)
{
	for (int r = 0; r < g_numRows; ++r) {
		for (int c = 0; c < g_numCols; ++c) {
			if (board[r][c] == EMPTY && layer == 1)
				PutCh(c, r, g_symbolLookup[EMPTY]);
			else if (board[r][c] == WALL)
                PutCh(c, r, g_symbolLookup[WALL]);
			else if (board[r][c] == BOX)
                PutCh(c, r, g_symbolLookup[BOX]);
			else if (board[r][c] == GOAL)
                PutCh(c, r, g_symbolLookup[GOAL]);
		}
	}
}

void DrawPlayer(int x, int y)
{
    PutCh(x, y, '@');
}

void DrawScore()
{
	PutTextf(11, 0, "Score : %i", g_iScore);
}

void Update(double elapsedTime)
{
	g_drawScale = 1.0;
	//DrawLine(-g_width / 2, 0, g_width / 2, 0, '.');
	//DrawLine(0, -g_height / 2, 0, g_height / 2, '.');

	//PutTextf(0, 0, "%g", elapsedTime);
	//
	// game object update logic here
	//
	int tx = g_iplayerx;
	int ty = g_iplayery;

	// get key input
	int ch = _getch();
	// update player position
	if (Input.GetKeyDown(VK_LEFT))
		tx = g_iplayerx - 1;
	else if (Input.GetKeyDown(VK_RIGHT))
		tx = g_iplayerx + 1;
	else if (Input.GetKeyDown(VK_UP))
		ty = g_iplayery - 1;
	else if (Input.GetKeyDown(VK_DOWN))
		ty = g_iplayery + 1;

	if (g_boardLayer2[ty][tx] == BOX)
	{
		int xoffset = tx - g_iplayerx;
		int yoffset = ty - g_iplayery;
		int xnew = tx + xoffset;
		int ynew = ty + yoffset;
		if ((g_board[ynew][xnew] == EMPTY || g_board[ynew][xnew] == GOAL)
			&& g_boardLayer2[ynew][xnew] == EMPTY)
		{
			g_boardLayer2[ty][tx] = EMPTY;
			g_boardLayer2[ynew][xnew] = BOX;
			//{{
			if (g_board[ynew][xnew] == GOAL && g_board[ty][tx] == EMPTY)
				g_iScore += 1;
			else if (g_board[ynew][xnew] == EMPTY && g_board[ty][tx] == GOAL)
				g_iScore -= 1;
			//}}
		}
	}

	//if ("만약 (tx,ty)위치가 벽이 아니면") {
	if ((g_board[ty][tx] == EMPTY || g_board[ty][tx] == GOAL) && g_boardLayer2[ty][tx] == EMPTY) {
		g_iplayerx = tx;
		g_iplayery = ty;
	}
}

void DrawGameWorld() {
	//
	// game object drawing routine here
	//
	DrawBoard(g_board, 1);
	DrawBoard(g_boardLayer2, 2);
	DrawPlayer(g_iplayerx, g_iplayery);
	if (isScoreModified == true)
	{
		DrawScore();
	}

	DrawBuffer();
}

int main(void)
{
    g_hwndConsole = GetConsoleWindow();
    g_hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    ShowCursor(false);

    bool isGameLoop = true;
    clock_t prevClock = clock();
    clock_t currClock = prevClock;

	DrawGameWorld();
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
