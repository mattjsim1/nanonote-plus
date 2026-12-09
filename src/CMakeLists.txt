include(translations)
include(ECMAddAppIcon)

add_subdirectory(appicon)

# Sources
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/BuildConfig.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/BuildConfig.h
)

set(APPLIB_SRCS
    IndentExtension.cpp
    SyntaxHighlighter.cpp
    LinkExtension.cpp
    MainWindow.cpp
    MoveLinesExtension.cpp
    NoteTab.cpp
    Resources.cpp
    Settings.cpp
    SettingsDialog.cpp
    SettingsDialog.ui
    TaskExtension.cpp
    TextEdit.cpp
    WheelZoomExtension.cpp
    SearchWidget.cpp
    SearchWidget.ui
)

qt_add_resources(APPLIB_RESOURCES_SRCS app.qrc)

# App library
add_library(${APPLIB_NAME} STATIC
    ${APPLIB_SRCS}
    ${QPROPGEN_SRCS}
    ${APPLIB_RESOURCES_SRCS}
    ${TRANSLATIONS_RESOURCES_SRCS}
)
target_include_directories(${APPLIB_NAME} PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(${APPLIB_NAME}
    Qt6::Core
    Qt6::Widgets
)

# Translations
set(TS_FILES
    translations/${APP_NAME}_cs.ts
    translations/${APP_NAME}_da.ts
    translations/${APP_NAME}_de.ts
    translations/${APP_NAME}_en.ts
    translations/${APP_NAME}_es.ts
    translations/${APP_NAME}_fr.ts
    translations/${APP_NAME}_nl.ts
    translations/${APP_NAME}_no.ts
    translations/${APP_NAME}_pl.ts
)
qt_add_translation(QM_FILES ${TS_FILES})
add_custom_target(build_qm DEPENDS ${QM_FILES})
add_dependencies(${APPLIB_NAME} build_qm)

add_lupdate_target(SOURCES ${APPLIB_SRCS} TS_FILES ${TS_FILES} OPTIONS -no-obsolete)

# App executable
set(APP_SRCS main.cpp)
ecm_add_app_icon(
    APP_SRCS
    ICONS
        appicon/1024-apps-${APP_NAME}.png
        appicon/512-apps-${APP_NAME}.png
        appicon/256-apps-${APP_NAME}.png
        appicon/sc-apps-${APP_NAME}.svg
)
add_executable(${APP_NAME} ${APP_SRCS})

target_link_libraries(${APP_NAME}
    ${APPLIB_NAME}
    singleapplication
)

# Install
install(
    TARGETS ${APP_NAME}
    RUNTIME DESTINATION ${BIN_INSTALL_DIR}
)

install(
    FILES ${QM_FILES}
    DESTINATION ${DATA_INSTALL_DIR}/translations
)

install(FILES linux/${APP_NAME}.desktop
    DESTINATION share/applications
    RENAME ${APP_ID}.desktop
)
install(FILES linux/${APP_NAME}.metainfo.xml
    DESTINATION share/metainfo
    RENAME ${APP_ID}.metainfo.xml
)
