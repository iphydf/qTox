# cmake-format: off
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright © 2019 by The qTox Project Contributors
# Copyright © 2024-2025 The TokTok team.
# cmake-format: on

# ##############################################################################
#
# :: Testing
#
# ##############################################################################

enable_testing()

# The shared code and one user interface.
if(QTOX_UI STREQUAL "qml")
  set(QTOX_TEST_LIBRARIES ${BINARY_NAME}_qml ${BINARY_NAME}_qmlplugin)
elseif(QTOX_UI STREQUAL "service")
  set(QTOX_TEST_LIBRARIES ${BINARY_NAME}_service)
else()
  set(QTOX_TEST_LIBRARIES ${BINARY_NAME}_static)
endif()

function(auto_test subsystem module extra_res extra_libs)
  add_executable(test_${module} test/${subsystem}/${module}_test.cpp
                                ${extra_res})
  target_link_libraries(test_${module} ${QTOX_TEST_LIBRARIES}
                        ${CHECK_LIBRARIES} Qt6::Test ${extra_libs})
  if(QT_FEATURE_static AND TARGET Qt6::QOffscreenIntegrationPlugin)
    target_link_libraries(test_${module} Qt6::QOffscreenIntegrationPlugin)
  endif()
  add_test(NAME test_${module} COMMAND ${TEST_CROSSCOMPILING_EMULATOR}
                                       test_${module})
  # don't require a display server for GUI tests
  set_tests_properties(
    test_${module}
    PROPERTIES
      ENVIRONMENT
      "QT_QPA_PLATFORM=offscreen;LSAN_OPTIONS=suppressions=${CMAKE_SOURCE_DIR}/test/lsan.supp"
  )
endfunction()

add_subdirectory(test/mock)
add_subdirectory(test/dbutility)

set(TEST_RESOURCES test/resources/test_data.qrc ${${BINARY_NAME}_RESOURCES})

# Audio and video tests shared by all builds.
auto_test(audio voicegate "" "")
auto_test(video framerotation "" "")
auto_test(video videoframe "" "${LIBAVUTIL_LIBRARIES}")

if(QTOX_UI STREQUAL "service")
  # Remaining tests belong to the QML or Widgets builds.
  return()
endif()

if(QTOX_UI STREQUAL "qml")
  auto_test(qml pages "${${BINARY_NAME}_RESOURCES}" "")
  auto_test(qml toxservice "${${BINARY_NAME}_RESOURCES}" "mock_library")
  # Build the lint plugin for the host machine.
  if(TARGET qtox_qmllint_plugin)
    auto_test(qml lint "" "")
    add_dependencies(test_lint qtox_qmllint_plugin)
    target_compile_definitions(
      test_lint
      PRIVATE LINT_QMLLINT="$<TARGET_FILE:Qt6::qmllint>"
              LINT_PLUGINS="$<TARGET_FILE_DIR:qtox_qmllint_plugin>"
              LINT_CASES="${CMAKE_CURRENT_SOURCE_DIR}/test/qml/LintCases.qml")
  endif()
  # Remaining tests belong to the Widgets build.
  return()
endif()

# keep-sorted start
auto_test(app appmanager "" "")
auto_test(app translator "" "")
auto_test(chatlog chatlinecontentproxy "" "")
auto_test(chatlog chatlinestorage "" "")
auto_test(chatlog chatwidget "" "")
auto_test(chatlog/content spinner "" "")
auto_test(chatlog text "" "")
auto_test(chatlog textformatter "" "")
auto_test(core chatid "" "")
auto_test(core core "${${BINARY_NAME}_RESOURCES}" "mock_library")
auto_test(core fileprogress "" "")
auto_test(core toxfile "" "")
auto_test(core toxid "" "")
auto_test(core toxstring "" "")
auto_test(core untrustedimage "" "")
auto_test(model chathistory "" "mock_library")
auto_test(model chatmanager "" "")
auto_test(model session "" "")
auto_test(model conference "" "mock_library")
auto_test(model conferencemessagedispatcher "" "mock_library")
auto_test(model exiftransform "" "")
auto_test(widget friendlistmanager "" "")
auto_test(model friendmessagedispatcher "" "")
auto_test(model group "" "mock_library")
auto_test(model identicon "" "")
auto_test(model messageprocessor "" "")
auto_test(model notificationgenerator "" "mock_library")
auto_test(model sessionchatlog "" "")
auto_test(net bsu "${${BINARY_NAME}_RESOURCES}" "") # needs nodes list
auto_test(net updateversion "" "")
auto_test(persistence dbschema "" "dbutility_library")
auto_test(persistence/dbupgrade dbTo11 "" "dbutility_library")
auto_test(persistence offlinemsgengine "" "")
auto_test(persistence paths "" "")
auto_test(persistence settingsserializer "" "")
auto_test(persistence settings "" "")
if("EmojiOne" IN_LIST SMILEY_PACKS)
  auto_test(persistence smileypack "${SMILEY_RESOURCES}" "") # needs emojione
endif()
auto_test(video videomode "" "")
auto_test(widget filesform "" "")
auto_test(widget filetransferwidget "" "")
auto_test(widget groupwidgets "${${BINARY_NAME}_RESOURCES}" "mock_library")
auto_test(widget widget "${${BINARY_NAME}_RESOURCES}" "")
# keep-sorted end

# GUI tests, run only when requested using the offscreen platform. These are
# heavily dependent on specific Qt versions to be pixel-perfect, so if they fail
# with new versions, it's not necessarily a bug.
# TODO(iphydf): Add an easier way to regenerate golden images.
if(GUI_TESTS)
  auto_test(widget loginscreen "${TEST_RESOURCES}" "")
endif()

if(QT_FEATURE_dbus)
  auto_test(platform desktopnotifybackend "" "")
endif()

if(UNIX)
  auto_test(platform posixsignalnotifier "" "")
  auto_test(platform stacktrace "" "")
endif()
