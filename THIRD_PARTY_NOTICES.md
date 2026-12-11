# Third-party software

QCF itself is released under the MIT License (see [LICENSE](LICENSE)). The binary distribution of QCF also contains the libraries below, which keep their own licenses. Their source code is available from the links given.

| Library | Used for | License | Source |
|---|---|---|---|
| Qt 6 (Core, Gui, Widgets, OpenGL, OpenGLWidgets, Charts) | User interface, charts | LGPL-3.0 (Qt Charts: GPL-3.0 or commercial) | https://www.qt.io/download-open-source |
| QtPropertyBrowser (from Qt's qttools) | Properties panel | LGPL-3.0 | https://code.qt.io/cgit/qt/qttools.git/tree/src/shared/qtpropertybrowser |
| Open CASCADE Technology 7.9 | Solid geometry, STEP export | LGPL-2.1 with Open CASCADE exception | https://dev.opencascade.org |
| VTK 9.4 | 3D view | BSD-3-Clause | https://vtk.org |
| TabToolbar | Ribbon toolbar | LGPL-3.0 or later | https://github.com/SeriousAlexej/TabToolbar |
| FreeType | Text rendering (through OCCT and VTK) | FreeType License (BSD-style) | https://freetype.org |
| Microsoft Visual C++ runtime | C++ runtime DLLs | Microsoft Visual Studio redistributable license | https://visualstudio.microsoft.com |

## LGPL libraries

Qt, Open CASCADE and TabToolbar are linked dynamically: their DLLs ship next to `QCF.exe` and can be replaced with your own builds of the same versions. QtPropertyBrowser is linked statically; since the complete source code of QCF is available in this repository, together with the build instructions in [cmake/README.md](cmake/README.md), you can rebuild QCF against a modified QtPropertyBrowser.

## Qt Charts

The open-source edition of Qt Charts is licensed under GPL-3.0. QCF uses it for the volume charts. When distributing QCF binaries built with the open-source Qt Charts, the GPL-3.0 terms apply to that combined binary; the QCF source code remains available under the MIT License, which is compatible with GPL-3.0.
