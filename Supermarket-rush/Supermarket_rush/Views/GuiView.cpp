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

namespace
{
	// ---------------- window size and layout (pixels) ----------------
	const int WINDOW_W = 1300, WINDOW_H = 780;
	const int HEADER_H = 64;
	const int LEFT_X = 10, LEFT_END = 860;          // counters + queues area
	const int COUNTERS_TOP = 72, COUNTERS_BOTTOM = 640;
	const int LEGEND_TOP = 652;
	const int RIGHT_X = 880, RIGHT_END = 1290;       // inventory + history panels
	const int INVENTORY_TOP = 72, INVENTORY_BOTTOM = 420;
	const int HISTORY_TOP = 432, HISTORY_BOTTOM = 770;
	const int COUNTER_BOX_W = 230;
	const int QUEUE_X = 250, CUSTOMER_W = 68, CUSTOMER_GAP = 4;

	// ---------------- colors ----------------
	const COLORREF COLOR_FREE = RGB(120, 200, 120);
	const COLORREF COLOR_BUSY = RGB(255, 190, 90);
	const COLORREF COLOR_BREAK = RGB(140, 170, 215);
	const COLORREF COLOR_NOT_OPEN = RGB(175, 175, 175);
	const COLORREF COLOR_REGULAR = RGB(170, 205, 255);
	const COLORREF COLOR_EXPRESS = RGB(255, 160, 160);
	const COLORREF COLOR_ESCALATED_BORDER = RGB(210, 30, 30);
	const COLORREF COLOR_STOCK_OK = RGB(90, 180, 90);
	const COLORREF COLOR_STOCK_LOW = RGB(250, 190, 40);
	const COLORREF COLOR_STOCK_ZERO = RGB(220, 60, 60);
	const COLORREF COLOR_PANEL = RGB(245, 245, 245);
	const COLORREF COLOR_LABEL = RGB(225, 215, 245);
	const COLORREF COLOR_BLACK = RGB(0, 0, 0);
	const COLORREF COLOR_GRAY = RGB(120, 120, 120);

	// ---------------- buttons, timer and speeds ----------------
	const int ID_STEP = 1, ID_PLAY = 2, ID_SLOWER = 3, ID_FASTER = 4;
	const int ID_TIMER = 10;
	const int SPEED_COUNT = 5;
	const int SPEED_MS[SPEED_COUNT] = { 1000, 600, 300, 150, 60 };  // delay between two steps in Play

	// ---------------- GUI state (only display state; the simulation state is in the engine) ----------------
	Supermarket* sm = nullptr;
	bool playing = false;
	int speedIndex = 1;
	int stepsDone = 0;
	HWND stepButton = nullptr, playButton = nullptr;
	HFONT normalFont = nullptr, boldFont = nullptr;

	// ================= small drawing helpers =================

	void drawBox(HDC dc, int x, int y, int w, int h, COLORREF fill, COLORREF border, int borderWidth)
	{
		HBRUSH brush = CreateSolidBrush(fill);
		HPEN pen = CreatePen(PS_SOLID, borderWidth, border);
		HGDIOBJ oldBrush = SelectObject(dc, brush);
		HGDIOBJ oldPen = SelectObject(dc, pen);
		Rectangle(dc, x, y, x + w, y + h);
		SelectObject(dc, oldBrush);
		SelectObject(dc, oldPen);
		DeleteObject(brush);
		DeleteObject(pen);
	}

	void drawText(HDC dc, int x, int y, const string& s, HFONT font, COLORREF color)
	{
		SelectObject(dc, font);
		SetTextColor(dc, color);
		TextOutA(dc, x, y, s.c_str(), (int)s.length());
	}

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
		case CounterStatus::FREE: return "free";
		case CounterStatus::BUSY:
			return "busy: #" + to_string(ctr->getCurrentCustomer()->getId())
				+ " until t=" + to_string(ctr->getBusyUntil());
		case CounterStatus::ON_BREAK: return "on break until t=" + to_string(ctr->getBreakEndTime());
		default: return "not open (opens t=" + to_string(ctr->getOpenTime()) + ")";
		}
	}

	// One customer: color = type (Regular blue / Express red), thick red border = escalated Regular.
	void drawCustomer(HDC dc, int x, int y, int h, Customer* c)
	{
		COLORREF fill = COLOR_REGULAR;
		if (c->getType() == CustomerType::EXPRESS)
			fill = COLOR_EXPRESS;

		if (c->isEscalated())
			drawBox(dc, x, y, CUSTOMER_W, h, fill, COLOR_ESCALATED_BORDER, 3);
		else
			drawBox(dc, x, y, CUSTOMER_W, h, fill, COLOR_BLACK, 1);

		drawText(dc, x + 5, y + 2, "#" + to_string(c->getId()), boldFont, COLOR_BLACK);
		if (h >= 34)
			drawText(dc, x + 5, y + h / 2, to_string(c->getRequestedItems()) + " items", normalFont, COLOR_BLACK);
	}

	// Draws a list of customers (already in service order) from x = QUEUE_X to the right.
	void drawCustomerRow(HDC dc, int y, int h, Customer** arr, int n)
	{
		int maxBoxes = (LEFT_END - QUEUE_X) / (CUSTOMER_W + CUSTOMER_GAP);
		int shown = n;
		if (n > maxBoxes)
			shown = maxBoxes - 1;   // keep the last slot for "+k more"

		int x = QUEUE_X;
		for (int i = 0; i < shown; i++)
		{
			drawCustomer(dc, x, y, h, arr[i]);
			x += CUSTOMER_W + CUSTOMER_GAP;
		}
		if (shown < n)
			drawText(dc, x + 4, y + h / 2 - 8, "+" + to_string(n - shown) + " more", boldFont, COLOR_BLACK);
		if (n == 0)
			drawText(dc, x, y + h / 2 - 8, "(empty)", normalFont, COLOR_GRAY);
	}

	void drawQueueRow(HDC dc, int y, int h, const LinkedQueue<Customer*>& q)
	{
		int n = q.getCount();
		Customer** arr = new Customer*[n > 0 ? n : 1];
		q.toArray(arr);
		drawCustomerRow(dc, y, h, arr, n);
		delete[] arr;
	}

	// ================= the panels =================

	void drawHeader(HDC dc)
	{
		drawBox(dc, 0, 0, WINDOW_W, HEADER_H, COLOR_PANEL, COLOR_PANEL, 1);

		string title = "Supermarket Rush    Timestep: ";
		if (stepsDone == 0)
			title += "-  (press Step or Play)";
		else
			title += to_string(sm->getLastStepTime());
		drawText(dc, 10, 6, title, boldFont, COLOR_BLACK);

		// stats strip
		int regularWaiting = sm->getWaitingForCounter().getCount();
		int inService = 0;
		for (int i = 0; i < sm->getCounterCount(); i++)
		{
			regularWaiting += sm->getCounter(i)->getQueue().getCount();
			if (sm->getCounter(i)->getStatus() == CounterStatus::BUSY)
				inService++;
		}
		const Statistics& st = sm->getStatistics();
		string strip = "Waiting: Regular " + to_string(regularWaiting)
			+ ", Express " + to_string(sm->getExpressQueue().getCount())
			+ "     In service: " + to_string(inService)
			+ "     Done: " + to_string(st.served)
			+ "     Revenue: " + to_string(st.revenue)
			+ "     Transactions: " + to_string(sm->getHistory().getCount());
		drawText(dc, 10, 34, strip, normalFont, COLOR_BLACK);

		// speed and finished message, under the buttons
		string speed = "Delay: " + to_string(SPEED_MS[speedIndex]) + " ms / step";
		if (sm->isFinished())
			speed = "FINISHED - close the window to write the output file";
		drawText(dc, 880, 40, speed, normalFont, COLOR_BLACK);
	}

	void drawCounters(HDC dc)
	{
		int rows = sm->getCounterCount() + 1;          // + Express queue row
		bool hasWaiting = !sm->getWaitingForCounter().isEmpty();
		if (hasWaiting)
			rows++;
		int rowH = (COUNTERS_BOTTOM - COUNTERS_TOP) / rows;
		if (rowH > 60)
			rowH = 60;
		int boxH = rowH - 6;
		int y = COUNTERS_TOP;

		for (int i = 0; i < sm->getCounterCount(); i++)
		{
			Counter* ctr = sm->getCounter(i);
			drawBox(dc, LEFT_X, y, COUNTER_BOX_W, boxH, counterColor(ctr), COLOR_BLACK, 1);
			string name = "Counter " + to_string(ctr->getId());
			if (ctr->getType() == CounterType::EXPRESS)
				name += "  (Express)";
			else
				name += "  (Standard)";
			drawText(dc, LEFT_X + 6, y + 2, name, boldFont, COLOR_BLACK);
			if (boxH >= 34)
				drawText(dc, LEFT_X + 6, y + boxH / 2, counterStatusText(ctr), normalFont, COLOR_BLACK);
			drawQueueRow(dc, y, boxH, ctr->getQueue());
			y += rowH;
		}

		// Express queue (store-wide), in priority order
		drawBox(dc, LEFT_X, y, COUNTER_BOX_W, boxH, COLOR_LABEL, COLOR_BLACK, 1);
		drawText(dc, LEFT_X + 6, y + 2, "EXPRESS QUEUE", boldFont, COLOR_BLACK);
		if (boxH >= 34)
			drawText(dc, LEFT_X + 6, y + boxH / 2, "priority order ->", normalFont, COLOR_BLACK);
		const PriQueue<Customer*>& express = sm->getExpressQueue();
		int n = express.getCount();
		Customer** arr = new Customer*[n > 0 ? n : 1];
		express.toArray(arr);
		drawCustomerRow(dc, y, boxH, arr, n);
		delete[] arr;
		y += rowH;

		// Regular customers who arrived while no counter was open
		if (hasWaiting)
		{
			drawBox(dc, LEFT_X, y, COUNTER_BOX_W, boxH, COLOR_LABEL, COLOR_BLACK, 1);
			drawText(dc, LEFT_X + 6, y + 2, "NO COUNTER OPEN YET", boldFont, COLOR_BLACK);
			drawQueueRow(dc, y, boxH, sm->getWaitingForCounter());
		}
	}

	void drawInventory(HDC dc)
	{
		drawBox(dc, RIGHT_X, INVENTORY_TOP, RIGHT_END - RIGHT_X, INVENTORY_BOTTOM - INVENTORY_TOP, COLOR_PANEL, COLOR_GRAY, 1);
		drawText(dc, RIGHT_X + 8, INVENTORY_TOP + 4, "Inventory (stock)", boldFont, COLOR_BLACK);

		BSTree<Product*>& catalogue = sm->getCatalogue();
		int n = catalogue.getCount();
		Product** products = new Product*[n > 0 ? n : 1];
		catalogue.toArray(products);   // sorted by product ID

		int maxStock = 1;
		for (int i = 0; i < n; i++)
			if (products[i]->getStock() > maxStock)
				maxStock = products[i]->getStock();

		const int rowH = 21;
		const int barX = RIGHT_X + 190, barMaxW = RIGHT_END - barX - 10;
		int maxRows = (INVENTORY_BOTTOM - INVENTORY_TOP - 34) / rowH;
		int y = INVENTORY_TOP + 30;
		for (int i = 0; i < n && i < maxRows; i++)
		{
			Product* p = products[i];
			int stock = p->getStock();
			if (i == maxRows - 1 && n > maxRows)
			{
				drawText(dc, RIGHT_X + 8, y, "... " + to_string(n - i) + " more products", normalFont, COLOR_GRAY);
				break;
			}
			drawText(dc, RIGHT_X + 8, y, to_string(p->getId()) + " " + p->getName() + " (" + to_string(stock) + ")", normalFont, COLOR_BLACK);

			COLORREF color = COLOR_STOCK_OK;
			if (stock == 0)
				color = COLOR_STOCK_ZERO;
			else if (stock <= LOW_STOCK_LIMIT)
				color = COLOR_STOCK_LOW;

			int barW = stock * barMaxW / maxStock;
			if (stock == 0)
			{
				drawBox(dc, barX, y + 3, 30, rowH - 6, color, color, 1);   // small red block = out of stock
				drawText(dc, barX + 36, y, "OUT", boldFont, COLOR_STOCK_ZERO);
			}
			else
			{
				if (barW < 3)
					barW = 3;
				drawBox(dc, barX, y + 3, barW, rowH - 6, color, color, 1);
			}
			y += rowH;
		}
		delete[] products;
	}

	void drawHistory(HDC dc)
	{
		drawBox(dc, RIGHT_X, HISTORY_TOP, RIGHT_END - RIGHT_X, HISTORY_BOTTOM - HISTORY_TOP, COLOR_PANEL, COLOR_GRAY, 1);
		drawText(dc, RIGHT_X + 8, HISTORY_TOP + 4, "Transaction history (most recent first)", boldFont, COLOR_BLACK);

		const LinkedStack<Transaction*>& history = sm->getHistory();
		int n = history.getCount();
		Transaction** arr = new Transaction*[n > 0 ? n : 1];
		history.toArray(arr);   // top of the stack first = most recent

		const int rowH = 21;
		int maxRows = (HISTORY_BOTTOM - HISTORY_TOP - 34) / rowH;
		int y = HISTORY_TOP + 30;
		if (n == 0)
			drawText(dc, RIGHT_X + 8, y, "(no transactions yet)", normalFont, COLOR_GRAY);
		for (int i = 0; i < n && i < maxRows; i++)
		{
			Transaction* t = arr[i];
			string line = "T" + to_string(t->getNumber())
				+ "   customer " + to_string(t->getCustomer()->getId())
				+ "   C" + to_string(t->getCounterId())
				+ "   t=" + to_string(t->getFinishTime())
				+ "   bill " + to_string(t->getBillTotal());
			drawText(dc, RIGHT_X + 8, y, line, normalFont, COLOR_BLACK);
			y += rowH;
		}
		delete[] arr;
	}

	void drawLegendItem(HDC dc, int x, int y, COLORREF fill, COLORREF border, int borderWidth, const string& label)
	{
		drawBox(dc, x, y, 22, 16, fill, border, borderWidth);
		drawText(dc, x + 28, y, label, normalFont, COLOR_BLACK);
	}

	void drawLegend(HDC dc)
	{
		drawBox(dc, LEFT_X, LEGEND_TOP, LEFT_END - LEFT_X, WINDOW_H - LEGEND_TOP - 10, COLOR_PANEL, COLOR_GRAY, 1);
		drawText(dc, LEFT_X + 8, LEGEND_TOP + 4, "Legend", boldFont, COLOR_BLACK);

		int y1 = LEGEND_TOP + 32, y2 = LEGEND_TOP + 60, y3 = LEGEND_TOP + 88;
		drawText(dc, LEFT_X + 8, y1, "Counters:", boldFont, COLOR_BLACK);
		drawLegendItem(dc, 110, y1, COLOR_FREE, COLOR_BLACK, 1, "free");
		drawLegendItem(dc, 210, y1, COLOR_BUSY, COLOR_BLACK, 1, "busy (customer, until)");
		drawLegendItem(dc, 420, y1, COLOR_BREAK, COLOR_BLACK, 1, "on break (until)");
		drawLegendItem(dc, 590, y1, COLOR_NOT_OPEN, COLOR_BLACK, 1, "not open yet");

		drawText(dc, LEFT_X + 8, y2, "Customers:", boldFont, COLOR_BLACK);
		drawLegendItem(dc, 110, y2, COLOR_REGULAR, COLOR_BLACK, 1, "Regular");
		drawLegendItem(dc, 210, y2, COLOR_EXPRESS, COLOR_BLACK, 1, "Express");
		drawLegendItem(dc, 330, y2, COLOR_REGULAR, COLOR_ESCALATED_BORDER, 3, "Regular escalated to Express (U / AutoE)");
		drawText(dc, 680, y2, "#id / items", normalFont, COLOR_BLACK);

		drawText(dc, LEFT_X + 8, y3, "Stock:", boldFont, COLOR_BLACK);
		drawLegendItem(dc, 110, y3, COLOR_STOCK_OK, COLOR_STOCK_OK, 1, "ok");
		drawLegendItem(dc, 210, y3, COLOR_STOCK_LOW, COLOR_STOCK_LOW, 1, "low (<= " + to_string(LOW_STOCK_LIMIT) + ")");
		drawLegendItem(dc, 330, y3, COLOR_STOCK_ZERO, COLOR_STOCK_ZERO, 1, "zero (OUT)");
	}

	void drawAll(HDC dc)
	{
		SetBkMode(dc, TRANSPARENT);
		drawHeader(dc);
		drawCounters(dc);
		drawLegend(dc);
		drawInventory(dc);
		drawHistory(dc);
	}

	// ================= controls =================

	void setPlaying(HWND hwnd, bool on)
	{
		playing = on;
		if (playing)
		{
			SetTimer(hwnd, ID_TIMER, SPEED_MS[speedIndex], nullptr);
			SetWindowTextA(playButton, "Pause");
		}
		else
		{
			KillTimer(hwnd, ID_TIMER);
			SetWindowTextA(playButton, "Play");
		}
	}

	// Runs ONE engine step and redraws. This is the only place the GUI moves the simulation.
	void doStep(HWND hwnd)
	{
		if (!sm->isFinished())
		{
			sm->step();
			stepsDone++;
		}
		if (sm->isFinished())
		{
			setPlaying(hwnd, false);
			EnableWindow(stepButton, FALSE);
			EnableWindow(playButton, FALSE);
		}
		InvalidateRect(hwnd, nullptr, FALSE);
	}

	HWND makeButton(HWND parent, const char* text, int x, int id)
	{
		HWND b = CreateWindowExA(0, "BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
			x, 8, 80, 28, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(nullptr), nullptr);
		SendMessageA(b, WM_SETFONT, (WPARAM)normalFont, TRUE);
		return b;
	}

	LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		switch (msg)
		{
		case WM_CREATE:
			stepButton = makeButton(hwnd, "Step", 880, ID_STEP);
			playButton = makeButton(hwnd, "Play", 970, ID_PLAY);
			makeButton(hwnd, "Slower", 1060, ID_SLOWER);
			makeButton(hwnd, "Faster", 1150, ID_FASTER);
			return 0;

		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
			case ID_STEP:
				setPlaying(hwnd, false);
				doStep(hwnd);
				break;
			case ID_PLAY:
				setPlaying(hwnd, !playing);
				break;
			case ID_SLOWER:
				if (speedIndex > 0)
					speedIndex--;
				break;
			case ID_FASTER:
				if (speedIndex < SPEED_COUNT - 1)
					speedIndex++;
				break;
			}
			if (playing)
				SetTimer(hwnd, ID_TIMER, SPEED_MS[speedIndex], nullptr);   // same id -> replaces the old delay
			InvalidateRect(hwnd, nullptr, FALSE);
			return 0;

		case WM_TIMER:
			doStep(hwnd);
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
			FillRect(memDC, &rc, (HBRUSH)GetStockObject(WHITE_BRUSH));
			drawAll(memDC);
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
	sm = &supermarket;
	playing = false;
	stepsDone = 0;
	HINSTANCE instance = GetModuleHandleA(nullptr);

	normalFont = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
	boldFont = CreateFontA(-15, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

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
		CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, instance, nullptr);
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
	DeleteObject(normalFont);
	DeleteObject(boldFont);
	sm = nullptr;
}
