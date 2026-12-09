# Desktops look icons up by app ID
set(ICON_THEME_DIR ${CMAKE_INSTALL_DATADIR}/icons/hicolor)
install(FILES sc-apps-${APP_NAME}.svg
    DESTINATION ${ICON_THEME_DIR}/scalable/apps
    RENAME ${APP_ID}.svg
)

# If the icon theme folder has a cache, refresh it: desktops which trust the
# cache would otherwise not find the new icon and show a placeholder
find_program(GTK_UPDATE_ICON_CACHE_EXECUTABLE NAMES gtk-update-icon-cache)
if (GTK_UPDATE_ICON_CACHE_EXECUTABLE)
    install(CODE "
        set(theme_dir \"\${CMAKE_INSTALL_PREFIX}/${ICON_THEME_DIR}\")
        if (NOT DEFINED ENV{DESTDIR} AND EXISTS \"\${theme_dir}/icon-theme.cache\")
            execute_process(COMMAND \"${GTK_UPDATE_ICON_CACHE_EXECUTABLE}\" -q -t -i \"\${theme_dir}\")
        endif()
    ")
endif()
