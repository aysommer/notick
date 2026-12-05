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

## Install on Windows 11 x64

Run the `notick-<version>-windows-x64.exe` installer and open **notick**
from the Start menu. Open a Markdown folder and use **Search project**.
The installer includes the model, tokenizer, Qt and native runtimes.
Installation and search can run offline.

Use **Settings > Apps > Installed apps** to uninstall. Keep notes and
attachments in your own project folders. Updates use the same installation
entry and keep project settings and session data in your user profile.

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

## Build the Windows installer

Use the MSVC 2022 x64 Qt kit and the x64 Native Tools Command Prompt.
Install [NSIS](https://nsis.sourceforge.io/Download) and add its directory
to `PATH` so that `makensis.exe` can be found.

```bat
set "QT_ROOT=C:\Qt\6.8.3\msvc2022_64"
cmake -S . -B build\installer -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_PREFIX_PATH="%QT_ROOT%" -DNOTICK_BUILD_INSTALLER=ON
cmake --build build\installer
cpack --config build\installer\CPackConfig.cmake -C Release -B dist
```

The installer is written to `dist`. To inspect the payload before packaging,
run `cmake --install build\installer --prefix build\installer-stage`.
The application is at `bin\notick.exe`, and the search files are in
`bin\search-model`.

### Search assets and distribution

The model and tokenizer come from revision
[`614241f622f53c4eeff9890bdc4f31cfecc418b3`](https://huggingface.co/intfloat/multilingual-e5-small/tree/614241f622f53c4eeff9890bdc4f31cfecc418b3/onnx)
of multilingual E5 small. The model card declares the MIT license. The
installer includes the pinned model card and the license files for
ONNX Runtime 1.23.2, SentencePiece 0.2.1, and cmark-gfm.

| Upstream file | Local file | SHA-256 |
| --- | --- | --- |
| `model_qint8_avx512_vnni.onnx` | `model.onnx` | `dd476dd0c2514e9b9be83aeb3853fac0763e0bdf4a71645407587d77c48a2d88` |
| `sentencepiece.bpe.model` | `sentencepiece.bpe.model` | `cfc8146abe2a0488e9e2a0c56de7952f7c11ab059eca145a0a727afce0db2865` |

For a build without fetching the model files, place both local files in
one directory and pass `-DNOTICK_MODEL_DIR=C:\path\to\assets` at configure
time. CMake verifies their hashes.

### Verify the installer

Use a clean Windows 11 x64 machine without Qt or Visual Studio. Disable
network access, install from the generated executable, and launch from the
Start menu. Open a project with an English note and search for it in
Russian. Verify exact identifiers rank ahead of matches by meaning. Open
a result and confirm it jumps to the correct heading.

Save a project and session, then install the next build to check that the
project and session resume. Uninstall and verify the project files and
attachments are still present.
