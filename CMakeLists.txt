cmake_minimum_required(VERSION 3.21)
project(claudeboot VERSION 1.0 LANGUAGES CXX)

set(CLAUDEBOOT_VERSION "1.0")
set(CLAUDEBOOT_DATE "26.11-2026")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core DBus Gui Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.5)

add_library(bootrecord STATIC src/bootrecord.cpp)
add_library(sysinfo STATIC src/sysinfo.cpp)
target_include_directories(sysinfo PUBLIC src)
target_link_libraries(sysinfo PUBLIC Qt6::Core)
target_include_directories(bootrecord PUBLIC src)
target_link_libraries(bootrecord PUBLIC Qt6::Core Qt6::DBus)

qt_add_executable(claudebootd src/daemon.cpp)
target_compile_definitions(claudebootd PRIVATE CLAUDEBOOT_VERSION="${CLAUDEBOOT_VERSION}")
target_link_libraries(claudebootd PRIVATE bootrecord)

qt_add_executable(claudeboot src/gui.cpp src/backend.cpp)
foreach(f Main Card StatCard Theme SystemPage)
    set_source_files_properties(qml/${f}.qml PROPERTIES QT_RESOURCE_ALIAS ${f}.qml)
endforeach()
qt_add_qml_module(claudeboot
    URI ClaudeBoot
    VERSION 1.0
    QML_FILES qml/Main.qml qml/Card.qml qml/StatCard.qml qml/Theme.qml
        qml/SystemPage.qml)
target_compile_definitions(claudeboot PRIVATE
    CLAUDEBOOT_VERSION="${CLAUDEBOOT_VERSION}"
    CLAUDEBOOT_DATE="${CLAUDEBOOT_DATE}")
target_link_libraries(claudeboot PRIVATE bootrecord sysinfo Qt6::Gui Qt6::Quick Qt6::QuickControls2)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(test_bootrecord tests/test_bootrecord.cpp)
    target_link_libraries(test_bootrecord PRIVATE bootrecord sysinfo Qt6::Test)
    add_test(NAME bootrecord COMMAND test_bootrecord)
endif()

configure_file(data/claudebootd.service.in claudebootd.service @ONLY)
install(TARGETS claudeboot claudebootd RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/claudebootd.service
    DESTINATION lib/systemd/system)
install(FILES data/claudeboot.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/claudeboot.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
