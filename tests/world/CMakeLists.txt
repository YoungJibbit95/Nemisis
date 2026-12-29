# Included from the game root to preserve executable and CTest identities.
find_package(Python3 3.10 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME nemisis_studio_playtest
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/world/studio_playtest.py"
                "$<TARGET_FILE:nemisis_game>" "${CMAKE_CURRENT_SOURCE_DIR}")
    set_tests_properties(nemisis_studio_playtest PROPERTIES TIMEOUT 150)
    add_test(NAME nemisis_clion_launch
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world/clion_launch.py")
    add_test(NAME nemisis_aurelia_assets
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/assets/aurelia/verify.py")
    add_test(NAME nemisis_aurelia_surface_layers
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/assets/aurelia/verify_surface_layers.py")
    add_test(NAME nemisis_ambientcg_surface_layers
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/assets/ambientcg_surface_layers.py" --require-tag)
    add_test(NAME nemisis_aurelia_relief
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/assets/aurelia/verify_relief.py"
                "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME nemisis_aurelia_relief_launch
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/world/relief_launch.py"
                "$<TARGET_FILE:nemisis_game>")
    set_tests_properties(nemisis_aurelia_relief_launch PROPERTIES TIMEOUT 150 LABELS "gpu")
    add_test(NAME nemisis_landscape_catalog
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world/landscape_catalog.py")
    add_test(NAME nemisis_scenecrate_approach
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world/scenecrate_approach.py")
    add_test(NAME nemisis_nysa_reference_analysis
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/world/nysa_reference_analysis.py")
endif()

add_executable(nemisis_authored_world_tests
    game/src/world/AuthoredWorld.cpp
    game/src/world/AuthoredMeshes.cpp
    game/src/dev/OuterFacility.cpp
    game/src/dev/GreyboxWorld.cpp
    game/src/dev/GreyboxCollision.cpp
    game/src/dev/DevRangeRenderScene.cpp
    game/src/dev/HoloStepPresentation.cpp
    game/src/dev/DevTargetRange.cpp
    game/src/dev/DebugTarget.cpp
    game/src/assets/GameAssetCatalog.cpp
    game/src/movement/abilities/HoloStep.cpp
    game/src/movement/MovementSystem.cpp
    game/src/player/locomotion/EquipmentMotion.cpp
    game/src/player/PlayerAnimation.cpp
    game/src/player/PlayerFirstPersonRig.cpp
    game/src/player/PlayerView.cpp
    tests/world/authored_world_tests.cpp
    tests/world/aurelia_walk_tests.cpp
)
target_include_directories(nemisis_authored_world_tests PRIVATE game/include)
target_link_libraries(nemisis_authored_world_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_authored_world_tests COMMAND nemisis_authored_world_tests
    "${CMAKE_CURRENT_SOURCE_DIR}/configs/maps/editor-room.world.json"
    "${CMAKE_CURRENT_SOURCE_DIR}/configs/assets/nemisis_assets.json")
add_test(NAME nemisis_aurelia_walk COMMAND nemisis_authored_world_tests
    --aurelia "${CMAKE_CURRENT_SOURCE_DIR}")
set_tests_properties(nemisis_aurelia_walk PROPERTIES TIMEOUT 210)
add_test(NAME nemisis_authored_map_check COMMAND nemisis_game
    --map "${CMAKE_CURRENT_SOURCE_DIR}/configs/maps/editor-room.world.json" --check-map)
set_tests_properties(nemisis_authored_map_check PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 30)
add_test(NAME nemisis_material_yard_check COMMAND nemisis_game
    --map "${CMAKE_CURRENT_SOURCE_DIR}/configs/maps/nysa-material-yard.world.json" --check-map)
set_tests_properties(nemisis_material_yard_check PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 30)

foreach(scene IN ITEMS nysa-field-depot nysa-signal-lab nysa-finish-gallery cedarwatch-cabin sunward-outpost cedarwatch-clearing cedarwatch-sundown
        cedarwatch-meadow cedarwatch-terrace terrain-hd-pond-study architecture-study nysa-service-yard aurelia-study aurelia-reference aurelia-relief-study)
    add_test(NAME "nemisis_map_${scene}" COMMAND nemisis_game
        --map "${CMAKE_CURRENT_SOURCE_DIR}/configs/maps/${scene}.world.json" --check-map)
    set_tests_properties("nemisis_map_${scene}" PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 30)
endforeach()
