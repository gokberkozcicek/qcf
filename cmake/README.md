# Building QCF with CMake

The main project file is the Visual Studio solution `QCF/QCF.sln`. It uses fixed library paths under `C:\libs`, so it only builds as is on a machine set up like the developer's. The `CMakeLists.txt` in this folder builds the same program and lets you point CMake at your own copies of the libraries.

QCF is a Windows program. These steps are for Windows 10/11, 64-bit.

## 1. Tools

| Tool | Version | Notes |
|---|---|---|
| Visual Studio | 2022 (MSVC v143) or newer | Workload "Desktop development with C++" |
| CMake | 3.21 or newer | Comes with Visual Studio, or from cmake.org |
| Git | any | To get the sources |

## 2. Libraries

QCF needs five libraries. Build them all with the same compiler and for x64. The versions are the ones QCF is developed with; newer patch versions should work.

| Library | Version | What QCF uses it for |
|---|---|---|
| [Qt](https://www.qt.io/download-open-source) | 6.8.1, `msvc2022_64` | Window, widgets, charts. Modules: Core, Gui, Widgets, OpenGL, OpenGLWidgets, Charts |
| [VTK](https://vtk.org/download/) | 9.4.1 | 3D view. Must be built **with Qt support** |
| [Open CASCADE (OCCT)](https://dev.opencascade.org/release) | 7.9.1 | Solid geometry, boolean cuts, STEP export. Must be built **with VTK support** |
| QtPropertyBrowser | Qt 6 copy from [qttools](https://code.qt.io/cgit/qt/qttools.git/tree/src/shared/qtpropertybrowser) | Properties panel. Static library |
| [TabToolbar](https://github.com/SeriousAlexej/TabToolbar) | Qt 6 compatible version | Ribbon toolbar. Shared library (DLL) |

Below, `C:\libs` is used as the place for the libraries. Any folder works; you pass the paths to CMake in step 3.

### Qt

Install Qt 6.8.1 for MSVC 2022 64-bit with the online installer, and tick **Qt Charts** under *Additional Libraries*. Example path used below: `C:\Qt\6.8.1\msvc2022_64`.

### VTK

```powershell
cmake -S VTK-9.4.1 -B VTK-9.4.1\build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_INSTALL_PREFIX=C:/libs/VTK-9.4.1/install `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.8.1/msvc2022_64 `
  -DVTK_GROUP_ENABLE_Qt=YES -DVTK_QT_VERSION=6 `
  -DBUILD_SHARED_LIBS=ON -DVTK_BUILD_TESTING=OFF -DVTK_BUILD_EXAMPLES=OFF
cmake --build VTK-9.4.1\build --config Release --target install
```

### Open CASCADE

Build OCCT with its own CMake, with VTK turned on so that the `TKIVtk` toolkit is built. OCCT's 3rd-party package for Windows gives FreeType, Tcl/Tk and the other dependencies.

```powershell
cmake -S OCCT-7_9_1 -B OCCT-7_9_1\build -G "Visual Studio 17 2022" -A x64 `
  -DINSTALL_DIR=C:/libs/OCCT-7_9_1/install `
  -D3RDPARTY_DIR=C:/libs/OCCT-7_9_1/3rdparty `
  -DUSE_VTK=ON -D3RDPARTY_VTK_DIR=C:/libs/VTK-9.4.1/install `
  -DBUILD_MODULE_Draw=OFF
cmake --build OCCT-7_9_1\build --config Release --target install
```

### QtPropertyBrowser

QCF uses the Qt 6 copy of QtPropertyBrowser that lives in the `qttools` repository, under `src/shared/qtpropertybrowser`. It has no CMake file of its own, so wrap it in a small one: build every `.cpp` of that folder into a static library called `QtPropertyBrowser`, with `AUTOMOC` on, linked to `Qt6::Widgets`. Install it as:

```
C:\libs\QtPropertyBrowser\install\
  include\QtPropertyBrowser\qttreepropertybrowser.h, qtvariantproperty.h, ...
  lib\QtPropertyBrowser.lib      (Release)
  libd\QtPropertyBrowser.lib     (Debug, optional)
```

The headers in that folder are named `*_p.h`; copy each one also under its name without `_p` (for example `qttreepropertybrowser_p.h` → `qttreepropertybrowser.h`), because QCF includes the public names.

### TabToolbar

Use a version of TabToolbar that builds with Qt 6 (its CMake file should have `find_package(QT NAMES Qt6 Qt5 ...)`).

```powershell
cmake -S TabToolbar -B TabToolbar\build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_INSTALL_PREFIX=C:/libs/TabToolbar/install `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.8.1/msvc2022_64
cmake --build TabToolbar\build --config Release --target install
```

The install folder must have `include\TabToolbar\TabToolbar.h`, `lib\TabToolbar.lib` and `bin\TabToolbar.dll` (and `TabToolbard.*` for Debug).

## 3. Configure and build QCF

From the root of the repository:

```powershell
cmake -S cmake -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.8.1/msvc2022_64;C:/libs/VTK-9.4.1/install;C:/libs/OCCT-7_9_1/install" `
  -DQTPROPERTYBROWSER_ROOT=C:/libs/QtPropertyBrowser/install `
  -DTABTOOLBAR_ROOT=C:/libs/TabToolbar/install `
  -DQCF_EXTRA_DLL_DIRS=C:/libs/OCCT-7_9_1/3rdparty/freetype-2.13.3-x64/bin
```

```powershell
cmake --build build --config Release
```

The program is then in `build\bin\Release\QCF.exe`. To work in Visual Studio instead, open `build\QCF.sln`.

### Options

| Variable | Meaning |
|---|---|
| `CMAKE_PREFIX_PATH` | Where CMake finds Qt 6, VTK and OCCT (their install folders) |
| `QTPROPERTYBROWSER_ROOT` | Install folder of QtPropertyBrowser |
| `TABTOOLBAR_ROOT` | Install folder of TabToolbar |
| `QCF_EXTRA_DLL_DIRS` | Folders whose DLLs are copied next to `QCF.exe` (FreeType of OCCT, and any other DLL your libraries need) |

If CMake cannot find VTK or OCCT, you can also give their package folders directly: `-DVTK_DIR=C:/libs/VTK-9.4.1/install/lib/cmake/vtk-9.4` and `-DOpenCASCADE_DIR=C:/libs/OCCT-7_9_1/install/cmake`.

## 4. Running

After each build, CMake copies next to `QCF.exe`:

- the VTK and OCCT DLLs,
- `TabToolbar.dll`,
- the DLLs from `QCF_EXTRA_DLL_DIRS`,
- the Qt DLLs and plugins (with `windeployqt`),
- the `examples` folder.

So `QCF.exe` starts straight from the build folder. If it does not start, a DLL is missing: the Windows error box names it; add its folder to `QCF_EXTRA_DLL_DIRS` and build again.

## Troubleshooting

- **`TKIVtk` not found:** OCCT was built without VTK. Build it again with `-DUSE_VTK=ON`.
- **`GUISupportQt` not found:** VTK was built without Qt. Build it again with `-DVTK_GROUP_ENABLE_Qt=YES`.
- **Link errors with QtPropertyBrowser or TabToolbar:** they were built with another Qt version or another compiler. Build them again with the same Qt and Visual Studio as QCF.
- **Debug build:** VTK, OCCT, QtPropertyBrowser and TabToolbar must also have Debug libraries; a Debug QCF cannot use Release libraries of them.
