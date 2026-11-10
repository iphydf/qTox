# cmake-format: off
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright © 2026 The TokTok team.
# cmake-format: on

# Custom QML lint plugin for qtox_qml_lint. qmllint loads all plugins from the
# plugin directory.
find_package(Qt6 REQUIRED COMPONENTS QmlCompiler)
qt_add_plugin(qtox_qmllint_plugin SHARED qtoxlintplugin.cpp)
target_link_libraries(qtox_qmllint_plugin PRIVATE Qt6::QmlCompiler)
set_target_properties(
  qtox_qmllint_plugin PROPERTIES LIBRARY_OUTPUT_DIRECTORY
                                 ${CMAKE_BINARY_DIR}/qmllint)

# qmllint is built without sanitisers and cannot load sanitiser runtimes from
# plugins.
if(ASAN
   OR TSAN
   OR UBSAN)
  target_compile_options(qtox_qmllint_plugin PRIVATE -fno-sanitize=all)
  target_link_options(qtox_qmllint_plugin PRIVATE -fno-sanitize=all)
endif()
