#include "MyUtil.h"
#include "KInput.h"
#include <Windows.h>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace
{
const int EMPTY = 0;
const int WALL = 1;
const int BOX = 2;
const int GOAL = 3;
const int MAX_ROWS = 18;
const int MAX_COLS = 36;
const int MAX_UNDO = 4096;
const char* DEFAULT_LEVEL_FILE = "levels.txt";

struct LevelData
{
	int rows = 0;
	int cols = 0;
	int board[MAX_ROWS][MAX_COLS] = {};
	int boxes[MAX_ROWS][MAX_COLS] = {};
	int playerX = 0;
	int playerY = 0;
	int goals = 0;
	int initialScore = 0;
	std::string name;
};

struct MoveRecord
{
	int playerX = 0;
	int playerY = 0;
	int score = 0;
	int boxFromX = 0;
	int boxFromY = 0;
	int boxToX = 0;
	int boxToY = 0;
	bool movedBox = false;
};

struct GameState
{
	int currentLevel = 0;
	int board[MAX_ROWS][MAX_COLS] = {};
	int boxes[MAX_ROWS][MAX_COLS] = {};
	int playerX = 0;
	int playerY = 0;
	int score = 0;
	int totalGoals = 0;
	int moveCount = 0;
	int pushCount = 0;
	int resetCount = 0;
	double levelElapsedTime = 0.0;
	bool levelCleared = false;
	std::vector<MoveRecord> undoStack;
};

std::vector<LevelData> g_levels;
GameState g_game;
std::string g_sourceFile;
std::string g_status = "Ready. Use arrows or WASD to move.";
std::string g_hint = "R: reset   Z/Backspace: undo   N/P: next/previous   Esc: quit";

std::string Trim(const std::string& value)
{
	const size_t first = value.find_first_not_of(" \t\r\n");
	if (first == std::string::npos)
		return std::string();
	const size_t last = value.find_last_not_of(" \t\r\n");
	return value.substr(first, last - first + 1);
}

std::string Lowercase(std::string value)
{
	std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
		return static_cast<char>(std::tolower(ch));
	});
	return value;
}

bool IsLevelHeader(const std::string& line)
{
	const std::string lowered = Lowercase(Trim(line));
	return lowered.compare(0, 5, "level") == 0;
}

bool IsMapRow(const std::string& line)
{
	return !line.empty() && line.find_first_not_of("#.$/@*+") == std::string::npos;
}

bool BuildLevel(const std::string& name, const std::vector<std::string>& rows,
	LevelData& level, std::string& error)
{
	if (rows.empty() || rows.size() > MAX_ROWS)
	{
		error = "A level must contain between 1 and " + std::to_string(MAX_ROWS) + " map rows.";
		return false;
	}

	const size_t width = rows.front().size();
	if (width == 0 || width > MAX_COLS)
	{
		error = "A level row must contain between 1 and " + std::to_string(MAX_COLS) + " cells.";
		return false;
	}

	level = LevelData{};
	level.name = name.empty() ? "Level" : name;
	level.rows = static_cast<int>(rows.size());
	level.cols = static_cast<int>(width);
	int playerCount = 0;
	int boxCount = 0;

	for (int row = 0; row < level.rows; ++row)
	{
		if (rows[row].size() != width)
		{
			error = "All map rows in a level must have the same width.";
			return false;
		}
		for (int col = 0; col < level.cols; ++col)
		{
			const char cell = rows[row][col];
			switch (cell)
			{
			case '#':
				level.board[row][col] = WALL;
				break;
			case '/':
				level.board[row][col] = GOAL;
				++level.goals;
				break;
			case '$':
				level.boxes[row][col] = BOX;
				++boxCount;
				break;
			case '*':
				level.board[row][col] = GOAL;
				level.boxes[row][col] = BOX;
				++level.goals;
				++boxCount;
				++level.initialScore;
				break;
			case '@':
				level.playerX = col;
				level.playerY = row;
				++playerCount;
				break;
			case '+':
				level.board[row][col] = GOAL;
				level.playerX = col;
				level.playerY = row;
				++level.goals;
				++playerCount;
				break;
			case '.':
				break;
			default:
				error = "Unsupported map character in level '" + level.name + "'.";
				return false;
			}
		}
	}

	if (playerCount != 1)
	{
		error = "Each level must contain exactly one player (@ or +).";
		return false;
	}
	if (boxCount == 0 || boxCount != level.goals)
	{
		error = "Each level must contain the same nonzero number of boxes and goals.";
		return false;
	}
	return true;
}

bool LoadLevels(const std::string& path, std::vector<LevelData>& levels, std::string& error)
{
	std::ifstream input(path);
	if (!input)
	{
		error = "Could not open level file: " + path;
		return false;
	}

	std::vector<std::string> rows;
	std::string name;
	std::string line;
	int levelNumber = 0;
	const auto finishLevel = [&]() -> bool {
		if (rows.empty())
			return true;
		LevelData level;
		if (!BuildLevel(name, rows, level, error))
			return false;
		levels.push_back(level);
		rows.clear();
		++levelNumber;
		return true;
	};

	while (std::getline(input, line))
	{
		line = Trim(line);
		if (line.empty() || line[0] == ';')
		{
			if (!rows.empty() && !finishLevel())
				return false;
			continue;
		}
		if (IsLevelHeader(line))
		{
			if (!finishLevel())
				return false;
			const size_t separator = line.find(':');
			name = separator == std::string::npos ? Trim(line.substr(5)) : Trim(line.substr(separator + 1));
			if (name.empty())
				name = "Level " + std::to_string(levelNumber);
			continue;
		}
		if (!IsMapRow(line))
		{
			error = "Unexpected line in level file: " + line;
			return false;
		}
		rows.push_back(line);
	}

	if (!finishLevel())
		return false;
	if (levels.empty())
	{
		error = "The level file does not contain any levels.";
		return false;
	}
	return true;
}

bool LoadLevel(int index)
{
	if (index < 0 || index >= static_cast<int>(g_levels.size()))
		return false;
	const LevelData& level = g_levels[index];
	g_game.currentLevel = index;
	std::memcpy(g_game.board, level.board, sizeof(g_game.board));
	std::memcpy(g_game.boxes, level.boxes, sizeof(g_game.boxes));
	g_game.playerX = level.playerX;
	g_game.playerY = level.playerY;
	g_game.score = level.initialScore;
	g_game.totalGoals = level.goals;
	g_game.moveCount = 0;
	g_game.pushCount = 0;
	g_game.levelElapsedTime = 0.0;
	g_game.levelCleared = g_game.score == g_game.totalGoals;
	g_game.undoStack.clear();
	g_status = g_game.levelCleared ? "Level cleared! Press N for the next level." : "Playing. Push every box onto a goal.";
	g_hint = "Arrows/WASD: move   R: reset   Z/Backspace: undo   N/P: level   Esc: quit";
	return true;
}

bool IsInsideBoard(int x, int y)
{
	return x >= 0 && x < g_levels[g_game.currentLevel].cols && y >= 0 && y < g_levels[g_game.currentLevel].rows;
}

bool IsBlocked(int x, int y)
{
	return !IsInsideBoard(x, y) || g_game.board[y][x] == WALL;
}

bool HasCornerDeadlock()
{
	for (int row = 0; row < g_levels[g_game.currentLevel].rows; ++row)
	{
		for (int col = 0; col < g_levels[g_game.currentLevel].cols; ++col)
		{
			if (g_game.boxes[row][col] != BOX || g_game.board[row][col] == GOAL)
				continue;
			const bool up = IsBlocked(col, row - 1);
			const bool down = IsBlocked(col, row + 1);
			const bool left = IsBlocked(col - 1, row);
			const bool right = IsBlocked(col + 1, row);
			if ((up || down) && (left || right))
				return true;
		}
	}
	return false;
}

bool TryMove(int dx, int dy)
{
	if (g_game.levelCleared || (dx == 0 && dy == 0))
		return false;

	const int nextX = g_game.playerX + dx;
	const int nextY = g_game.playerY + dy;
	if (IsBlocked(nextX, nextY))
		return false;

	const bool pushesBox = g_game.boxes[nextY][nextX] == BOX;
	int boxToX = nextX;
	int boxToY = nextY;
	if (pushesBox)
	{
		boxToX += dx;
		boxToY += dy;
		if (IsBlocked(boxToX, boxToY) || g_game.boxes[boxToY][boxToX] == BOX)
			return false;
	}

	if (g_game.undoStack.size() == MAX_UNDO)
		g_game.undoStack.erase(g_game.undoStack.begin());
	MoveRecord record;
	record.playerX = g_game.playerX;
	record.playerY = g_game.playerY;
	record.score = g_game.score;
	record.movedBox = pushesBox;
	record.boxFromX = nextX;
	record.boxFromY = nextY;
	record.boxToX = boxToX;
	record.boxToY = boxToY;
	g_game.undoStack.push_back(record);

	if (pushesBox)
	{
		g_game.boxes[nextY][nextX] = EMPTY;
		g_game.boxes[boxToY][boxToX] = BOX;
		if (g_game.board[nextY][nextX] == GOAL)
			--g_game.score;
		if (g_game.board[boxToY][boxToX] == GOAL)
			++g_game.score;
		++g_game.pushCount;
	}
	g_game.playerX = nextX;
	g_game.playerY = nextY;
	++g_game.moveCount;
	g_game.levelCleared = g_game.score == g_game.totalGoals;
	if (g_game.levelCleared)
	{
		g_status = "Level cleared! Press N for the next level.";
		g_hint = "N: next level   P: previous level   R: replay   Esc: quit";
	}
	else if (pushesBox && HasCornerDeadlock())
	{
		g_status = "Corner deadlock detected. Undo or reset to recover.";
	}
	else
	{
		g_status = pushesBox ? "Box pushed." : "Moved.";
	}
	return true;
}

bool UndoMove()
{
	if (g_game.undoStack.empty())
		return false;
	const MoveRecord record = g_game.undoStack.back();
	g_game.undoStack.pop_back();
	g_game.playerX = record.playerX;
	g_game.playerY = record.playerY;
	g_game.score = record.score;
	--g_game.moveCount;
	if (record.movedBox)
	{
		g_game.boxes[record.boxToY][record.boxToX] = EMPTY;
		g_game.boxes[record.boxFromY][record.boxFromX] = BOX;
		--g_game.pushCount;
	}
	g_game.levelCleared = g_game.score == g_game.totalGoals;
	g_status = "Move undone.";
	return true;
}

void ResetCurrentLevel()
{
	const int resetCount = g_game.resetCount + 1;
	LoadLevel(g_game.currentLevel);
	g_game.resetCount = resetCount;
	g_status = "Level reset. Board, moves, and timer restored.";
}

void ProcessInput()
{
	if (Input.GetKeyDown(VK_ESCAPE))
	{
		PostQuitMessage(0);
		return;
	}
	if (Input.GetKeyDown('R'))
	{
		ResetCurrentLevel();
		return;
	}
	if (Input.GetKeyDown('Z') || Input.GetKeyDown(VK_BACK))
	{
		if (!UndoMove())
			g_status = "No move to undo.";
		return;
	}
	if (Input.GetKeyDown('N'))
	{
		if (g_game.currentLevel + 1 < static_cast<int>(g_levels.size()))
			LoadLevel(g_game.currentLevel + 1);
		else
			g_status = "Already at the last level.";
		return;
	}
	if (Input.GetKeyDown('P'))
	{
		if (g_game.currentLevel > 0)
			LoadLevel(g_game.currentLevel - 1);
		else
			g_status = "Already at the first level.";
		return;
	}

	int dx = 0;
	int dy = 0;
	if (Input.GetKeyDown(VK_LEFT) || Input.GetKeyDown('A'))
		dx = -1;
	else if (Input.GetKeyDown(VK_RIGHT) || Input.GetKeyDown('D'))
		dx = 1;
	else if (Input.GetKeyDown(VK_UP) || Input.GetKeyDown('W'))
		dy = -1;
	else if (Input.GetKeyDown(VK_DOWN) || Input.GetKeyDown('S'))
		dy = 1;
	if ((dx != 0 || dy != 0) && !TryMove(dx, dy))
		g_status = "Blocked.";
}

void DrawLevel()
{
	const LevelData& level = g_levels[g_game.currentLevel];
	for (int row = 0; row < level.rows; ++row)
	{
		for (int col = 0; col < level.cols; ++col)
		{
			char cell = '.';
			if (g_game.board[row][col] == WALL)
				cell = '#';
			else if (g_game.board[row][col] == GOAL)
				cell = '/';
			if (g_game.boxes[row][col] == BOX)
				cell = '$';
			if (g_game.playerX == col && g_game.playerY == row)
				cell = '@';
			PutCh(col + 2, row + 2, cell);
		}
	}
}

void FormatTime(double seconds, char* buffer, size_t bufferSize)
{
	if (seconds < 0.0)
		seconds = 0.0;
	const int minutes = static_cast<int>(seconds) / 60;
	sprintf_s(buffer, bufferSize, "%02d:%04.1fs", minutes, seconds - minutes * 60.0);
}

void DrawGameWorld()
{
	ClearBuffer();
	const LevelData& level = g_levels[g_game.currentLevel];
	DrawLevel();
	PutText(2, 0, "SOKOBAN - Framework v2");
	PutText(40, 3, "[ STAGE INFO ]");
	PutTextf(40, 4, " Stage : %d / %d (%s)", g_game.currentLevel + 1,
		static_cast<int>(g_levels.size()), level.name.c_str());
	PutTextf(40, 5, " File  : %.25s", g_sourceFile.c_str());
	PutText(40, 7, "[ PLAY STATS ]");
	PutTextf(40, 8, " Score : %d / %d   Resets : %d", g_game.score,
		g_game.totalGoals, g_game.resetCount);
	PutTextf(40, 9, " Moves : %5d   Pushes : %d", g_game.moveCount, g_game.pushCount);
	char timeBuffer[32];
	FormatTime(g_game.levelElapsedTime, timeBuffer, sizeof(timeBuffer));
	PutTextf(40, 10, " %s : %s", g_game.levelCleared ? "Clear" : "Time ", timeBuffer);
	PutText(40, 12, "[ CONTROLS ]");
	PutText(40, 13, " Arrows / WASD : Move");
	PutText(40, 14, " R             : Reset level");
	PutText(40, 15, " Z / Backspace: Undo move");
	PutText(40, 16, " N / P         : Next / previous");
	PutText(40, 17, " Esc           : Quit");
	PutTextf(2, 22, "[%s]", g_status.c_str());
	PutTextf(2, 23, "%s", g_hint.c_str());
	DrawBuffer();
}

bool RunVerification(const std::vector<LevelData>& levels)
{
	std::printf("Verifying %d levels...\n", static_cast<int>(levels.size()));
	for (int index = 0; index < static_cast<int>(levels.size()); ++index)
	{
		LoadLevel(index);
		const int startX = g_game.playerX;
		const int startY = g_game.playerY;
		const int startScore = g_game.score;
		bool moved = false;
		const int directions[][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
		for (const auto& direction : directions)
		{
			if (TryMove(direction[0], direction[1]))
			{
				moved = true;
				break;
			}
		}
		if (!moved || !UndoMove() || g_game.playerX != startX || g_game.playerY != startY || g_game.score != startScore)
		{
			std::printf("FAIL: %s move/undo check\n", levels[index].name.c_str());
			return false;
		}
		ResetCurrentLevel();
		if (g_game.playerX != levels[index].playerX || g_game.playerY != levels[index].playerY ||
			std::memcmp(g_game.board, levels[index].board, sizeof(g_game.board)) != 0 ||
			std::memcmp(g_game.boxes, levels[index].boxes, sizeof(g_game.boxes)) != 0)
		{
			std::printf("FAIL: %s reset check\n", levels[index].name.c_str());
			return false;
		}
		std::printf("PASS: %s move, undo, and reset\n", levels[index].name.c_str());
	}
	return true;
}

void PrintUsage(const char* executable)
{
	std::printf("Usage: %s [levels.txt]\n", executable);
	std::printf("       %s -l <level-index> [levels.txt]\n", executable);
	std::printf("       %s verify [levels.txt]\n", executable);
}
}

int main(int argc, char* argv[])
{
	std::string levelFile = DEFAULT_LEVEL_FILE;
	int initialLevel = 0;
	bool verify = false;
	if (argc > 1 && (std::strcmp(argv[1], "verify") == 0 || std::strcmp(argv[1], "--verify") == 0))
	{
		verify = true;
		if (argc > 2)
			levelFile = argv[2];
	}
	else if (argc > 1 && (std::strcmp(argv[1], "-l") == 0 || std::strcmp(argv[1], "--level") == 0))
	{
		if (argc < 3)
		{
			PrintUsage(argv[0]);
			return 2;
		}
		char* end = nullptr;
		const long requestedLevel = std::strtol(argv[2], &end, 10);
		if (end == argv[2] || *end != '\0' || requestedLevel < 0)
		{
			std::fprintf(stderr, "Invalid level index: %s\n", argv[2]);
			return 2;
		}
		initialLevel = static_cast<int>(requestedLevel);
		if (argc > 3)
			levelFile = argv[3];
	}
	else if (argc > 1)
	{
		levelFile = argv[1];
	}

	std::string error;
	if (!LoadLevels(levelFile, g_levels, error))
	{
		std::fprintf(stderr, "%s\n", error.c_str());
		return 1;
	}
	g_sourceFile = levelFile;
	if (verify)
		return RunVerification(g_levels) ? 0 : 1;
	if (!LoadLevel(initialLevel))
	{
		std::fprintf(stderr, "Level index %d is out of range (0-%d).\n", initialLevel,
			static_cast<int>(g_levels.size()) - 1);
		return 2;
	}

	g_hwndConsole = GetConsoleWindow();
	g_hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	ShowCursor(false);
	MSG message = {};
	auto previousTime = std::chrono::steady_clock::now();
	while (true)
	{
		while (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE))
		{
			if (message.message == WM_QUIT)
				return 0;
			TranslateMessage(&message);
			DispatchMessage(&message);
		}
		const auto currentTime = std::chrono::steady_clock::now();
		const double elapsedTime = std::chrono::duration<double>(currentTime - previousTime).count();
		previousTime = currentTime;
		Input.Update(elapsedTime);
		ProcessInput();
		if (!g_game.levelCleared)
			g_game.levelElapsedTime += elapsedTime;
		DrawGameWorld();
		Sleep(10);
	}
}