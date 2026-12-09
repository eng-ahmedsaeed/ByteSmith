# ByteSmith Parser GUI

A Qt Widgets desktop application that sits on top of the existing, already-implemented
parser (`Parser.h` / `ParserEngine.h` / `SyntaxTree.h` / `TokenReader.h` / `Scanner.h` at
the repository root). **No parsing logic is duplicated here** — the GUI only calls the
three entry points already exposed by `ParserEngine.h`:

* `parseTokenText(std::string)`
* `parseTokenFile(std::string)`
* `parseTinySourceFile(std::string)` (bonus: scans raw TINY source first)

## What it does

* Lets you type/paste a `tokenvalue , tokentype` list, or load one from a file.
* Bonus: can also load a raw TINY source file and scan+parse it directly.
* Runs the existing recursive-descent parser and shows **ACCEPTED** / **REJECTED**
  (with line number and message) exactly as `Parser::parse()` reports it.
* Draws the resulting syntax tree on a zoomable/pannable canvas:
  * **Rectangles** = statement nodes (`if`, `repeat`, `assign`, `read`, `write`)
  * **Ovals** = expression nodes (`op`, `const`, `id`)
  * **Solid lines** = `TreeNode::children` (the real child edges)
  * **Dashed lines** = `TreeNode::sibling` (the next statement in a stmt-sequence)
* Exports the tree as a PNG/JPG image (for the "screenshots of examples" deliverable)
  and exports the text-tree (`serializeToTextTree`) to a `.txt` file.

## Files

| File | Purpose |
| :--- | :--- |
| `TreeLayout.h` | Pure C++ (no Qt) layout engine. Walks a `TreeNode*` and computes non-overlapping 2D positions + the edge list to draw. Independent of Qt so it can be unit-tested on its own. |
| `SyntaxTreeView.h/.cpp` | `QGraphicsView` subclass that turns a `TreeLayoutEngine::Result` into shapes/lines on a `QGraphicsScene`, plus zoom (mouse wheel), pan (drag), and PNG export. |
| `MainWindow.h/.cpp` | The window: token input box, load/parse/clear buttons, status label, the tree canvas, and export buttons. Wires UI actions directly to `parseTokenText` / `parseTokenFile` / `parseTinySourceFile`. |
| `main.cpp` | `QApplication` entry point. |
| `CMakeLists.txt` | Primary build file (works with Qt 5 or Qt 6, auto-detected). |
| `ByteSmithGUI.pro` | Alternative qmake project file, if you prefer qmake/Qt Creator's older workflow. |

## Error handling

* Cancelling a file-open dialog returns an empty path → treated as a no-op, not an error.
* An unreadable/invalid file path is passed straight to `parseTokenFile`/`parseTinySourceFile`,
  whose existing error message (e.g. `Failed to open input file: '...'`) is shown in the
  status label in red — the app never crashes on bad input.
* An empty token box reuses the parser's own `"Input token list is empty."` message.
* A syntax error shows the parser's existing line number + message (e.g.
  `REJECTED (line 7): Syntax error at line 7: expected END, found WRITE ('write').`).

## Building on Windows (what you'll submit as the .exe)

1. Install Qt (open-source) via the [Qt Online Installer](https://www.qt.io/download-qt-installer) —
   pick a Qt 5.15 or Qt 6.x kit with either MinGW or MSVC, plus **Qt Creator**.
2. Open `gui/CMakeLists.txt` (or `gui/ByteSmithGUI.pro`) directly in Qt Creator as a project.
3. Select a **Release** kit, then **Build** (hammer icon) and **Run** (play icon).
4. The built `ByteSmithGUI.exe` is under the build folder Qt Creator created
   (e.g. `build-ByteSmithGUI-.../Release/ByteSmithGUI.exe`).
5. For the deliverable "working GUI application as exe", bundle the Qt DLLs next to it so it
   runs on a machine without Qt installed:
   ```powershell
   cd path\to\build\Release
   windeployqt.exe ByteSmithGUI.exe
   ```
   `windeployqt` ships with Qt and copies every Qt DLL the app needs into that folder.
   Zip the whole folder (exe + DLLs) as your deliverable.

### Command-line alternative (MinGW, no Qt Creator)

```powershell
cd gui
qmake ByteSmithGUI.pro
mingw32-make release
windeployqt.exe release\ByteSmithGUI.exe
```

## Building/testing on Linux (for reference)

```bash
cd gui
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
./ByteSmithGUI
```

This exact build (CMake and qmake both) was compiled and run headlessly while developing
this GUI, including rendering the factorial example from the project description end to
end, to confirm the layout and parser wiring are correct before handing it off.
