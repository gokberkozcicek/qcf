# CMake build for QCF - Quick Cold Forging.
#
# An alternative to the Visual Studio project in QCF/QCF.sln. It builds the
# same sources with the same libraries, but finds them through CMake instead
# of the fixed C:\libs paths of the .vcxproj. See README.md in this folder.
#
#   cmake -S cmake -B build -G "Visual Studio 17 2022" -A x64 ^
#         -DCMAKE_PREFIX_PATH="C:/Qt/6.8.1/msvc2022_64;C:/libs/VTK-9.4.1/install;C:/libs/OCCT-7_9_1/install" ^
#         -DQTPROPERTYBROWSER_ROOT=C:/libs/QtPropertyBrowser/install ^
#         -DTABTOOLBAR_ROOT=C:/libs/Best-Ribbon-Tab-Toolbar-master/install ^
#         -DQCF_EXTRA_DLL_DIRS=C:/libs/OCCT-7_9_1/3rdparty/freetype-2.13.3-x64/bin
#   cmake --build build --config Release

cmake_minimum_required(VERSION 3.21)

project(QCF
    VERSION 1.0.0
    DESCRIPTION "Quick Cold Forging"
    HOMEPAGE_URL "https://github.com/gokberkozcicek/qcf"
    LANGUAGES CXX)

if(NOT WIN32)
    message(WARNING "QCF is developed and tested on Windows only.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(QCF_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../QCF/QCF")
get_filename_component(QCF_SOURCE_DIR "${QCF_SOURCE_DIR}" ABSOLUTE)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

# Qt 6 (the .vcxproj uses 6.8.1 msvc2022_64).
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets Charts)

# VTK 9.x, built with Qt support (VTK_GROUP_ENABLE_Qt / VTK_MODULE_ENABLE_VTK_GUISupportQt).
find_package(VTK 9.4 REQUIRED COMPONENTS
    CommonColor
    CommonCore
    CommonDataModel
    CommonExecutionModel
    CommonTransforms
    FiltersCore
    FiltersSources
    GUISupportQt
    InteractionStyle
    InteractionWidgets
    RenderingAnnotation
    RenderingCore
    RenderingFreeType
    RenderingOpenGL2)

# Open CASCADE 7.9.x, built with VTK support (USE_VTK=ON, gives TKIVtk).
find_package(OpenCASCADE 7.9 REQUIRED CONFIG)
set(QCF_OCCT_TOOLKITS
    TKBO TKBRep TKDESTEP TKernel TKFillet TKG3d TKGeomBase TKHLR TKIVtk
    TKLCAF TKMath TKPrim TKShHealing TKTopAlgo TKV3d TKXCAF)

# QtPropertyBrowser (Qt 6 copy from qttools), static library, no CMake package.
set(QTPROPERTYBROWSER_ROOT "" CACHE PATH "Install folder of QtPropertyBrowser (has include/ and lib/)")
find_path(QtPropertyBrowser_INCLUDE_DIR qttreepropertybrowser.h
    PATHS "${QTPROPERTYBROWSER_ROOT}"
    PATH_SUFFIXES include/QtPropertyBrowser include
    REQUIRED)
find_library(QtPropertyBrowser_LIBRARY_RELEASE QtPropertyBrowser
    PATHS "${QTPROPERTYBROWSER_ROOT}" PATH_SUFFIXES lib REQUIRED NO_DEFAULT_PATH)
find_library(QtPropertyBrowser_LIBRARY_DEBUG QtPropertyBrowser
    PATHS "${QTPROPERTYBROWSER_ROOT}" PATH_SUFFIXES libd lib/debug NO_DEFAULT_PATH)
if(NOT QtPropertyBrowser_LIBRARY_DEBUG)
    set(QtPropertyBrowser_LIBRARY_DEBUG "${QtPropertyBrowser_LIBRARY_RELEASE}")
endif()

# TabToolbar (ribbon), shared library: TabToolbar.dll / TabToolbard.dll.
set(TABTOOLBAR_ROOT "" CACHE PATH "Install folder of TabToolbar (has include/, lib/ and bin/)")
find_path(TabToolbar_INCLUDE_DIR TabToolbar/TabToolbar.h
    PATHS "${TABTOOLBAR_ROOT}" PATH_SUFFIXES include REQUIRED)
find_library(TabToolbar_LIBRARY_RELEASE TabToolbar
    PATHS "${TABTOOLBAR_ROOT}" PATH_SUFFIXES lib REQUIRED NO_DEFAULT_PATH)
find_library(TabToolbar_LIBRARY_DEBUG TabToolbard
    PATHS "${TABTOOLBAR_ROOT}" PATH_SUFFIXES lib NO_DEFAULT_PATH)
if(NOT TabToolbar_LIBRARY_DEBUG)
    set(TabToolbar_LIBRARY_DEBUG "${TabToolbar_LIBRARY_RELEASE}")
endif()

# ---------------------------------------------------------------------------
# Sources (same list as QCF.vcxproj; QCF.cpp/.h/.ui are not used)
# ---------------------------------------------------------------------------

file(GLOB QCF_SOURCES CONFIGURE_DEPENDS
    "${QCF_SOURCE_DIR}/qcf*.cpp"
    "${QCF_SOURCE_DIR}/qcf*.h")
list(APPEND QCF_SOURCES
    "${QCF_SOURCE_DIR}/app.cpp"
    "${QCF_SOURCE_DIR}/UserActionController.cpp"
    "${QCF_SOURCE_DIR}/UserActionController.h"
    "${QCF_SOURCE_DIR}/QCF.qrc"
    "${QCF_SOURCE_DIR}/QCF.rc")

add_executable(QCF WIN32 ${QCF_SOURCES})

target_include_directories(QCF PRIVATE
    "${QCF_SOURCE_DIR}"
    "${OpenCASCADE_INCLUDE_DIR}"
    "${QtPropertyBrowser_INCLUDE_DIR}"
    "${TabToolbar_INCLUDE_DIR}")

target_link_libraries(QCF PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets Qt6::Charts
    ${VTK_LIBRARIES}
    ${QCF_OCCT_TOOLKITS}
    debug "${QtPropertyBrowser_LIBRARY_DEBUG}" optimized "${QtPropertyBrowser_LIBRARY_RELEASE}"
    debug "${TabToolbar_LIBRARY_DEBUG}" optimized "${TabToolbar_LIBRARY_RELEASE}")

if(MSVC)
    target_compile_options(QCF PRIVATE /MP /W3 /permissive- /utf-8)
endif()

# Registers the VTK object factories (OpenGL2 render window, FreeType text, ...).
vtk_module_autoinit(TARGETS QCF MODULES ${VTK_LIBRARIES})

set_target_properties(QCF PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:QCF>")
set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT QCF)

# ---------------------------------------------------------------------------
# Runtime files next to QCF.exe, so it starts from the build folder
# ---------------------------------------------------------------------------

if(WIN32)
    # VTK and OCCT DLLs known to CMake through their imported targets.
    add_custom_command(TARGET QCF POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:QCF> $<TARGET_FILE_DIR:QCF>
        COMMAND_EXPAND_LISTS
        COMMENT "Copying VTK and OCCT DLLs")

    # TabToolbar DLL (not an imported target).
    add_custom_command(TARGET QCF POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${TABTOOLBAR_ROOT}/bin/TabToolbar$<$<CONFIG:Debug>:d>.dll"
                $<TARGET_FILE_DIR:QCF>
        COMMENT "Copying TabToolbar DLL")

    # Other DLLs that are no CMake targets, e.g. the FreeType DLL that OCCT
    # was built with (C:/libs/OCCT-7_9_1/3rdparty/freetype-2.13.3-x64/bin).
    set(QCF_EXTRA_DLL_DIRS "" CACHE STRING "Folders whose *.dll files are copied next to QCF.exe (;-separated)")
    foreach(_dir IN LISTS QCF_EXTRA_DLL_DIRS)
        file(GLOB _dlls "${_dir}/*.dll")
        if(_dlls)
            add_custom_command(TARGET QCF POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${_dlls} $<TARGET_FILE_DIR:QCF>
                COMMENT "Copying DLLs from ${_dir}")
        endif()
    endforeach()

    # Example projects.
    add_custom_command(TARGET QCF POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${QCF_SOURCE_DIR}/examples" "$<TARGET_FILE_DIR:QCF>/examples"
        COMMENT "Copying examples")

    # Qt DLLs and plugins.
    get_filename_component(_qt_bin "${Qt6_DIR}/../../../bin" ABSOLUTE)
    find_program(WINDEPLOYQT windeployqt HINTS "${_qt_bin}")
    if(WINDEPLOYQT)
        add_custom_command(TARGET QCF POST_BUILD
            COMMAND "${WINDEPLOYQT}" --no-translations --no-system-d3d-compiler
                    $<IF:$<CONFIG:Debug>,--debug,--release> "$<TARGET_FILE:QCF>"
            COMMENT "Running windeployqt")
    else()
        message(WARNING "windeployqt not found: copy the Qt DLLs next to QCF.exe yourself.")
    endif()
endif()
