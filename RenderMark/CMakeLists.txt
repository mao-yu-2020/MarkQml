cmake_minimum_required(VERSION 3.16)

if(POLICY QTP0004)
    cmake_policy(SET QTP0004 NEW)
endif()

project(RenderMark LANGUAGES CXX VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network)

qt_add_library(RenderMark SHARED)

include(GenerateExportHeader)
generate_export_header(RenderMark
    BASE_NAME RENDERMARK
    EXPORT_FILE_NAME "${CMAKE_CURRENT_BINARY_DIR}/rendermark_export.h"
)

set(RENDERMARK_QML_FILES
    qml/RenderMark.qml
    qml/MarkRenderHost.qml
    qml/MarkNodeComponent.qml
    qml/views/MarkBlockView.qml
    qml/views/MarkBlockRepeater.qml
    qml/views/MarkRowNodeComponent.qml
    qml/views/MarkColumnNodeComponent.qml
    qml/inline/MarkInlineText.qml
    qml/nodes/MarkNodeHeading.qml
    qml/nodes/MarkNodeText.qml
    qml/nodes/MarkNodeItem.qml
    qml/nodes/MarkNodeCode.qml
    qml/nodes/MarkNodeCodeBlock.qml
    qml/nodes/MarkNodeLink.qml
    qml/nodes/MarkNodeImage.qml
    qml/nodes/MarkNodeStrong.qml
    qml/nodes/MarkNodeEmphasis.qml
    qml/nodes/MarkNodeStrikethrough.qml
    qml/nodes/MarkNodeTable.qml
    qml/nodes/MarkNodeTableCell.qml
    qml/nodes/MarkNodeBlockQuote.qml
    qml/nodes/MarkNodeThematicBreak.qml
    qml/nodes/MarkNodeDocument.qml
    qml/nodes/MarkNodeParagraph.qml
    qml/nodes/MarkNodeHtmlBlock.qml
    qml/nodes/MarkNodeFootnoteDefinition.qml
    qml/nodes/MarkNodeSoftbreak.qml
    qml/nodes/MarkNodeLinebreak.qml
    qml/nodes/MarkNodeHtmlInline.qml
    qml/nodes/MarkNodeFootnoteReference.qml
    qml/nodes/MarkNodeUnknown.qml
    qml/nodes/MarkNodeMathBlock.qml
    qml/nodes/MarkNodeMathInline.qml
    qml/nodes/MarkNodeMermaidBlock.qml
    qml/nodes/MarkNodeList.qml
)

set(RENDERMARK_HEADERS
    src/document/DocumentSource.h
    src/parser/Mark.h
    src/model/MarkNodeModel.h
    src/model/MarkRenderModel.h
    src/model/MarkRenderProjection.h
    src/model/MarkTree.h
    src/math/MathTextItem.h
    src/math/MathRenderer.h
    src/support/MarkdownSupport.h
    src/support/MarkdownSupportQml.h
    src/inline/MarkdownInlineRenderer.h
)

set(RENDERMARK_SOURCES
    src/document/DocumentSource.cpp
    src/parser/CmarkSession.cpp
    src/parser/CmarkSession.h
    src/parser/Mark.cpp
    src/parser/MarkTreeBuilder.cpp
    src/parser/MarkTreeBuilder.h
    src/model/MarkNodeModel.cpp
    src/model/MarkRenderModel.cpp
    src/model/MarkRenderProjection.cpp
    src/model/MarkTree.cpp
    src/math/MarkMath.cpp
    src/math/MarkMath.h
    src/math/MathTextItem.cpp
    src/math/MathRenderer.cpp
    src/support/MarkdownSupport.cpp
    src/support/MarkdownSupportQml.cpp
    src/inline/MarkdownInlineRenderer.cpp
)

qt_add_qml_module(RenderMark
    URI RenderMark
    VERSION 1.0
    QML_FILES ${RENDERMARK_QML_FILES}
    SOURCES ${RENDERMARK_HEADERS} ${RENDERMARK_SOURCES}
)

if(ANDROID)
    set(CMARK_LIBS
        libcmark-gfm_static
        libcmark-gfm-extensions_static
    )
else()
    set(CMARK_LIBS
        libcmark-gfm
        libcmark-gfm-extensions
    )
endif()

target_link_libraries(RenderMark
    PUBLIC
        Qt6::Quick
        Qt6::Network
        ${CMARK_LIBS}
)

if(RENDERMARK_ENABLE_MATH_TEXT)
    target_link_libraries(RenderMark PUBLIC JKQTPlotter::JKQTMathText)
    target_compile_definitions(RenderMark PUBLIC RENDERMARK_ENABLE_MATH_TEXT)
endif()

target_include_directories(RenderMark
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/document>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/parser>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/model>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/math>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/inline>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/support>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
        $<INSTALL_INTERFACE:include/RenderMark>
)

if(NOT WIN32)
    target_compile_options(RenderMark PRIVATE -fvisibility=hidden)
endif()

# -----------------------------------------------------------------------
# 安装与导出（使外部项目可通过 find_package(RenderMark) 使用）
# -----------------------------------------------------------------------

include(GNUInstallDirs)

set(CMAKE_INSTALL_QMLDIR "${CMAKE_INSTALL_LIBDIR}/qml" CACHE PATH "QML import path")

# 安装主共享库
install(TARGETS RenderMark
    EXPORT RenderMarkTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# 将 QML 插件安装到 QML 导入路径（运行时 QML 引擎加载所需）
install(TARGETS RenderMarkplugin
    ARCHIVE DESTINATION ${CMAKE_INSTALL_QMLDIR}/RenderMark
    LIBRARY DESTINATION ${CMAKE_INSTALL_QMLDIR}/RenderMark
    RUNTIME DESTINATION ${CMAKE_INSTALL_QMLDIR}/RenderMark
)

# 安装头文件
install(FILES ${RENDERMARK_HEADERS}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/RenderMark
)

# 安装生成的导出宏头文件
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/rendermark_export.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/RenderMark
)

# 安装 cmark-gfm 依赖库（一起打包，使用者无需自行安装）
# vcpkg 默认安装动态库：lib/ 下是 implib，bin/ 下是 DLL
set(RENDERMARK_CONFIG_CMARK_SHARED FALSE)
set(CMARK_VCPKG_DIR "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
if(WIN32 AND NOT EXISTS "${CMARK_VCPKG_DIR}")
    # 回退：尝试从目标属性推导
    get_target_property(CMARK_GFM_IMPLIB libcmark-gfm IMPORTED_IMPLIB_RELEASE)
    get_target_property(CMARK_GFM_DLL libcmark-gfm IMPORTED_LOCATION_RELEASE)
    get_filename_component(CMARK_VCPKG_DIR "${CMARK_GFM_IMPLIB}" DIRECTORY)
    get_filename_component(CMARK_VCPKG_DIR "${CMARK_VCPKG_DIR}" DIRECTORY)
endif()

if(ANDROID)
    # Android 平台：cmark-gfm 是静态库（.a），通过目标属性获取实际路径
    # 多配置导入目标需要按构建类型取路径，并回退到 RELEASE / DEBUG
    get_target_property(CMARK_GFM_LIB libcmark-gfm_static IMPORTED_LOCATION_${CMAKE_BUILD_TYPE})
    if(NOT CMARK_GFM_LIB)
        get_target_property(CMARK_GFM_LIB libcmark-gfm_static IMPORTED_LOCATION_RELEASE)
    endif()
    if(NOT CMARK_GFM_LIB)
        get_target_property(CMARK_GFM_LIB libcmark-gfm_static IMPORTED_LOCATION_DEBUG)
    endif()

    get_target_property(CMARK_GFM_EXT_LIB libcmark-gfm-extensions_static IMPORTED_LOCATION_${CMAKE_BUILD_TYPE})
    if(NOT CMARK_GFM_EXT_LIB)
        get_target_property(CMARK_GFM_EXT_LIB libcmark-gfm-extensions_static IMPORTED_LOCATION_RELEASE)
    endif()
    if(NOT CMARK_GFM_EXT_LIB)
        get_target_property(CMARK_GFM_EXT_LIB libcmark-gfm-extensions_static IMPORTED_LOCATION_DEBUG)
    endif()

    if(CMARK_GFM_LIB AND CMARK_GFM_EXT_LIB)
        install(FILES ${CMARK_GFM_LIB} ${CMARK_GFM_EXT_LIB}
            DESTINATION ${CMAKE_INSTALL_LIBDIR}
        )
    endif()
elseif(WIN32 AND EXISTS "${CMARK_VCPKG_DIR}")
    # Windows 平台：vcpkg 默认安装动态库，lib/ 下是 implib，bin/ 下是 DLL
    set(RENDERMARK_CONFIG_CMARK_SHARED TRUE)
    install(FILES
        "${CMARK_VCPKG_DIR}/lib/cmark-gfm.lib"
        "${CMARK_VCPKG_DIR}/lib/cmark-gfm-extensions.lib"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
    install(FILES
        "${CMARK_VCPKG_DIR}/bin/cmark-gfm.dll"
        "${CMARK_VCPKG_DIR}/bin/cmark-gfm-extensions.dll"
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
elseif(UNIX AND NOT ANDROID)
    # GNU/Linux / macOS：把 cmark-gfm 运行库一并安装，使安装后的
    # RenderMarkConfig.cmake 与文档描述一致。优先使用目标的实际文件所在目录，
    # 以保留带 SONAME 的库文件和符号链接。
    get_target_property(CMARK_GFM_TARGET_TYPE libcmark-gfm TYPE)
    if(CMARK_GFM_TARGET_TYPE STREQUAL "SHARED_LIBRARY")
        set(RENDERMARK_CONFIG_CMARK_SHARED TRUE)
    endif()
    set(CMARK_GFM_LIB_LOCATION "")
    foreach(_prop IMPORTED_LOCATION_RELEASE IMPORTED_LOCATION NONE)
        if(_prop STREQUAL "NONE")
            get_target_property(CMARK_GFM_LIB_LOCATION libcmark-gfm LOCATION)
        else()
            get_target_property(CMARK_GFM_LIB_LOCATION libcmark-gfm ${_prop})
        endif()
        if(CMARK_GFM_LIB_LOCATION)
            break()
        endif()
    endforeach()
    if(CMARK_GFM_LIB_LOCATION)
        get_filename_component(_cmark_gfm_lib_dir "${CMARK_GFM_LIB_LOCATION}" DIRECTORY)
        file(GLOB _cmark_gfm_runtime_libs
            "${_cmark_gfm_lib_dir}/libcmark-gfm.so*"
            "${_cmark_gfm_lib_dir}/libcmark-gfm-extensions.so*"
            "${_cmark_gfm_lib_dir}/libcmark-gfm*.dylib"
            "${_cmark_gfm_lib_dir}/libcmark-gfm-extensions*.dylib"
            "${_cmark_gfm_lib_dir}/libcmark-gfm.a"
            "${_cmark_gfm_lib_dir}/libcmark-gfm-extensions.a")
        if(_cmark_gfm_runtime_libs)
            install(FILES ${_cmark_gfm_runtime_libs}
                DESTINATION ${CMAKE_INSTALL_LIBDIR}
            )
        endif()
    endif()
endif()
# 注：cmark-gfm 头文件不安装，因为 RenderMark 的公开头文件未暴露其 API

if(RENDERMARK_ENABLE_MATH_TEXT AND WIN32)
    # JKQTMathText 来自 vcpkg 的 jkqtplotter port，运行时 DLL 必须随包安装。
    install(FILES
        $<TARGET_FILE:JKQTPlotter6::JKQTCommon6>
        $<TARGET_FILE:JKQTPlotter6::JKQTMath6>
        $<TARGET_FILE:JKQTPlotter6::JKQTMathText6>
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

set(CMARK_GFM_BUNDLED TRUE)

# 保留 qml/ 相对目录，确保与生成 qmldir 中的资源路径一致
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/qml/"
    DESTINATION ${CMAKE_INSTALL_QMLDIR}/RenderMark
    FILES_MATCHING PATTERN "*.qml"
)

# 安装 qmldir 文件（QML 引擎识别模块所需）
# qt_add_qml_module 会在构建目录生成 qmldir，位置为 ${CMAKE_CURRENT_BINARY_DIR}/qmldir
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/qmldir"
    DESTINATION ${CMAKE_INSTALL_QMLDIR}/RenderMark
)

# 安装 .qmltypes 文件（QML Language Server 识别类型所需）
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/RenderMark.qmltypes"
    DESTINATION ${CMAKE_INSTALL_QMLDIR}/RenderMark
)

# 生成 CMake 包配置文件（手动定义 IMPORTED 目标，避免导出 QML 内部资源目标）
include(CMakePackageConfigHelpers)

# 根据平台设置库文件名变量，供 RenderMarkConfig.cmake.in 模板使用
if(ANDROID)
    set(RENDERMARK_CONFIG_CMARK_NAME "cmark-gfm")
    set(RENDERMARK_CONFIG_CMARK_EXT_NAME "cmark-gfm-extensions")
    set(RENDERMARK_CONFIG_ABI_SUFFIX "_${ANDROID_ABI}")
    set(RENDERMARK_CONFIG_PLUGIN_NAME "qml_RenderMark_RenderMarkplugin_${ANDROID_ABI}")
else()
    set(RENDERMARK_CONFIG_CMARK_NAME "cmark-gfm")
    set(RENDERMARK_CONFIG_CMARK_EXT_NAME "cmark-gfm-extensions")
    set(RENDERMARK_CONFIG_ABI_SUFFIX "")
    set(RENDERMARK_CONFIG_PLUGIN_NAME "RenderMarkplugin")
endif()

if(RENDERMARK_ENABLE_MATH_TEXT)
    set(RENDERMARK_MATH_TEXT_DEP "JKQTPlotter::JKQTMathText")
else()
    set(RENDERMARK_MATH_TEXT_DEP "")
endif()

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RenderMarkConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/RenderMarkConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/RenderMark
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/RenderMarkConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/RenderMarkConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/RenderMarkConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/RenderMark
)

