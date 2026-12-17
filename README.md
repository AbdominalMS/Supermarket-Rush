# Supermarket Rush (CIE 205 - Data Structures, Fall 2026)

Time-step simulation of a supermarket checkout, written in C++ with our own
templated data structures (no STL containers).

## Build

1. Open `Supermarket-rush/Supermarket-rush.slnx` in **Visual Studio 2022 / 2026**
   (workload: *Desktop development with C++*).
2. Choose `Debug` or `Release`, `x64`, then **Build > Build Solution**.

Nothing has to be installed or downloaded. The GUI (Bonus 2) uses the
**Win32 API + GDI** (`windows.h`, `user32.lib`, `gdi32.lib`), which come with Windows
and the Windows SDK that Visual Studio already installs. The two `.lib` files are
linked by `#pragma comment(lib, ...)` in `Views/GuiView.cpp`, so no project setting
is needed.

## Run

Run the program (Ctrl+F5). It asks three things:

```
Input file name: Sample4.txt
Output file name: Output4.txt
Run mode: 1) Silent   2) Interactive (console)   3) GUI (window)
Choose 1, 2 or 3:
```

Type file names without spaces (they are read with `cin >>`). The input files are in
`Supermarket-rush/Supermarket_rush/`, which is the working directory when you run from
Visual Studio.

| Mode | What happens |
|---|---|
| **1 Silent** | Required base behavior: reads the input, simulates, writes the output file. |
| **2 Interactive** (Bonus 1) | After every time step prints a snapshot (counters + status, every queue, Express queue in priority order, in-service customers, done count, history size, low/zero stock). Press **Enter** for the next step, or type **q** + Enter to run to the end. |
| **3 GUI** (Bonus 2) | Opens a window that draws the state after every step. Buttons: **Step**, **Play / Pause**, **Slower**, **Faster**. Close the window when you are done; any remaining steps are run and the output file is written. |

All three modes use the **same engine** (`Supermarket::step()`) and the **same data
structures**, so the output file is identical in every mode. The views only read the
lists (through getters and the containers' `toArray`) and never change them.

## GUI legend (arcade pixel theme)

All text is drawn with our own 5x7 pixel font (in `GuiView.cpp`), so no font or image files are needed.

- Header: `TIME` = current time step, `CASH` = revenue so far, plus a stats strip (waiting Regular / Express, serving, done, transactions).
- Counters: green = free, orange = busy (customer and finish time), purple = on break (until), gray = not open yet.
- Customers: cyan = Regular, pink = Express, cyan with a yellow border = Regular escalated to Express (U event or AutoE). Each box shows `#id` and the number of items (`IT`).
- Inventory: segmented bars; green = ok, yellow = low (<= 5), red `OUT!` = zero.
- Transaction history: most recent first (highlighted in yellow).
- Speed: the hearts next to `SPEED` (more filled hearts = faster).

## Test files

| File | Scenario |
|---|---|
| `Sample1.txt` ... `Sample10.txt` | Base-project tests (statement example, inventory, late counters / breaks, Express priority, escalation, undo, search / sort). Expected outputs: `Output1.txt` ... `Output10.txt`. |
| `Sample11_GUI.txt` | GUI demo: 6 counters (one opens late at t=15), 50 customers, breaks, queues on every counter, restocks, U / L / Z events, low and zero stock. |
| `Sample12_GUI.txt` | GUI demo, crowded: 4 counters, heavy contention, long Express queue, many auto-escalations, products running out. |

## Code layout

| Folder | Contents |
|---|---|
| `DataStructures/` | `LinkedQueue`, `LinkedStack`, `PriQueue` (max-heap), `BSTree`, merge sort |
| `Models/` | `Customer`, `Counter`, `Product`, `Transaction` |
| `Events/` | One class per event type (polymorphic `execute`) |
| `Supermarket/` | The engine (`Supermarket`) and file input/output (`FileIO`) |
| `Views/` | Bonus displays: `ConsoleView` (Interactive mode) and `GuiView` (GUI) |
