# notick

notick is a desktop workspace for Markdown projects. Open a folder to browse
its Markdown files, or open a single file. Use **Read** to follow headings and
links, **Visual** to edit individual blocks, and **Source** to edit the
Markdown directly. **Ctrl+S** saves the shared draft.
Projects and view positions are saved locally.

Use **Settings** to choose a light, dark, or system appearance. **Reading
settings** controls text size and the width of the document column.

## Search a project

Open a folder and use **Search project** or **Ctrl+K**. The first index is
built in the background. Search runs locally on saved notes, and exact
identifiers rank ahead of matches found by meaning.

**Index options** can rebuild or clear the index and import a project
dictionary. The dictionary is a JSON object with terms mapped to arrays of
synonyms or expanded forms, for example `{"KB": ["knowledge base"]}`.

## Build from source on Windows 11 x64

Install CMake 3.22 or later, Ninja, and a Qt 6.8 or later desktop kit with
Qt Quick. Use the compiler that matches the Qt kit you selected.

The first configure downloads the pinned [cmark-gfm 0.29.0.gfm.13](https://github.com/github/cmark-gfm/tree/587a12bb54d95ac37241377e6ddc93ea0e45439b)
source archive. It also downloads SentencePiece, ONNX Runtime, and the pinned
multilingual E5 model and tokenizer. The build puts the model and runtime in
`search-model` next to the executable. Search does not download assets at runtime.
On Windows, ONNX Runtime uses the [Microsoft Visual C++ x64 Redistributable](https://aka.ms/vc14/vc_redist.x64.exe).

To reuse an extracted parser source when building offline, pass
`-DFETCHCONTENT_SOURCE_DIR_CMARK_GFM=C:\path\to\cmark-gfm` when configuring,
using an extracted copy of that revision.

### MSVC 2022

Install the **MSVC 2022 64-bit** Qt kit and Visual Studio 2022 Build Tools
with **Desktop development with C++** and a Windows SDK.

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

### MinGW

For the **MinGW 64-bit** Qt kit, install the matching compiler version from
**Developer and Designer Tools** in the Qt Maintenance Tool. The compiler
executables are in a separate directory such as
`C:\Qt\Tools\mingwXXXX_64\bin`. To list installed MinGW compilers from
PowerShell:

```powershell
Get-ChildItem 'C:\Qt\Tools\mingw*\bin\g++.exe' | Select-Object -ExpandProperty FullName
```

Save the following as a `.cmd` file in the repository and adjust both
paths. It uses a separate build directory so an earlier CMake configuration
for MSVC or an incomplete compiler setup does not affect the MinGW build.

```bat
@echo off
setlocal
cd /d "%~dp0" || exit /b 1

set "QT_ROOT=C:\Qt\6.8.3\mingw_64"
set "MINGW_BIN=C:\Qt\Tools\mingwXXXX_64\bin"
if not exist "%MINGW_BIN%\g++.exe" (
    echo Set MINGW_BIN to the bin folder of the MinGW compiler that matches your Qt kit.
    exit /b 1
)
set "PATH=%MINGW_BIN%;%QT_ROOT%\bin;%PATH%"

cmake -S . -B build\mingw -G Ninja -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_PREFIX_PATH="%QT_ROOT%" ^
    -DCMAKE_C_COMPILER="%MINGW_BIN%\gcc.exe" ^
    -DCMAKE_CXX_COMPILER="%MINGW_BIN%\g++.exe" || exit /b 1
cmake --build build\mingw || exit /b 1
build\mingw\notick.exe
```
