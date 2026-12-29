add_library(nemisis_match STATIC
    game/src/world/AuthoredWorld.cpp
    game/src/world/AuthoredMeshes.cpp
    game/src/assets/GameAssetCatalog.cpp
    game/src/dev/OuterFacility.cpp
    game/src/dev/DevTargetRange.cpp
    game/src/dev/DebugTarget.cpp
    game/src/dev/GreyboxCollision.cpp
    game/src/dev/GreyboxWorld.cpp
    game/src/movement/FacilityMotor.cpp
    game/src/movement/surfaces/SlideDynamics.cpp
    game/src/movement/abilities/HoloStep.cpp
    game/src/movement/MovementSystem.cpp
    game/src/player/PlayerView.cpp
    game/src/player/PlayerHealth.cpp
    game/src/player/PlayerCameraRig.cpp
    game/src/weapons/WeaponMetrics.cpp
    game/src/weapons/WeaponShot.cpp
    game/src/weapons/WeaponSimulation.cpp
    game/src/weapons/WeaponSystem.cpp
    game/src/net/MatchRules.cpp
    game/src/net/MatchSimulation.cpp
    game/src/net/PrivateMatch.cpp
    game/src/net/LoreMatchLayout.cpp
    game/src/net/LoreProfile.cpp
    game/src/net/AureliaDuel.cpp
    game/src/net/MatchCommandLine.cpp
    game/src/net/CommandMessages.cpp
    game/src/net/PredictionHistory.cpp
    game/src/net/SnapshotMessages.cpp
    game/src/net/FacilityMatch.cpp
    game/src/net/FacilityMatchClient.cpp
    game/src/net/FacilityMatchCodec.cpp
)
target_include_directories(nemisis_match PUBLIC game/include)
target_link_libraries(nemisis_match PUBLIC Novacore::Engine Threads::Threads)
target_sources(nemisis_game PRIVATE game/src/net/GameAppMatch.cpp)
target_link_libraries(nemisis_game PRIVATE nemisis_match)

add_executable(nemisis_match_server game/src/net/MatchServerMain.cpp)
target_link_libraries(nemisis_match_server PRIVATE nemisis_match)
nemisis_copy_mingw_runtime(nemisis_match_server)
if(TARGET nemisis_latest_dev)
    add_dependencies(nemisis_latest_dev nemisis_match_server)
endif()

# CLion/CTest may use the build directory as their working directory.
# Ship only the four gameplay files needed by these two dedicated-server maps.
foreach(map IN ITEMS helion nysa)
    foreach(path IN ITEMS "assets/maps/prototypes/${map}.map" "assets/maps/multiplayer/${map}.match")
        configure_file("${CMAKE_CURRENT_SOURCE_DIR}/${path}" "${CMAKE_CURRENT_BINARY_DIR}/${path}" COPYONLY)
        foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
            configure_file("${CMAKE_CURRENT_SOURCE_DIR}/${path}" "${CMAKE_CURRENT_BINARY_DIR}/${config}/${path}" COPYONLY)
        endforeach()
    endforeach()
endforeach()

foreach(suite IN ITEMS aurelia_match aurelia_duel match_bot_spawn match_rules match_codec match_lobby_timeout private_match slide_slope)
    add_executable(nemisis_${suite}_tests tests/${suite}_tests.cpp)
    target_link_libraries(nemisis_${suite}_tests PRIVATE nemisis_match)
    nemisis_copy_mingw_runtime(nemisis_${suite}_tests)
    add_test(NAME nemisis_${suite}_tests COMMAND nemisis_${suite}_tests)
endforeach()

set_tests_properties(nemisis_aurelia_match_tests nemisis_aurelia_duel_tests nemisis_match_bot_spawn_tests nemisis_slide_slope_tests
    nemisis_match_rules_tests nemisis_private_match_tests
    PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The full bot replay imports the authored map for multiple independent
# rosters. The duel runs the complete route three times, including a late
# opponent. Allow both to finish in the slower MSVC Debug configuration.
set_tests_properties(nemisis_match_bot_spawn_tests nemisis_aurelia_duel_tests
    nemisis_aurelia_match_tests PROPERTIES TIMEOUT 300)

find_package(Python3 3.10 QUIET COMPONENTS Interpreter)
if(WIN32 AND NEMISIS_LATEST_DEV_PROFILE AND Python3_Interpreter_FOUND)
    add_executable(nemisis_desktop tools/desktop_main.cpp)
    target_compile_definitions(nemisis_desktop PRIVATE NEMISIS_PYTHON=L"${Python3_EXECUTABLE}")
    add_dependencies(nemisis_desktop nemisis_game nemisis_match_server)
    nemisis_copy_mingw_runtime(nemisis_desktop)
    add_test(NAME nemisis_desktop_paths COMMAND nemisis_desktop --check)
    set_tests_properties(nemisis_desktop_paths PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
add_executable(nemisis_movement_trace
    tools/movement_trace.cpp
    game/src/movement/MovementConfig.cpp
    game/src/player/locomotion/EquipmentMotion.cpp
    game/src/player/PlayerAnimation.cpp)
target_link_libraries(nemisis_movement_trace PRIVATE nemisis_match)
nemisis_copy_mingw_runtime(nemisis_movement_trace)
if(Python3_Interpreter_FOUND)
    add_test(NAME nemisis_movement_trace_routes
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/movement_trace_routes.py"
            "$<TARGET_FILE:nemisis_movement_trace>" "${CMAKE_CURRENT_SOURCE_DIR}/configs/movement/player_movement.json")
    add_test(NAME nemisis_local_facility_duel
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/local_facility_duel.py"
            "$<TARGET_FILE:nemisis_game>")
    set_tests_properties(nemisis_local_facility_duel PROPERTIES TIMEOUT 40)
    add_test(NAME nemisis_dedicated_facility_duel
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/local_facility_duel.py"
            "$<TARGET_FILE:nemisis_game>" "$<TARGET_FILE:nemisis_match_server>")
    set_tests_properties(nemisis_dedicated_facility_duel PROPERTIES TIMEOUT 40)
    add_test(NAME nemisis_aurelia_local_match
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/aurelia_local_match.py"
            "$<TARGET_FILE:nemisis_match_server>")
    set_tests_properties(nemisis_aurelia_local_match PROPERTIES TIMEOUT 300)
    add_test(NAME nemisis_aurelia_duel_audit
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/aurelia_audit_test.py")
    if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_test(NAME nemisis_direct_join
            COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/direct_join.py"
                "$<TARGET_FILE:nemisis_match_server>" "$<TARGET_FILE:nemisis_game>")
        set_tests_properties(nemisis_direct_join PROPERTIES TIMEOUT 90)
    endif()
    add_test(NAME nemisis_local_servers
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/local_servers.py"
            "$<TARGET_FILE:nemisis_match_server>")
    set_tests_properties(nemisis_local_servers PROPERTIES TIMEOUT 45)
    add_executable(nemisis_server_browser_live
        tests/server_browser_live.cpp
        game/src/dev/DevConsole.cpp
        game/src/dev/DevRangeSession.cpp
        game/src/input/InputBindings.cpp
        game/src/player/PlayerProfile.cpp
        game/src/settings/GameSettings.cpp
        game/src/ui/GameMenu.cpp
        game/src/ui/TrainingPause.cpp
        game/src/ui/UiCanvas.cpp
        game/src/weapons/WeaponAttachments.cpp)
    target_link_libraries(nemisis_server_browser_live PRIVATE nemisis_match)
    nemisis_copy_mingw_runtime(nemisis_server_browser_live)
    add_test(NAME nemisis_server_browser
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/server_browser_live.py"
            "$<TARGET_FILE:nemisis_match_server>" "$<TARGET_FILE:nemisis_server_browser_live>")
    set_tests_properties(nemisis_server_browser PROPERTIES TIMEOUT 65)
    add_executable(nemisis_match_rematch_client tests/match_rematch_client.cpp)
    target_link_libraries(nemisis_match_rematch_client PRIVATE nemisis_match)
    nemisis_copy_mingw_runtime(nemisis_match_rematch_client)
    add_test(NAME nemisis_hosted_rematch
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/hosted_rematch.py"
            "$<TARGET_FILE:nemisis_match_server>" "$<TARGET_FILE:nemisis_match_rematch_client>")
    set_tests_properties(nemisis_hosted_rematch PROPERTIES TIMEOUT 55)
    add_executable(nemisis_match_series_client tests/match_series_client.cpp)
    target_link_libraries(nemisis_match_series_client PRIVATE nemisis_match)
    nemisis_copy_mingw_runtime(nemisis_match_series_client)
    add_test(NAME nemisis_hosted_series
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/hosted_series.py"
            "$<TARGET_FILE:nemisis_match_server>" "$<TARGET_FILE:nemisis_match_series_client>")
    set_tests_properties(nemisis_hosted_series PROPERTIES TIMEOUT 100)
    add_executable(nemisis_match_recovery_client tests/match_recovery_client.cpp)
    target_link_libraries(nemisis_match_recovery_client PRIVATE nemisis_match)
    nemisis_copy_mingw_runtime(nemisis_match_recovery_client)
    add_test(NAME nemisis_hosted_recovery
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/hosted_recovery.py"
            "$<TARGET_FILE:nemisis_match_server>" "$<TARGET_FILE:nemisis_match_recovery_client>")
    set_tests_properties(nemisis_hosted_recovery PROPERTIES TIMEOUT 105)
    add_test(NAME nemisis_aurelia_profile
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/aurelia_profile.py"
            "$<TARGET_FILE:nemisis_match_server>" "--config=$<CONFIG>")
    set_tests_properties(nemisis_aurelia_profile PROPERTIES TIMEOUT 240)
    add_test(NAME nemisis_hosted_match
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/hosted_match.py"
            "$<TARGET_FILE:nemisis_match_server>" "$<IF:$<BOOL:${NEMISIS_COPY_RUNTIME_DATA}>,$<TARGET_FILE_DIR:nemisis_match_server>,${CMAKE_CURRENT_SOURCE_DIR}>")
    set_tests_properties(nemisis_hosted_match PROPERTIES TIMEOUT 65)
endif()
