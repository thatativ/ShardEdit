# ShardEdit

> ⚠️ **Disclaimer:** 100% vibe-coded. Built with C++20, Qt5 Widgets, and memory-mapped file I/O (`QFile::map`).

<img width="1179" height="793" alt="image" src="https://github.com/user-attachments/assets/2318e918-b4df-43f4-985d-832bc00cef24" />


## Features
- **Memory-Mapped Loading**: Fast reading of large source files and logs via `QFile::map`.
- **Session Restore**: Automatically saves and restores open tabs and scratchpads (`session.json`).
- **Multi-Tab Workspace**: Movable tabs with dirty-state tracking (`*`) and drag-and-drop.
- **Encoding Switcher**: Support for `UTF-8`, `Windows-1251`, `UTF-16LE`, and `ISO-8859-1`.
- **Zoom & Word Wrap**: Smooth `Ctrl + Mouse Wheel` scaling and toggleable line wrapping.
- **Find & Replace (`Ctrl+H`)**: Literal search, replace, and undo block support.
- **Smart Auto-Indent & Highlighting**: Auto-indentation, bracket matching, C++/Python syntax highlighting, and custom dark Fusion theme with line numbering.

## Build (Visual Studio 2019)
```powershell
cmake -B build -G "Visual Studio 16 2019" -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/Qt5.14.2/5.14.2/msvc2017_64"
cmake --build build --config Release
windeployqt.exe build\Release\ShardEdit.exe
```

## License
[MIT](LICENSE)
