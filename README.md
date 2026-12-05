# notick

notick is a desktop workspace for Markdown projects. Open a folder to browse
its Markdown files, or open a single file to preview it. Projects and view
positions are saved locally.

## Build from source on Windows 11 x64

Install the following tools:

- Visual Studio 2022 Build Tools with **Desktop development with C++** and a
  Windows SDK.
- Qt 6.8 or later for **MSVC 2022 64-bit**, including Qt Quick.
- CMake 3.22 or later and Ninja.

Open an **x64 Native Tools Command Prompt for VS 2022** in the repository.
Set `QT_ROOT` to the Qt kit you installed, then configure, build, and run:

```bat
set "QT_ROOT=C:\Qt\6.8.3\msvc2022_64"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH="%QT_ROOT%"
cmake --build build
set "PATH=%QT_ROOT%\bin;%PATH%"
build\notick.exe
```

The application should open a window titled **notick** with a **Projects**
heading.
