// windows.h must come BEFORE the project headers: they contain "using namespace std",
// and std::byte would clash with the Windows "byte" type.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#include "GuiView.h"
#include "../Supermarket/Supermarket.h"
#include "../Models/Counter.h"
#include "../Models/Customer.h"
#include "../Models/Product.h"
#include "../Models/Transaction.h"
using namespace std;

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// Arcade pixel theme: everything (text included) is drawn from small squares.
// Text uses our own 5x7 pixel font below, so no font file is needed.
namespace
{
	// ---------------- window size and layout (pixels) ----------------
	const int WINDOW_W = 1300, WINDOW_H = 790;
	const int HEADER_H = 96;
	const int LEFT_X = 10, LEFT_END = 862;              // counters + queues area
	const int COUNTERS_TOP = 106, COUNTERS_BOTTOM = 652;
	const int LEGEND_TOP = 662, LEGEND_BOTTOM = 780;
	const int RIGHT_X = 878, RIGHT_END = 1290;           // right column
	const int CONTROLS_TOP = 106, CONTROLS_BOTTOM = 200;
	const int INVENTORY_TOP = 210, INVENTORY_BOTTOM = 476;
	const int HISTORY_TOP = 486, HISTORY_BOTTOM = 780;
	const int COUNTER_BOX_W = 270;
	const int QUEUE_X = 290, CUSTOMER_W = 70, CUSTOMER_GAP = 6;
	const int TEXT = 2;                // normal text scale: one font pixel = 2x2 screen pixels
	const int LINE_H = 7 * TEXT;       // height of one line of normal text

	// ---------------- arcade colors ----------------
	const COLORREF COLOR_BG = RGB(26, 26, 30);
	const COLORREF COLOR_PANEL = RGB(14, 14, 20);
	const COLORREF COLOR_WHITE = RGB(240, 240, 240);
	const COLORREF COLOR_DARK = RGB(20, 16, 28);         // text on bright boxes
	const COLORREF COLOR_DIM = RGB(95, 95, 110);
	const COLORREF COLOR_YELLOW = RGB(255, 220, 0);
	const COLORREF COLOR_ORANGE = RGB(255, 130, 0);
	const COLORREF COLOR_MAGENTA = RGB(230, 0, 230);
	const COLORREF COLOR_PURPLE = RGB(140, 60, 255);
	const COLORREF COLOR_CYAN = RGB(0, 210, 255);
	const COLORREF COLOR_GREEN = RGB(60, 230, 90);
	const COLORREF COLOR_RED = RGB(255, 50, 60);

	const COLORREF COLOR_FREE = COLOR_GREEN;
	const COLORREF COLOR_BUSY = COLOR_ORANGE;
	const COLORREF COLOR_BREAK = COLOR_PURPLE;
	const COLORREF COLOR_NOT_OPEN = COLOR_DIM;
	const COLORREF COLOR_REGULAR = COLOR_CYAN;
	const COLORREF COLOR_EXPRESS = RGB(255, 70, 200);
	const COLORREF COLOR_ESCALATED_BORDER = COLOR_YELLOW;
	const COLORREF COLOR_STOCK_OK = COLOR_GREEN;
	const COLORREF COLOR_STOCK_LOW = COLOR_YELLOW;
	const COLORREF COLOR_STOCK_ZERO = COLOR_RED;

	// title colors, one per font row: magenta at the top -> yellow at the bottom
	const COLORREF TITLE_GRADIENT[7] = {
		RGB(255, 0, 220), RGB(255, 30, 170), RGB(255, 70, 120), RGB(255, 110, 60),
		RGB(255, 150, 20), RGB(255, 195, 0), RGB(255, 235, 60) };

	// ---------------- 5x7 pixel font ----------------
	// Each glyph is 7 rows; in each row bit 4 (0x10) is the leftmost pixel.
	struct Glyph
	{
		char ch;
		unsigned char rows[7];
	};

	const char ARROW = '\x01';   // the yellow "play" triangle used before panel titles

	const Glyph FONT[] = {
		{'A', {0x0E,0x11,0x11,0x11,0x1F,0x11,0x11}}, {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
		{'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}}, {'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
		{'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}}, {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
		{'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}}, {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
		{'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}}, {'J', {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}},
		{'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11}}, {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
		{'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}}, {'N', {0x11,0x11,0x19,0x15,0x13,0x11,0x11}},
		{'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
		{'Q', {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}}, {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
		{'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}}, {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
		{'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
		{'W', {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}}, {'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
		{'Y', {0x11,0x11,0x11,0x0A,0x04,0x04,0x04}}, {'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}},
		{'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}}, {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
		{'2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}}, {'3', {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}},
		{'4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}}, {'5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
		{'6', {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}}, {'7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
		{'8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}}, {'9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
		{'.', {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}}, {',', {0x00,0x00,0x00,0x00,0x0C,0x04,0x08}},
		{':', {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}}, {'-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
		{'+', {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}}, {'=', {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}},
		{'#', {0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A}}, {'$', {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}},
		{'(', {0x02,0x04,0x08,0x08,0x08,0x04,0x02}}, {')', {0x08,0x04,0x02,0x02,0x02,0x04,0x08}},
		{'<', {0x02,0x04,0x08,0x10,0x08,0x04,0x02}}, {'>', {0x08,0x04,0x02,0x01,0x02,0x04,0x08}},
		{'/', {0x00,0x01,0x02,0x04,0x08,0x10,0x00}}, {'!', {0x04,0x04,0x04,0x04,0x04,0x00,0x04}},
		{'?', {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}}, {'*', {0x00,0x04,0x15,0x0E,0x15,0x04,0x00}},
		{ARROW, {0x08,0x0C,0x0E,0x0F,0x0E,0x0C,0x08}},
	};
	const int GLYPH_COUNT = sizeof(FONT) / sizeof(FONT[0]);

	// ---------------- pixel sprites ('1' = main color, '2' = second color, '.' = empty) ----------------
	const int MONSTER_ROWS = 6;
	const char* MONSTER_FRAMES[2][MONSTER_ROWS] = {
		{ "...11...", ".111111.", "11211211", "11111111", ".1.11.1.", "1......1" },
		{ "...11...", ".111111.", "11211211", "11111111", "..1..1..", ".1.11.1." } };

	const int HEART_ROWS = 6;
	const char* HEART_FULL[HEART_ROWS] = { ".11.11.", "1111111", "1111111", ".11111.", "..111..", "...1..." };
	const char* HEART_EMPTY[HEART_ROWS] = { ".11.11.", "1..1..1", "1.....1", ".1...1.", "..1.1..", "...1..." };

	// background "stars" (fixed positions, they twinkle as the steps go by)
	struct Star
	{
		int x, y, colorIndex;
	};
	const int STAR_COUNT = 45;
	const COLORREF STAR_COLORS[5] = { COLOR_MAGENTA, COLOR_ORANGE, COLOR_YELLOW, COLOR_WHITE, COLOR_PURPLE };

	// ---------------- buttons, timer and speeds ----------------
	const int ID_STEP = 1, ID_PLAY = 2, ID_SLOWER = 3, ID_FASTER = 4;
	const int ID_TIMER = 10;
	const int SPEED_COUNT = 5;
	const int SPEED_MS[SPEED_COUNT] = { 1000, 600, 300, 150, 60 };  // delay between two steps in Play

	// ---------------- GUI state (only display state; the simulation state is in the engine) ----------------
	// No global variables: run() creates ONE GuiState as a local variable and gives the window
	// a pointer to it (CreateWindowExA's last argument). windowProc reads it back from the window.
	struct GuiState
	{
		Supermarket* sm = nullptr;
		bool playing = false;
		int speedIndex = 1;
		int stepsDone = 0;
		HWND stepButton = nullptr, playButton = nullptr;
		Star stars[STAR_COUNT];
	};

	// ================= basic pixel drawing =================

	void fillRect(HDC dc, int x, int y, int w, int h, COLORREF color)
	{
		HBRUSH brush = CreateSolidBrush(color);
		RECT r = { x, y, x + w, y + h };
		FillRect(dc, &r, brush);
		DeleteObject(brush);
	}

	// A box with "pixel" corners (the corner squares are left out) and a border of thickness b.
	void pixelBox(HDC dc, int x, int y, int w, int h, COLORREF fill, COLORREF border, int b)
	{
		fillRect(dc, x + b, y, w - 2 * b, h, border);
		fillRect(dc, x, y + b, w, h - 2 * b, border);
		fillRect(dc, x + 2 * b, y + b, w - 4 * b, h - 2 * b, fill);
		fillRect(dc, x + b, y + 2 * b, w - 2 * b, h - 4 * b, fill);
	}

	const unsigned char* findGlyph(char c)
	{
		if (c >= 'a' && c <= 'z')
			c = c - 'a' + 'A';   // the font is upper case only, like old arcade screens
		for (int i = 0; i < GLYPH_COUNT; i++)
			if (FONT[i].ch == c)
				return FONT[i].rows;
		return nullptr;          // space or unknown character -> nothing drawn
	}

	// Draws one row of a glyph. Lit pixels next to each other are joined into one rectangle (faster).
	void drawGlyphRow(HDC dc, HBRUSH brush, int x, int y, unsigned char bits, int scale)
	{
		int col = 0;
		while (col < 5)
		{
			if (bits & (0x10 >> col))
			{
				int start = col;
				while (col < 5 && (bits & (0x10 >> col)))
					col++;
				RECT r = { x + start * scale, y, x + col * scale, y + scale };
				FillRect(dc, &r, brush);
			}
			else
				col++;
		}
	}

	int textWidth(const string& s, int scale)
	{
		if (s.empty())
			return 0;
		return (int)s.length() * 6 * scale - scale;   // 5 pixels + 1 pixel gap per character
	}

	void drawPixelText(HDC dc, int x, int y, const string& s, int scale, COLORREF color)
	{
		HBRUSH brush = CreateSolidBrush(color);
		for (int i = 0; i < (int)s.length(); i++)
		{
			const unsigned char* g = findGlyph(s[i]);
			if (g == nullptr)
				continue;
			for (int row = 0; row < 7; row++)
				drawGlyphRow(dc, brush, x + i * 6 * scale, y + row * scale, g[row], scale);
		}
		DeleteObject(brush);
	}

	// Same as drawPixelText, but every font row has its own color (used for the big title).
	void drawGradientText(HDC dc, int x, int y, const string& s, int scale)
	{
		for (int row = 0; row < 7; row++)
		{
			HBRUSH brush = CreateSolidBrush(TITLE_GRADIENT[row]);
			for (int i = 0; i < (int)s.length(); i++)
			{
				const unsigned char* g = findGlyph(s[i]);
				if (g != nullptr)
					drawGlyphRow(dc, brush, x + i * 6 * scale, y + row * scale, g[row], scale);
			}
			DeleteObject(brush);
		}
	}

	void drawSprite(HDC dc, int x, int y, const char* rows[], int rowCount, int scale, COLORREF c1, COLORREF c2)
	{
		for (int r = 0; r < rowCount; r++)
			for (int c = 0; rows[r][c] != '\0'; c++)
			{
				if (rows[r][c] == '1')
					fillRect(dc, x + c * scale, y + r * scale, scale, scale, c1);
				else if (rows[r][c] == '2')
					fillRect(dc, x + c * scale, y + r * scale, scale, scale, c2);
			}
	}

	// "21" -> "0021" (arcade score style)
	string zeroPad(long long value, int digits)
	{
		string s = to_string(value);
		while ((int)s.length() < digits)
			s = "0" + s;
		return s;
	}

	// Dark panel with a neon border and a yellow ">" title.
	void drawPanel(HDC dc, int x, int y, int w, int h, const string& title, COLORREF border)
	{
		pixelBox(dc, x, y, w, h, COLOR_PANEL, border, 3);
		if (!title.empty())
		{
			drawPixelText(dc, x + 12, y + 12, string(1, ARROW), TEXT, COLOR_YELLOW);
			drawPixelText(dc, x + 12 + 2 * 6 * TEXT, y + 12, title, TEXT, COLOR_YELLOW);
		}
	}

	// ================= simulation pieces =================

	COLORREF counterColor(Counter* ctr)
	{
		switch (ctr->getStatus())
		{
		case CounterStatus::FREE: return COLOR_FREE;
		case CounterStatus::BUSY: return COLOR_BUSY;
		case CounterStatus::ON_BREAK: return COLOR_BREAK;
		default: return COLOR_NOT_OPEN;
		}
	}

	string counterStatusText(Counter* ctr)
	{
		switch (ctr->getStatus())
		{
		case CounterStatus::FREE: return "FREE";
		case CounterStatus::BUSY:
			return "#" + to_string(ctr->getCurrentCustomer()->getId())
				+ " UNTIL T=" + to_string(ctr->getBusyUntil());
		case CounterStatus::ON_BREAK: return "BREAK TILL T=" + to_string(ctr->getBreakEndTime());
		default: return "OPENS AT T=" + to_string(ctr->getOpenTime());
		}
	}

	// One customer: color = type (Regular cyan / Express pink), yellow border = escalated Regular.
	void drawCustomer(HDC dc, int x, int y, int h, Customer* c)
	{
		COLORREF fill = COLOR_REGULAR;
		if (c->getType() == CustomerType::EXPRESS)
			fill = COLOR_EXPRESS;

		if (c->isEscalated())
			pixelBox(dc, x, y, CUSTOMER_W, h, fill, COLOR_ESCALATED_BORDER, 3);
		else
			pixelBox(dc, x, y, CUSTOMER_W, h, fill, fill, 2);

		drawPixelText(dc, x + 7, y + 6, "#" + to_string(c->getId()), TEXT, COLOR_DARK);
		if (h >= 40)
		{
			int items = c->getRequestedItems();
			string itemText = to_string(items);
			if (items < 100)
				itemText += " IT";   // longer numbers would not fit
			drawPixelText(dc, x + 7, y + h - LINE_H - 6, itemText, TEXT, COLOR_DARK);
		}
	}

	// Draws a list of customers (already in service order) from x = QUEUE_X to the right.
	void drawCustomerRow(HDC dc, int y, int h, Customer** arr, int n)
	{
		int maxBoxes = (LEFT_END - QUEUE_X) / (CUSTOMER_W + CUSTOMER_GAP);
		int shown = n;
		if (n > maxBoxes)
			shown = maxBoxes - 1;   // keep the last slot for "+k"

		int x = QUEUE_X;
		for (int i = 0; i < shown; i++)
		{
			drawCustomer(dc, x, y, h, arr[i]);
			x += CUSTOMER_W + CUSTOMER_GAP;
		}
		if (shown < n)
			drawPixelText(dc, x + 6, y + h / 2 - LINE_H / 2, "+" + to_string(n - shown), TEXT, COLOR_WHITE);
		if (n == 0)
			drawPixelText(dc, x, y + h / 2 - LINE_H / 2, "- EMPTY -", TEXT, COLOR_DIM);
	}

	void drawQueueRow(HDC dc, int y, int h, const LinkedQueue<Customer*>& q)
	{
		int n = q.getCount();
		Customer** arr = new Customer*[n > 0 ? n : 1];
		q.toArray(arr);
		drawCustomerRow(dc, y, h, arr, n);
		delete[] arr;
	}

	// ================= the screen parts =================

	void drawStars(HDC dc, const GuiState& g)
	{
		for (int i = 0; i < STAR_COUNT; i++)
		{
			if ((i + g.stepsDone) % 6 == 0)
				continue;   // twinkle: each star is hidden on some steps
			COLORREF c = STAR_COLORS[g.stars[i].colorIndex];
			if (i % 4 == 0)
			{
				// a small "+" sparkle
				fillRect(dc, g.stars[i].x - 5, g.stars[i].y, 15, 5, c);
				fillRect(dc, g.stars[i].x, g.stars[i].y - 5, 5, 15, c);
			}
			else
				fillRect(dc, g.stars[i].x, g.stars[i].y, 5, 5, c);
		}
	}

	// Draws "LABEL value" and returns the x where the next pair can start.
	int drawPair(HDC dc, int x, int y, const string& label, const string& value)
	{
		drawPixelText(dc, x, y, label, TEXT, COLOR_WHITE);
		x += textWidth(label + " ", TEXT);
		drawPixelText(dc, x, y, value, TEXT, COLOR_YELLOW);
		return x + textWidth(value + "   ", TEXT);
	}

	void drawHeader(HDC dc, const GuiState& g)
	{
		// "1 UP" style scores in the two top corners
		drawPixelText(dc, 16, 10, "TIME", TEXT, COLOR_YELLOW);
		string time = "----";
		if (g.stepsDone > 0)
			time = zeroPad(g.sm->getLastStepTime(), 4);
		drawPixelText(dc, 16 + textWidth("TIME ", TEXT), 10, time, TEXT, COLOR_MAGENTA);

		const Statistics& st = g.sm->getStatistics();
		string cash = zeroPad(st.revenue, 6);
		int cashX = WINDOW_W - 16 - textWidth("CASH " + cash, TEXT);
		drawPixelText(dc, cashX, 10, "CASH", TEXT, COLOR_YELLOW);
		drawPixelText(dc, cashX + textWidth("CASH ", TEXT), 10, cash, TEXT, COLOR_MAGENTA);

		// big title with two offset shadows, between two little monsters
		const string title = "SUPERMARKET RUSH";
		const int titleScale = 4;
		int titleW = textWidth(title, titleScale);
		int titleX = (WINDOW_W - titleW) / 2, titleY = 22;
		drawPixelText(dc, titleX + 4, titleY + 4, title, titleScale, COLOR_YELLOW);
		drawPixelText(dc, titleX + 2, titleY + 2, title, titleScale, COLOR_PURPLE);
		drawGradientText(dc, titleX, titleY, title, titleScale);

		int frame = g.stepsDone % 2;   // the monsters move their legs every step
		drawSprite(dc, titleX - 70, titleY - 2, MONSTER_FRAMES[frame], MONSTER_ROWS, 5, COLOR_PURPLE, COLOR_YELLOW);
		drawSprite(dc, titleX + titleW + 30, titleY - 2, MONSTER_FRAMES[1 - frame], MONSTER_ROWS, 5, COLOR_ORANGE, COLOR_MAGENTA);

		// stats strip
		int regularWaiting = g.sm->getWaitingForCounter().getCount();
		int inService = 0;
		for (int i = 0; i < g.sm->getCounterCount(); i++)
		{
			regularWaiting += g.sm->getCounter(i)->getQueue().getCount();
			if (g.sm->getCounter(i)->getStatus() == CounterStatus::BUSY)
				inService++;
		}
		int x = 16, y = 72;
		x = drawPair(dc, x, y, "WAIT R", to_string(regularWaiting));
		x = drawPair(dc, x, y, "E", to_string(g.sm->getExpressQueue().getCount()));
		x = drawPair(dc, x, y, "SERVING", to_string(inService));
		x = drawPair(dc, x, y, "DONE", to_string(st.served));
		drawPair(dc, x, y, "TX", to_string(g.sm->getHistory().getCount()));

		// game message on the right
		string message;
		COLORREF color = COLOR_YELLOW;
		if (g.sm->isFinished())
		{
			message = "STAGE CLEAR! CLOSE TO SAVE";
			color = COLOR_GREEN;
		}
		else if (g.stepsDone == 0)
			message = "PRESS PLAY TO START";
		else if (g.playing)
			message = "PLAYING...";
		else
			message = "PAUSED";
		drawPixelText(dc, WINDOW_W - 16 - textWidth(message, TEXT), y, message, TEXT, color);
	}

	void drawControls(HDC dc, const GuiState& g)
	{
		// the 4 buttons are child windows drawn in drawButton(); this panel is under them
		drawPanel(dc, RIGHT_X, CONTROLS_TOP, RIGHT_END - RIGHT_X, CONTROLS_BOTTOM - CONTROLS_TOP, "", COLOR_CYAN);

		// speed shown as hearts: more hearts = faster
		int y = CONTROLS_TOP + 58;
		drawPixelText(dc, RIGHT_X + 14, y + 2, "SPEED", TEXT, COLOR_WHITE);
		for (int i = 0; i < SPEED_COUNT; i++)
		{
			int hx = RIGHT_X + 92 + i * 28;
			if (i <= g.speedIndex)
				drawSprite(dc, hx, y, HEART_FULL, HEART_ROWS, 3, COLOR_YELLOW, COLOR_YELLOW);
			else
				drawSprite(dc, hx, y, HEART_EMPTY, HEART_ROWS, 3, COLOR_YELLOW, COLOR_YELLOW);
		}
		drawPixelText(dc, RIGHT_X + 240, y + 2, to_string(SPEED_MS[g.speedIndex]) + " MS/STEP", TEXT, COLOR_DIM);
	}

	void drawCounters(HDC dc, const GuiState& g)
	{
		int rows = g.sm->getCounterCount() + 1;          // + Express queue row
		bool hasWaiting = !g.sm->getWaitingForCounter().isEmpty();
		if (hasWaiting)
			rows++;
		int rowH = (COUNTERS_BOTTOM - COUNTERS_TOP) / rows;
		if (rowH > 66)
			rowH = 66;
		int boxH = rowH - 8;
		int y = COUNTERS_TOP;

		for (int i = 0; i < g.sm->getCounterCount(); i++)
		{
			Counter* ctr = g.sm->getCounter(i);
			COLORREF color = counterColor(ctr);
			pixelBox(dc, LEFT_X, y, COUNTER_BOX_W, boxH, color, color, 3);
			string name = "C" + to_string(ctr->getId());
			if (ctr->getType() == CounterType::EXPRESS)
				name += " EXPRESS";
			else
				name += " STANDARD";
			drawPixelText(dc, LEFT_X + 10, y + 7, name, TEXT, COLOR_DARK);
			if (boxH >= 40)
				drawPixelText(dc, LEFT_X + 10, y + boxH - LINE_H - 7, counterStatusText(ctr), TEXT, COLOR_DARK);
			drawQueueRow(dc, y, boxH, ctr->getQueue());
			y += rowH;
		}

		// Express queue (store-wide), in priority order
		pixelBox(dc, LEFT_X, y, COUNTER_BOX_W, boxH, COLOR_PANEL, COLOR_EXPRESS, 3);
		drawPixelText(dc, LEFT_X + 10, y + 7, "EXPRESS QUEUE", TEXT, COLOR_EXPRESS);
		if (boxH >= 40)
			drawPixelText(dc, LEFT_X + 10, y + boxH - LINE_H - 7, "PRIORITY >>>", TEXT, COLOR_WHITE);
		const PriQueue<Customer*>& express = g.sm->getExpressQueue();
		int n = express.getCount();
		Customer** arr = new Customer*[n > 0 ? n : 1];
		express.toArray(arr);
		drawCustomerRow(dc, y, boxH, arr, n);
		delete[] arr;
		y += rowH;

		// Regular customers who arrived while no counter was open
		if (hasWaiting)
		{
			pixelBox(dc, LEFT_X, y, COUNTER_BOX_W, boxH, COLOR_PANEL, COLOR_CYAN, 3);
			drawPixelText(dc, LEFT_X + 10, y + 7, "NO COUNTER YET", TEXT, COLOR_CYAN);
			drawQueueRow(dc, y, boxH, g.sm->getWaitingForCounter());
		}
	}

	void drawInventory(HDC dc, const GuiState& g)
	{
		drawPanel(dc, RIGHT_X, INVENTORY_TOP, RIGHT_END - RIGHT_X, INVENTORY_BOTTOM - INVENTORY_TOP, "INVENTORY", COLOR_PURPLE);

		BSTree<Product*>& catalogue = g.sm->getCatalogue();
		int n = catalogue.getCount();
		Product** products = new Product*[n > 0 ? n : 1];
		catalogue.toArray(products);   // sorted by product ID

		int maxStock = 1;
		for (int i = 0; i < n; i++)
			if (products[i]->getStock() > maxStock)
				maxStock = products[i]->getStock();

		const int rowH = 21;
		const int segW = 8, segGap = 2;                       // health-bar style segments
		const int barX = RIGHT_X + 210, barMaxW = RIGHT_END - barX - 14;
		const int maxSegments = barMaxW / (segW + segGap);
		int maxRows = (INVENTORY_BOTTOM - INVENTORY_TOP - 44) / rowH;
		int y = INVENTORY_TOP + 38;
		for (int i = 0; i < n && i < maxRows; i++)
		{
			if (i == maxRows - 1 && n > maxRows)
			{
				drawPixelText(dc, RIGHT_X + 14, y, "+" + to_string(n - i) + " MORE", TEXT, COLOR_DIM);
				break;
			}
			Product* p = products[i];
			int stock = p->getStock();
			string name = p->getName();
			if (name.length() > 8)
				name = name.substr(0, 8);

			COLORREF color = COLOR_STOCK_OK;
			if (stock == 0)
				color = COLOR_STOCK_ZERO;
			else if (stock <= LOW_STOCK_LIMIT)
				color = COLOR_STOCK_LOW;

			drawPixelText(dc, RIGHT_X + 14, y, to_string(p->getId()) + " " + name, TEXT, COLOR_WHITE);
			drawPixelText(dc, RIGHT_X + 160, y, to_string(stock), TEXT, color);

			if (stock == 0)
				drawPixelText(dc, barX, y, "OUT!", TEXT, COLOR_STOCK_ZERO);
			else
			{
				int segments = stock * maxSegments / maxStock;
				if (segments < 1)
					segments = 1;
				for (int s = 0; s < segments; s++)
					fillRect(dc, barX + s * (segW + segGap), y, segW, LINE_H, color);
			}
			y += rowH;
		}
		delete[] products;
	}

	void drawHistory(HDC dc, const GuiState& g)
	{
		drawPanel(dc, RIGHT_X, HISTORY_TOP, RIGHT_END - RIGHT_X, HISTORY_BOTTOM - HISTORY_TOP, "TRANSACTIONS (NEWEST 1ST)", COLOR_MAGENTA);

		const LinkedStack<Transaction*>& history = g.sm->getHistory();
		int n = history.getCount();
		Transaction** arr = new Transaction*[n > 0 ? n : 1];
		history.toArray(arr);   // top of the stack first = most recent

		const int rowH = 21;
		int maxRows = (HISTORY_BOTTOM - HISTORY_TOP - 44) / rowH;
		int y = HISTORY_TOP + 38;
		if (n == 0)
			drawPixelText(dc, RIGHT_X + 14, y, "NO TRANSACTIONS YET", TEXT, COLOR_DIM);
		for (int i = 0; i < n && i < maxRows; i++)
		{
			Transaction* t = arr[i];
			string line = "T" + to_string(t->getNumber())
				+ " #" + to_string(t->getCustomer()->getId())
				+ " C" + to_string(t->getCounterId())
				+ " T=" + to_string(t->getFinishTime())
				+ " $" + to_string(t->getBillTotal());
			COLORREF color = COLOR_WHITE;
			if (i == 0)
				color = COLOR_YELLOW;   // the newest one stands out
			drawPixelText(dc, RIGHT_X + 14, y, line, TEXT, color);
			y += rowH;
		}
		delete[] arr;
	}

	// One legend entry; returns the x where the next entry can start.
	int drawLegendItem(HDC dc, int x, int y, COLORREF fill, COLORREF border, int borderWidth, const string& label)
	{
		pixelBox(dc, x, y - 2, 24, 18, fill, border, borderWidth);
		drawPixelText(dc, x + 32, y, label, TEXT, COLOR_WHITE);
		return x + 32 + textWidth(label + "   ", TEXT);
	}

	void drawLegend(HDC dc)
	{
		drawPanel(dc, LEFT_X, LEGEND_TOP, LEFT_END - LEFT_X, LEGEND_BOTTOM - LEGEND_TOP, "LEGEND", COLOR_ORANGE);

		int labelX = LEFT_X + 14, itemsX = LEFT_X + 150;
		int y1 = LEGEND_TOP + 40, y2 = LEGEND_TOP + 66, y3 = LEGEND_TOP + 92;
		int x;

		drawPixelText(dc, labelX, y1, "COUNTER", TEXT, COLOR_DIM);
		x = drawLegendItem(dc, itemsX, y1, COLOR_FREE, COLOR_FREE, 2, "FREE");
		x = drawLegendItem(dc, x, y1, COLOR_BUSY, COLOR_BUSY, 2, "BUSY");
		x = drawLegendItem(dc, x, y1, COLOR_BREAK, COLOR_BREAK, 2, "BREAK");
		drawLegendItem(dc, x, y1, COLOR_NOT_OPEN, COLOR_NOT_OPEN, 2, "NOT OPEN");

		drawPixelText(dc, labelX, y2, "CUSTOMER", TEXT, COLOR_DIM);
		x = drawLegendItem(dc, itemsX, y2, COLOR_REGULAR, COLOR_REGULAR, 2, "REGULAR");
		x = drawLegendItem(dc, x, y2, COLOR_EXPRESS, COLOR_EXPRESS, 2, "EXPRESS");
		x = drawLegendItem(dc, x, y2, COLOR_REGULAR, COLOR_ESCALATED_BORDER, 3, "ESCALATED");
		drawPixelText(dc, x, y2, "#ID / ITEMS", TEXT, COLOR_DIM);

		drawPixelText(dc, labelX, y3, "STOCK", TEXT, COLOR_DIM);
		x = drawLegendItem(dc, itemsX, y3, COLOR_STOCK_OK, COLOR_STOCK_OK, 2, "OK");
		x = drawLegendItem(dc, x, y3, COLOR_STOCK_LOW, COLOR_STOCK_LOW, 2, "LOW <=" + to_string(LOW_STOCK_LIMIT));
		drawLegendItem(dc, x, y3, COLOR_STOCK_ZERO, COLOR_STOCK_ZERO, 2, "OUT");
	}

	void drawAll(HDC dc, const GuiState& g)
	{
		drawStars(dc, g);
		drawHeader(dc, g);
		drawCounters(dc, g);
		drawLegend(dc);
		drawControls(dc, g);
		drawInventory(dc, g);
		drawHistory(dc, g);
	}

	// Our buttons are "owner drawn": Windows asks us to paint them (WM_DRAWITEM) so they match the theme.
	void drawButton(const DRAWITEMSTRUCT* d)
	{
		char text[32];
		GetWindowTextA(d->hwndItem, text, 32);
		int w = d->rcItem.right - d->rcItem.left;
		int h = d->rcItem.bottom - d->rcItem.top;

		COLORREF border = COLOR_CYAN;
		if (d->CtlID == ID_PLAY)
			border = COLOR_YELLOW;
		COLORREF fill = COLOR_PANEL;
		COLORREF textColor = COLOR_WHITE;
		if (d->itemState & ODS_DISABLED)
		{
			border = COLOR_DIM;
			textColor = COLOR_DIM;
		}
		else if (d->itemState & ODS_SELECTED)
		{
			fill = border;            // pressed: filled with the neon color
			textColor = COLOR_DARK;
		}

		fillRect(d->hDC, 0, 0, w, h, COLOR_PANEL);   // behind the pixel corners
		pixelBox(d->hDC, 0, 0, w, h, fill, border, 3);
		string s = text;
		drawPixelText(d->hDC, (w - textWidth(s, TEXT)) / 2, (h - LINE_H) / 2, s, TEXT, textColor);
	}

	// ================= controls =================

	void setPlaying(HWND hwnd, GuiState& g, bool on)
	{
		g.playing = on;
		if (g.playing)
		{
			SetTimer(hwnd, ID_TIMER, SPEED_MS[g.speedIndex], nullptr);
			SetWindowTextA(g.playButton, "PAUSE");
		}
		else
		{
			KillTimer(hwnd, ID_TIMER);
			SetWindowTextA(g.playButton, "PLAY");
		}
		InvalidateRect(g.playButton, nullptr, FALSE);
	}

	// Runs ONE engine step and redraws. This is the only place the GUI moves the simulation.
	void doStep(HWND hwnd, GuiState& g)
	{
		if (!g.sm->isFinished())
		{
			g.sm->step();
			g.stepsDone++;
		}
		if (g.sm->isFinished())
		{
			setPlaying(hwnd, g, false);
			EnableWindow(g.stepButton, FALSE);
			EnableWindow(g.playButton, FALSE);
		}
		InvalidateRect(hwnd, nullptr, FALSE);
	}

	HWND makeButton(HWND parent, const char* text, int x, int id)
	{
		return CreateWindowExA(0, "BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
			x, CONTROLS_TOP + 10, 92, 36, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(nullptr), nullptr);
	}

	// Fixed pseudo-random star positions (same every run), spread over the whole window.
	void makeStars(GuiState& g)
	{
		unsigned int seed = 205;
		for (int i = 0; i < STAR_COUNT; i++)
		{
			seed = seed * 1103515245u + 12345u;
			g.stars[i].x = (int)((seed >> 8) % WINDOW_W);
			seed = seed * 1103515245u + 12345u;
			g.stars[i].y = (int)((seed >> 8) % WINDOW_H);
			g.stars[i].colorIndex = i % 5;
		}
	}

	LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		// The first message keeps the GuiState pointer that run() passed to CreateWindowExA.
		if (msg == WM_NCCREATE)
		{
			CREATESTRUCTA* cs = (CREATESTRUCTA*)lParam;
			SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
		}
		GuiState* state = (GuiState*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
		if (state == nullptr)
			return DefWindowProcA(hwnd, msg, wParam, lParam);   // a few messages come before WM_NCCREATE
		GuiState& g = *state;

		switch (msg)
		{
		case WM_CREATE:
			g.stepButton = makeButton(hwnd, "STEP", RIGHT_X + 12, ID_STEP);
			g.playButton = makeButton(hwnd, "PLAY", RIGHT_X + 112, ID_PLAY);
			makeButton(hwnd, "SLOWER", RIGHT_X + 212, ID_SLOWER);
			makeButton(hwnd, "FASTER", RIGHT_X + 312, ID_FASTER);
			return 0;

		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
			case ID_STEP:
				setPlaying(hwnd, g, false);
				doStep(hwnd, g);
				break;
			case ID_PLAY:
				setPlaying(hwnd, g, !g.playing);
				break;
			case ID_SLOWER:
				if (g.speedIndex > 0)
					g.speedIndex--;
				break;
			case ID_FASTER:
				if (g.speedIndex < SPEED_COUNT - 1)
					g.speedIndex++;
				break;
			}
			if (g.playing)
				SetTimer(hwnd, ID_TIMER, SPEED_MS[g.speedIndex], nullptr);   // same id -> replaces the old delay
			InvalidateRect(hwnd, nullptr, FALSE);
			return 0;

		case WM_DRAWITEM:
			drawButton((const DRAWITEMSTRUCT*)lParam);
			return TRUE;

		case WM_TIMER:
			doStep(hwnd, g);
			return 0;

		case WM_ERASEBKGND:
			return 1;   // we paint the whole background ourselves (no flicker)

		case WM_PAINT:
		{
			// Draw into an off-screen bitmap first, then copy it to the window in one go (no flicker).
			PAINTSTRUCT ps;
			HDC dc = BeginPaint(hwnd, &ps);
			RECT rc;
			GetClientRect(hwnd, &rc);
			HDC memDC = CreateCompatibleDC(dc);
			HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
			HGDIOBJ oldBmp = SelectObject(memDC, bmp);
			fillRect(memDC, 0, 0, rc.right, rc.bottom, COLOR_BG);
			drawAll(memDC, g);
			BitBlt(dc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);
			SelectObject(memDC, oldBmp);
			DeleteObject(bmp);
			DeleteDC(memDC);
			EndPaint(hwnd, &ps);
			return 0;
		}

		case WM_DESTROY:
			KillTimer(hwnd, ID_TIMER);
			PostQuitMessage(0);
			return 0;
		}
		return DefWindowProcA(hwnd, msg, wParam, lParam);
	}
}

void GuiView::run(Supermarket& supermarket)
{
	GuiState g;              // all GUI state lives here (no global variables)
	g.sm = &supermarket;
	makeStars(g);
	HINSTANCE instance = GetModuleHandleA(nullptr);

	WNDCLASSEXA wc = {};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = windowProc;
	wc.hInstance = instance;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.lpszClassName = "SupermarketRushGUI";
	RegisterClassExA(&wc);

	// fixed-size window whose INSIDE (client area) is WINDOW_W x WINDOW_H
	DWORD style = (WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX) | WS_CLIPCHILDREN;
	RECT r = { 0, 0, WINDOW_W, WINDOW_H };
	AdjustWindowRect(&r, style, FALSE);
	HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "Supermarket Rush - Simulation", style,
		CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, instance, &g);
	if (hwnd == nullptr)
		return;   // main() still finishes the simulation and writes the output

	ShowWindow(hwnd, SW_SHOW);
	UpdateWindow(hwnd);

	MSG msg;
	while (GetMessageA(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}

	UnregisterClassA(wc.lpszClassName, instance);
}
