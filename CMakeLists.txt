cmake_minimum_required(VERSION 3.21)
project(RpnCalcQuick VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Qml QuickControls2 Widgets Svg)

qt_standard_project_setup()

# Set Qt policies with version checks
if(COMMAND qt_policy)
    qt_policy(SET QTP0001 NEW)
    
    # QTP0004 policy: qmldir files requirement
    # This policy exists in Qt 6.7+, check if it's available before setting
    if(Qt6_VERSION VERSION_GREATER_EQUAL "6.7.0")
        qt_policy(SET QTP0004 NEW)
    endif()
endif()

qt_add_executable(appRpnCalcQuick MANUAL_FINALIZATION
        main.cpp
        rpnengine.cpp
        rpnstackmodel.cpp
        rpnhistorymodel.cpp
        rpnhistorymodel.h
)

qt_add_qml_module(appRpnCalcQuick
        URI RpnCalc
        VERSION 1.0
        QML_FILES
        qml/Main.qml
        qml/MainForm.qml
        qml/InputHandler.qml
        qml/DisplayFormatter.qml
        qml/KeyboardController.qml
        qml/CommandDispatcher.qml
        RESOURCES
        icons/RpnCalcQuickIcon.svg
)

target_link_libraries(appRpnCalcQuick PRIVATE
        Qt6::Quick Qt6::Qml Qt6::QuickControls2 Qt6::Widgets Qt6::Svg
)

qt_import_qml_plugins(appRpnCalcQuick)

qt_finalize_executable(appRpnCalcQuick)



include(GNUInstallDirs)

install(TARGETS appRpnCalcQuick
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES appRpnCalcQuick.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
        RENAME appRpnCalcQuick.desktop
)

install(FILES icons/RpnCalcQuickIcon.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        RENAME appRpnCalcQuick.svg
)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.5 COMPONENTS Test QUIET)
    if(Qt6Test_FOUND)
        add_executable(tst_rpnengine
                tests/tst_rpnengine.cpp
                rpnengine.cpp
                rpnstackmodel.cpp
                rpnhistorymodel.cpp
                rpnengine.h
                rpnstackmodel.h
                rpnhistorymodel.h
        )
        target_include_directories(tst_rpnengine PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
        target_link_libraries(tst_rpnengine PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
        add_test(NAME tst_rpnengine COMMAND tst_rpnengine)
    endif()
endif()
