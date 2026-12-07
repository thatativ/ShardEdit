@'
# ShardEdit

> ⚠️ **Disclaimer:** 100% vibe-coded. Not a single line of this repository was written by hand — the architecture, C++20 boilerplate, Qt5 widgets, and even the grumpy Rockstar-style comments were prompted straight out of an AI. Use at your own risk.

Fast, no-nonsense C++20 code and log editor built on **Qt5 Widgets** and memory-mapped file I/O (`QFile::map`).

## Features
- **Memory-Mapped Loading**: Opens large source files and crash logs directly from virtual memory (`QFile::map`) without slow buffered stream reads.
- **Multi-Tab Workspace**: Movable, closable tabs with dirty-state indicators (`*`), unsaved-changes prompts, and drag-and-drop support.
- **Syntax Highlighting**: Built-in `QSyntaxHighlighter` for C++, Python, preprocessor directives, hex literals, and comments (with an early bailout for huge single-line minified blobs).
- **Custom Gutter**: Line numbers with active-line highlighting and a dark Fusion palette.

## Known Limitations
- **UTF-8 Focused**: Currently assumes UTF-8 / ASCII text when mapping files into memory.
- **Basic Search Only**: Supports `Ctrl+F` wrap-around search, no regex replace (`Ctrl+H`) yet.
- **No Auto-Indent**: Pressing `Enter` starts at column 1; `Tab` inserts 4 spaces.

## Build (Visual Studio 2019)

```powershell
cmake -B build -G "Visual Studio 16 2019" -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/Qt5.14.2/5.14.2/msvc2017_64"
cmake --build build --config Release
```

To bundle the required Qt5 DLLs next to `ShardEdit.exe`:
```powershell
C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin\windeployqt.exe build\Release\ShardEdit.exe
```

## License
[MIT](LICENSE)
'@ | Set-Content -Encoding UTF8 "README.md"
