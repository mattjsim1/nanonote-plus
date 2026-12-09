check_pipx() {
    echo_title "Looking for pipx"
    if command -v pipx 2> /dev/null ; then
        echo "Found pipx"
        return
    fi
    die "Can't find pipx."
}

install_cmake() {
    echo_title "Installing CMake"
    pipx install cmake==$CMAKE_VERSION
}
