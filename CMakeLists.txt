cmake_minimum_required(VERSION 3.27)

project(Nemisis
    VERSION 0.1.0
    DESCRIPTION "6v6 Arena Shooter - Nemisis Game"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(NEMISIS_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(NEMISIS_COPY_RUNTIME_DATA "Stage runtime configs and assets beside the game executable" ON)
set(NOVACORE_ENGINE_ROOT "" CACHE PATH "Path to a NovaCore Engine checkout")

if(MSVC)
    add_compile_options(/EHsc)
endif()

function(nemisis_copy_mingw_runtime target_name)
    if(NOT MINGW)
        return()
    endif()

    get_filename_component(NEMISIS_MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(runtime_dll IN ITEMS
        libatomic-1.dll
        libgcc_s_seh-1.dll
        libgomp-1.dll
        libssp-0.dll
        libstdc++-6.dll
        libwinpthread-1.dll
    )
        if(EXISTS "${NEMISIS_MINGW_BIN_DIR}/${runtime_dll}")
            add_custom_command(TARGET ${target_name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${NEMISIS_MINGW_BIN_DIR}/${runtime_dll}"
                    "$<TARGET_FILE_DIR:${target_name}>/${runtime_dll}"
                VERBATIM
            )
        endif()
    endforeach()
endfunction()

if(NOT NOVACORE_ENGINE_ROOT)
    get_filename_component(NEMISIS_WORKSPACE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
    if(EXISTS "${NEMISIS_WORKSPACE_ROOT}/Novacore-Engine/CMakeLists.txt")
        set(NOVACORE_ENGINE_ROOT "${NEMISIS_WORKSPACE_ROOT}/Novacore-Engine" CACHE PATH "Path to a NovaCore Engine checkout" FORCE)
    endif()
endif()

if(NOVACORE_ENGINE_ROOT AND EXISTS "${NOVACORE_ENGINE_ROOT}/CMakeLists.txt")
    set(NOVACORE_BUILD_SERVER OFF CACHE BOOL "Build the NovaCore dedicated server executable" FORCE)
    set(NOVACORE_BUILD_TESTS OFF CACHE BOOL "Build NovaCore smoke tests" FORCE)
    add_subdirectory("${NOVACORE_ENGINE_ROOT}" "${CMAKE_BINARY_DIR}/Novacore-Engine")
else()
    find_package(Novacore CONFIG REQUIRED)
endif()

if(TARGET novacore_world_editor)
    target_sources(novacore_world_editor PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/game/src/world/NysaEditorMap.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/game/src/net/LoreMatchLayout.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/game/src/dev/GreyboxWorld.cpp")
    target_include_directories(novacore_world_editor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/game/include")
    target_compile_definitions(novacore_world_editor PRIVATE
        NOVACORE_EDITOR_PROJECT_MAP=1
        NOVACORE_EDITOR_PLAYTEST_PROFILE="nemisis/world/StudioPlaytestProfile.hpp"
        NOVACORE_EDITOR_PLAYTEST_OBJECT_LIMIT=8192)
    if(EXISTS "${NOVACORE_ENGINE_ROOT}/tools/world_editor/assets/SurfacePreview.hpp")
        target_sources(novacore_world_editor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/game/src/world/StudioSurface.cpp")
        target_compile_definitions(novacore_world_editor PRIVATE NOVACORE_EDITOR_PROJECT_SURFACES=1)
    endif()
endif()

add_executable(nemisis_game
    game/src/GameApp.cpp
    game/src/ui/LobbyStage.cpp
    game/src/dev/DevConsole.cpp
    game/src/audio/GameAudio.cpp
    game/src/assets/DevAssetBindings.cpp
    game/src/assets/GameAssetCatalog.cpp
    game/src/dev/DevRangeRenderScene.cpp
    game/src/dev/HoloStepPresentation.cpp
    game/src/dev/DevRangeRigidBodies.cpp
    game/src/dev/DevRangeSession.cpp
    game/src/dev/DevSandbox.cpp
    game/src/input/InputBindings.cpp
    game/src/input/InputCommandBuilder.cpp
    game/src/input/GameplayInputBuffer.cpp
    game/src/main.cpp
    game/src/movement/MovementConfig.cpp
    game/src/net/LoopbackCommandBridge.cpp
    game/src/net/SnapshotInterpolation.cpp
    game/src/player/locomotion/EquipmentMotion.cpp
    game/src/player/PlayerAnimation.cpp
    game/src/player/PlayerCommandQueue.cpp
    game/src/player/PlayerFirstPersonRig.cpp
    game/src/player/PlayerProfile.cpp
    game/src/player/locomotion/TraversalPose.cpp
    game/src/player/PlayerSkeletalAnimator.cpp
    game/src/player/PlayerSpawn.cpp
    game/src/render/RenderTuning.cpp
    game/src/render/ShowcaseAtmosphere.cpp
    game/src/settings/GameSettings.cpp
    game/src/settings/UserSettingsPersistence.cpp
    game/src/ui/GameMenu.cpp
    game/src/ui/TrainingPause.cpp
    game/src/ui/UiCanvas.cpp
    game/src/weapons/WeaponAttachments.cpp
)

include(game/src/world/CMakeLists.txt)

target_include_directories(nemisis_game
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

find_package(Threads REQUIRED)
target_link_libraries(nemisis_game PRIVATE Novacore::Engine Threads::Threads)

# CLion filters profiles by the selected build target. The executable remains
# nemisis_game, while this target identifies the optimized playable preset.
option(NEMISIS_LATEST_DEV_PROFILE "Expose the Latest Dev playtest target to the IDE" OFF)
if(NEMISIS_LATEST_DEV_PROFILE)
    add_custom_target(nemisis_latest_dev DEPENDS nemisis_game)
    if(TARGET novacore_world_editor)
        # Play Map must launch the game built against the same engine as the editor.
        add_custom_target(nemisis_studio_dev DEPENDS novacore_world_editor nemisis_game)
    endif()
endif()
set_target_properties(nemisis_game PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

option(NEMISIS_BUILD_PROJECT_FPS_CANDIDATE "Cook, test and stage the optional Project FPS runtime preview" OFF)
if(NEMISIS_BUILD_PROJECT_FPS_CANDIDATE)
    find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
endif()

if(NEMISIS_COPY_RUNTIME_DATA)
    # Keep asset-only rebuilds working. On Windows the preview build already
    # uses Python, whose directory enumeration returns file metadata in bulk.
    set(stage_python "")
    if(CMAKE_HOST_WIN32 AND NEMISIS_BUILD_PROJECT_FPS_CANDIDATE)
        set(stage_python "${Python3_EXECUTABLE}")
    endif()
    add_custom_target(nemisis_stage_runtime_data
        COMMAND ${CMAKE_COMMAND} "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}"
            "-DSTAGE_PYTHON=${stage_python}"
            "-DDEST=$<TARGET_FILE_DIR:nemisis_game>" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/StageRuntimeData.cmake"
        VERBATIM
    )
    add_dependencies(nemisis_game nemisis_stage_runtime_data)
endif()

if(MSVC)
    target_compile_options(nemisis_game PRIVATE /W4 /permissive-)
    if(NEMISIS_WARNINGS_AS_ERRORS)
        target_compile_options(nemisis_game PRIVATE /WX)
    endif()
else()
    target_compile_options(nemisis_game PRIVATE -Wall -Wextra -Wpedantic)
    if(NEMISIS_WARNINGS_AS_ERRORS)
        target_compile_options(nemisis_game PRIVATE -Werror)
    endif()
endif()

enable_testing()

if(NEMISIS_BUILD_PROJECT_FPS_CANDIDATE)
    set(project_fps_candidate_dir "${CMAKE_BINARY_DIR}/project-fps-candidate")
    add_custom_command(
        OUTPUT "${project_fps_candidate_dir}/arms.glb" "${project_fps_candidate_dir}/body.glb"
               "${project_fps_candidate_dir}/arms_runtime.glb" "${project_fps_candidate_dir}/body_runtime.glb"
               "${project_fps_candidate_dir}/arms.map" "${project_fps_candidate_dir}/body.map"
               "${project_fps_candidate_dir}/report.json" "${project_fps_candidate_dir}/preview_assets.json"
               "${project_fps_candidate_dir}/arms_runtime.metadata.json" "${project_fps_candidate_dir}/body_runtime.metadata.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assets/cook_project_fps_candidate.py"
                --output "${project_fps_candidate_dir}"
        DEPENDS tools/assets/cook_project_fps_candidate.py tools/assets/asset_readiness_check.py assets/metadata/project_fps_candidate_regions.json
                assets/processed/normalized/project_assets/chr_project_male1.glb assets/project_assets/character_male1.glb
        VERBATIM
    )
    add_custom_target(nemisis_project_fps_candidate
        DEPENDS "${project_fps_candidate_dir}/report.json" "${project_fps_candidate_dir}/arms.glb"
                "${project_fps_candidate_dir}/body.glb" "${project_fps_candidate_dir}/arms.map"
                "${project_fps_candidate_dir}/body.map" "${project_fps_candidate_dir}/preview_assets.json"
                "${project_fps_candidate_dir}/arms_runtime.glb" "${project_fps_candidate_dir}/body_runtime.glb"
                "${project_fps_candidate_dir}/arms_runtime.metadata.json" "${project_fps_candidate_dir}/body_runtime.metadata.json")
    add_custom_command(
        OUTPUT "${project_fps_candidate_dir}/ready_assets.json"
               "${project_fps_candidate_dir}/arms_ready.glb" "${project_fps_candidate_dir}/body_ready.glb"
               "${project_fps_candidate_dir}/iris_ready.glb" "${project_fps_candidate_dir}/iris_ready.metadata.json"
               "${project_fps_candidate_dir}/rifle_ready.glb" "${project_fps_candidate_dir}/observer_ready.glb"
               "${project_fps_candidate_dir}/arms_ready.metadata.json" "${project_fps_candidate_dir}/body_ready.metadata.json"
               "${project_fps_candidate_dir}/rifle_ready.metadata.json" "${project_fps_candidate_dir}/observer_ready.metadata.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assets/cook_project_rifle_ready.py"
                --candidate-dir "${project_fps_candidate_dir}"
        DEPENDS nemisis_project_fps_candidate "${project_fps_candidate_dir}/arms_runtime.glb"
                "${project_fps_candidate_dir}/body_runtime.glb" "${project_fps_candidate_dir}/preview_assets.json"
                tools/assets/project_iris.py assets/generated/iris/prop_iris_holographic_sight_finish.glb assets/project_assets/iris/CREDITS.md
                assets/metadata/project_rifle_ready_pose.json tools/assets/cook_project_rifle_ready.py tools/assets/cook_project_fps_candidate.py
                tools/assets/cook_operator_lods.py assets/metadata/project_observer_index_lods.json
                assets/metadata/project_observer_index_lods.bin.zlib
                assets/generated/helion_rifle/rifle_graphite.jpg assets/generated/helion_rifle/rifle_normal.png
                tools/assets/project_field_sleeves.py assets/generated/helion_rifle/field_gloves.jpg
                assets/generated/helion_rifle/field_gloves_normal.png assets/generated/helion_rifle/field_sleeves.jpg
                assets/metadata/project_m4_armed_idle_pose.json assets/metadata/project_glock_grip_pose.json
                assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb
        VERBATIM)
    add_custom_target(nemisis_project_rifle_ready DEPENDS "${project_fps_candidate_dir}/ready_assets.json")
    set(nemisis_fps_root "${CMAKE_BINARY_DIR}")
    if(NOVACORE_PORTABLE_SHADERS)
        if(NOT TARGET novacore_shaders OR NOT MINGW OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
            message(FATAL_ERROR "The Windows package requires MinGW x64 and a working Vulkan shader compiler")
        endif()
        set(nemisis_fps_root ".")
        target_compile_definitions(nemisis_game PRIVATE NEMISIS_PACKAGED_GAME=1)
    endif()
    target_compile_definitions(nemisis_game PRIVATE NEMISIS_PROJECT_FPS_PREVIEW=1
        NEMISIS_PROJECT_FPS_BUILD_ROOT="${nemisis_fps_root}")
    add_custom_target(nemisis_stage_project_fps_preview
        COMMAND "${CMAKE_COMMAND}" "-DSOURCE=${project_fps_candidate_dir}"
                "-DDEST=$<TARGET_FILE_DIR:nemisis_game>/project-fps-candidate"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/StageProjectFpsPreview.cmake" VERBATIM)
    add_dependencies(nemisis_stage_project_fps_preview nemisis_project_rifle_ready)
    add_dependencies(nemisis_game nemisis_stage_project_fps_preview)
    if(TARGET nemisis_studio_dev)
        add_custom_target(nemisis_first_person_dev
            COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/studio_first_person.py"
                    --source "${project_fps_candidate_dir}"
            DEPENDS nemisis_studio_dev nemisis_project_rifle_ready
            COMMENT "Preparing the Studio first-person catalog from the game build"
            VERBATIM)
    endif()
    add_executable(nemisis_project_fps_candidate_tests tests/project_fps_candidate_tests.cpp)
    target_link_libraries(nemisis_project_fps_candidate_tests PRIVATE Novacore::Engine)
    target_compile_definitions(nemisis_project_fps_candidate_tests PRIVATE
        NEMISIS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
        NEMISIS_PROJECT_FPS_CANDIDATE_ROOT="${project_fps_candidate_dir}")
    nemisis_copy_mingw_runtime(nemisis_project_fps_candidate_tests)
    add_dependencies(nemisis_project_fps_candidate_tests nemisis_project_fps_candidate)
    add_custom_command(
        OUTPUT "${project_fps_candidate_dir}/arms_palm_proposal.glb" "${project_fps_candidate_dir}/palm_proposal_report.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assets/author_project_palm_proposal.py"
                --candidate-dir "${project_fps_candidate_dir}"
        DEPENDS "${project_fps_candidate_dir}/arms.glb" "${project_fps_candidate_dir}/report.json"
                assets/metadata/project_palm_frame_proposal.json tools/assets/author_project_palm_proposal.py
                tools/assets/asset_readiness_check.py VERBATIM)
    add_custom_target(nemisis_project_palm_proposal
        DEPENDS "${project_fps_candidate_dir}/arms_palm_proposal.glb" "${project_fps_candidate_dir}/palm_proposal_report.json")
    add_dependencies(nemisis_project_fps_candidate_tests nemisis_project_palm_proposal)
    add_test(NAME nemisis_project_palm_proposal_tests COMMAND nemisis_project_fps_candidate_tests --palm-proposal)
    add_test(NAME nemisis_project_fps_candidate_tests COMMAND nemisis_project_fps_candidate_tests)
    add_test(NAME nemisis_project_fps_cook_tests
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/project_fps_cook_tests.py"
                "${project_fps_candidate_dir}")
endif()

function(nemisis_add_runtime_smoke test_name argument require_vulkan)
    add_test(NAME ${test_name}
        COMMAND ${CMAKE_COMMAND}
            "-DGAME_EXECUTABLE=$<TARGET_FILE:nemisis_game>"
            "-DSMOKE_ARGUMENT=${argument}"
            "-DREQUIRE_VULKAN=${require_vulkan}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunGameSmoke.cmake"
    )
endfunction()

add_test(NAME nemisis_game_deployment_smoke
    COMMAND ${CMAKE_COMMAND} "-DGAME_EXECUTABLE=$<TARGET_FILE:nemisis_game>"
        "-DSMOKE_ARGUMENT=--game-deploy-smoke-test" -DREQUIRE_VULKAN=OFF
        -DREQUIRE_DEPLOYMENT=ON -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunGameSmoke.cmake")
set_tests_properties(nemisis_game_deployment_smoke PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 240)

nemisis_add_runtime_smoke(nemisis_game_smoke --smoke-test OFF)
nemisis_add_runtime_smoke(nemisis_game_vulkan_smoke --vulkan-smoke-test ON)
nemisis_add_runtime_smoke(nemisis_game_vulkan_dev_range_smoke --vulkan-dev-range-smoke-test ON)
nemisis_add_runtime_smoke(nemisis_game_menu_flow_smoke "--game;--menu-flow-smoke-test" ON)
nemisis_add_runtime_smoke(nemisis_game_private_match_smoke "--game;--private-match-smoke" ON)
set_tests_properties(nemisis_game_private_match_smoke PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 150 LABELS "gpu")

# These exercise real cooked assets/configs without copying the authoring tree.
set_tests_properties(
    nemisis_game_smoke
    nemisis_game_vulkan_smoke
    nemisis_game_vulkan_dev_range_smoke
    nemisis_game_menu_flow_smoke
    PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        TIMEOUT 120
)

# CPU-only CI excludes this explicit hardware label. An unavailable Vulkan
# backend must never yield a successful graphics smoke through the null renderer.
set_tests_properties(
    nemisis_game_vulkan_smoke
    nemisis_game_vulkan_dev_range_smoke
    nemisis_game_menu_flow_smoke
    PROPERTIES
        LABELS "gpu"
)

add_executable(nemisis_movement_replay_tests
    game/src/input/GameplayInputBuffer.cpp
    game/src/input/InputBindings.cpp
    game/src/input/InputCommandBuilder.cpp
    game/src/movement/MovementConfig.cpp
    game/src/movement/abilities/HoloStep.cpp
    game/src/movement/MovementSystem.cpp
    game/src/player/PlayerView.cpp
    game/src/settings/GameSettings.cpp
    tests/movement_replay_tests.cpp
)

target_include_directories(nemisis_movement_replay_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_movement_replay_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_movement_replay_tests COMMAND nemisis_movement_replay_tests)

add_executable(nemisis_input_command_tests
    game/src/input/InputBindings.cpp
    game/src/input/InputCommandBuilder.cpp
    game/src/input/GameplayInputBuffer.cpp
    game/src/settings/GameSettings.cpp
    tests/input_command_tests.cpp
)

target_include_directories(nemisis_input_command_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_input_command_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_input_command_tests COMMAND nemisis_input_command_tests)

add_executable(nemisis_render_look_tests
    game/src/input/InputBindings.cpp
    game/src/input/InputCommandBuilder.cpp
    game/src/input/GameplayInputBuffer.cpp
    game/src/settings/GameSettings.cpp
    game/src/player/PlayerView.cpp
    game/src/player/PlayerFirstPersonRig.cpp
    game/src/player/PlayerAnimation.cpp
    game/src/player/locomotion/EquipmentMotion.cpp
    tests/render_look_tests.cpp
)
target_include_directories(nemisis_render_look_tests PRIVATE game/include)
target_link_libraries(nemisis_render_look_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_render_look_tests COMMAND nemisis_render_look_tests)

add_executable(nemisis_game_menu_tests
    game/src/dev/DebugTarget.cpp
    game/src/dev/DevConsole.cpp
    game/src/dev/OuterFacility.cpp
    game/src/dev/GreyboxWorld.cpp
    game/src/dev/DevRangeSession.cpp
    game/src/dev/DevTargetRange.cpp
    game/src/input/InputBindings.cpp
    game/src/player/PlayerHealth.cpp
    game/src/player/PlayerProfile.cpp
    game/src/settings/GameSettings.cpp
    game/src/ui/GameMenu.cpp
    game/src/ui/TrainingPause.cpp
    game/src/ui/UiCanvas.cpp
    game/src/weapons/WeaponAttachments.cpp
    tests/game_menu_tests.cpp
)

target_include_directories(nemisis_game_menu_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_game_menu_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_game_menu_tests COMMAND nemisis_game_menu_tests)
set_tests_properties(nemisis_game_menu_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(nemisis_ui_canvas_tests
    game/src/ui/UiCanvas.cpp
    tests/ui_canvas_tests.cpp
)

target_include_directories(nemisis_ui_canvas_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_ui_canvas_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_ui_canvas_tests COMMAND nemisis_ui_canvas_tests)

add_executable(nemisis_outer_facility_tests
    game/src/dev/OuterFacility.cpp
    game/src/dev/GreyboxWorld.cpp
    game/src/dev/GreyboxCollision.cpp
    game/src/dev/DevTargetRange.cpp
    game/src/dev/DebugTarget.cpp
    tests/outer_facility_tests.cpp
)
target_include_directories(nemisis_outer_facility_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/game/include)
target_link_libraries(nemisis_outer_facility_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_outer_facility_tests COMMAND nemisis_outer_facility_tests)

add_executable(nemisis_dev_range_render_scene_tests
    game/src/dev/OuterFacility.cpp
    game/src/dev/DebugTarget.cpp
    game/src/dev/DevRangeRenderScene.cpp
    game/src/dev/HoloStepPresentation.cpp
    game/src/dev/DevTargetRange.cpp
    game/src/dev/GreyboxWorld.cpp
    game/src/player/locomotion/EquipmentMotion.cpp
    game/src/player/PlayerAnimation.cpp
    game/src/player/PlayerFirstPersonRig.cpp
    game/src/player/PlayerView.cpp
    tests/dev_range_render_scene_tests.cpp
)

target_include_directories(nemisis_dev_range_render_scene_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_dev_range_render_scene_tests PRIVATE Novacore::Engine)
target_compile_definitions(nemisis_dev_range_render_scene_tests PRIVATE NEMISIS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nemisis_dev_range_render_scene_tests COMMAND nemisis_dev_range_render_scene_tests)
if(NEMISIS_BUILD_PROJECT_FPS_CANDIDATE)
    target_sources(nemisis_dev_range_render_scene_tests PRIVATE
        game/src/player/locomotion/TraversalPose.cpp
        game/src/player/PlayerSkeletalAnimator.cpp)
    target_compile_definitions(nemisis_dev_range_render_scene_tests PRIVATE
        NEMISIS_PROJECT_FPS_CANDIDATE_ROOT="${project_fps_candidate_dir}")
    add_dependencies(nemisis_dev_range_render_scene_tests nemisis_project_fps_candidate)
    add_test(NAME nemisis_project_fps_preview_smoke
        COMMAND "${CMAKE_COMMAND}" "-DGAME_EXECUTABLE=$<TARGET_FILE:nemisis_game>"
                "-DSMOKE_ARGUMENT=--smoke-test;--project-fps-preview" -DREQUIRE_PROJECT_FPS=ON
                -DREQUIRE_VULKAN=OFF -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunGameSmoke.cmake")
    set_tests_properties(nemisis_project_fps_preview_smoke PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 120)
endif()

add_executable(nemisis_player_animation_tests
    game/src/player/locomotion/EquipmentMotion.cpp
    game/src/player/PlayerAnimation.cpp
    game/src/player/PlayerFirstPersonRig.cpp
    tests/player_animation_tests.cpp
)

target_include_directories(nemisis_player_animation_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_animation_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_animation_tests COMMAND nemisis_player_animation_tests)

add_executable(nemisis_player_skeletal_animator_tests
    game/src/player/locomotion/EquipmentMotion.cpp
    game/src/player/PlayerAnimation.cpp
    tests/player_skeletal_animator_tests.cpp
    game/src/player/locomotion/TraversalPose.cpp
    game/src/player/PlayerSkeletalAnimator.cpp
)

target_include_directories(nemisis_player_skeletal_animator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_compile_definitions(nemisis_player_skeletal_animator_tests
    PRIVATE
        NEMISIS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(nemisis_player_skeletal_animator_tests PRIVATE nemisis_match)
nemisis_copy_mingw_runtime(nemisis_player_skeletal_animator_tests)
add_test(NAME nemisis_player_skeletal_animator_tests COMMAND nemisis_player_skeletal_animator_tests)

add_executable(nemisis_player_first_person_rig_tests
    game/src/player/locomotion/EquipmentMotion.cpp
    game/src/player/PlayerAnimation.cpp
    game/src/player/PlayerFirstPersonRig.cpp
    tests/player_first_person_rig_tests.cpp
)

target_include_directories(nemisis_player_first_person_rig_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_first_person_rig_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_first_person_rig_tests COMMAND nemisis_player_first_person_rig_tests)

add_executable(nemisis_render_tuning_tests
    game/src/settings/GameSettings.cpp
    game/src/render/RenderTuning.cpp
    game/src/render/ShowcaseAtmosphere.cpp
    tests/render_tuning_tests.cpp
)

target_include_directories(nemisis_render_tuning_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_render_tuning_tests PRIVATE Novacore::Engine)
target_compile_definitions(nemisis_render_tuning_tests PRIVATE NEMISIS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME nemisis_render_tuning_tests COMMAND nemisis_render_tuning_tests)

add_executable(nemisis_weapon_simulation_tests
    game/src/weapons/WeaponSimulation.cpp
    tests/weapon_simulation_tests.cpp
)

target_include_directories(nemisis_weapon_simulation_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_weapon_simulation_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_weapon_simulation_tests COMMAND nemisis_weapon_simulation_tests)

add_executable(nemisis_player_command_queue_tests
    game/src/player/PlayerCommandQueue.cpp
    tests/player_command_queue_tests.cpp
)

target_include_directories(nemisis_player_command_queue_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_command_queue_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_command_queue_tests COMMAND nemisis_player_command_queue_tests)

add_executable(nemisis_player_health_tests
    game/src/player/PlayerHealth.cpp
    tests/player_health_tests.cpp
)

target_include_directories(nemisis_player_health_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_health_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_health_tests COMMAND nemisis_player_health_tests)

add_executable(nemisis_asset_catalog_tests
    game/src/assets/GameAssetCatalog.cpp
    tests/asset_catalog_tests.cpp
)

target_include_directories(nemisis_asset_catalog_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_asset_catalog_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_asset_catalog_tests COMMAND nemisis_asset_catalog_tests)

add_executable(nemisis_dev_asset_bindings_tests
    game/src/assets/DevAssetBindings.cpp
    game/src/assets/GameAssetCatalog.cpp
    tests/dev_asset_bindings_tests.cpp
)

target_include_directories(nemisis_dev_asset_bindings_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_dev_asset_bindings_tests PRIVATE Novacore::Engine)
target_compile_definitions(nemisis_dev_asset_bindings_tests PRIVATE
    NEMISIS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
)
add_test(NAME nemisis_dev_asset_bindings_tests COMMAND nemisis_dev_asset_bindings_tests)

add_executable(nemisis_command_messages_tests
    game/src/net/CommandMessages.cpp
    tests/command_messages_tests.cpp
)

target_include_directories(nemisis_command_messages_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_command_messages_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_command_messages_tests COMMAND nemisis_command_messages_tests)

add_executable(nemisis_loopback_command_bridge_tests
    game/src/net/CommandMessages.cpp
    game/src/net/LoopbackCommandBridge.cpp
    game/src/player/PlayerCommandQueue.cpp
    tests/loopback_command_bridge_tests.cpp
)

target_include_directories(nemisis_loopback_command_bridge_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_loopback_command_bridge_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_loopback_command_bridge_tests COMMAND nemisis_loopback_command_bridge_tests)

add_executable(nemisis_prediction_history_tests
    game/src/net/PredictionHistory.cpp
    tests/prediction_history_tests.cpp
)

target_include_directories(nemisis_prediction_history_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_prediction_history_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_prediction_history_tests COMMAND nemisis_prediction_history_tests)

add_executable(nemisis_snapshot_messages_tests
    game/src/net/PredictionHistory.cpp
    game/src/net/SnapshotInterpolation.cpp
    game/src/net/SnapshotMessages.cpp
    tests/snapshot_messages_tests.cpp
)

target_include_directories(nemisis_snapshot_messages_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_snapshot_messages_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_snapshot_messages_tests COMMAND nemisis_snapshot_messages_tests)

add_executable(nemisis_player_spawn_tests
    game/src/player/PlayerSpawn.cpp
    tests/player_spawn_tests.cpp
)

target_include_directories(nemisis_player_spawn_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_spawn_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_spawn_tests COMMAND nemisis_player_spawn_tests)

add_executable(nemisis_dev_sandbox_tests
    game/src/dev/DebugTarget.cpp
    game/src/dev/DevRangeSession.cpp
    game/src/dev/DevSandbox.cpp
    game/src/dev/DevTargetRange.cpp
    game/src/player/PlayerHealth.cpp
    tests/dev_sandbox_tests.cpp
)

target_include_directories(nemisis_dev_sandbox_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_dev_sandbox_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_dev_sandbox_tests COMMAND nemisis_dev_sandbox_tests)

if(TARGET novacore_world_editor)
    add_executable(nemisis_nysa_editor_map_tests
        tests/nysa_editor_map_tests.cpp
        game/src/world/NysaEditorMap.cpp
        game/src/net/LoreMatchLayout.cpp
        game/src/dev/GreyboxWorld.cpp)
    target_include_directories(nemisis_nysa_editor_map_tests PRIVATE game/include)
    target_link_libraries(nemisis_nysa_editor_map_tests PRIVATE Novacore::Engine)
    nemisis_copy_mingw_runtime(nemisis_nysa_editor_map_tests)
    add_test(NAME nemisis_nysa_editor_map_tests COMMAND nemisis_nysa_editor_map_tests)
    set_tests_properties(nemisis_nysa_editor_map_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

add_executable(nemisis_greybox_world_tests
    game/src/dev/GreyboxWorld.cpp
    tests/greybox_world_tests.cpp
)

target_include_directories(nemisis_greybox_world_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_greybox_world_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_greybox_world_tests COMMAND nemisis_greybox_world_tests)
set_tests_properties(nemisis_greybox_world_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(nemisis_greybox_collision_tests
    game/src/movement/abilities/HoloStep.cpp
    game/src/movement/MovementSystem.cpp
    game/src/dev/GreyboxCollision.cpp
    game/src/dev/GreyboxWorld.cpp
    tests/greybox_collision_tests.cpp
)

target_include_directories(nemisis_greybox_collision_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_greybox_collision_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_greybox_collision_tests COMMAND nemisis_greybox_collision_tests)
set_tests_properties(nemisis_greybox_collision_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

include(tests/world/CMakeLists.txt)

add_executable(nemisis_dev_range_rigid_bodies_tests
    game/src/dev/DevRangeRigidBodies.cpp
    game/src/dev/GreyboxCollision.cpp
    game/src/dev/GreyboxWorld.cpp
    game/src/player/PlayerFirstPersonRig.cpp
    tests/dev_range_rigid_bodies_tests.cpp)
target_include_directories(nemisis_dev_range_rigid_bodies_tests PRIVATE game/include)
target_link_libraries(nemisis_dev_range_rigid_bodies_tests PRIVATE Novacore::Engine)
target_compile_definitions(nemisis_dev_range_rigid_bodies_tests PRIVATE
    NEMISIS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
nemisis_copy_mingw_runtime(nemisis_dev_range_rigid_bodies_tests)
add_test(NAME nemisis_dev_range_rigid_bodies_tests COMMAND nemisis_dev_range_rigid_bodies_tests)
if(NOVACORE_ENABLE_JOLT)
    add_test(NAME nemisis_physics_props_smoke COMMAND ${CMAKE_COMMAND}
        "-DGAME_EXECUTABLE=$<TARGET_FILE:nemisis_game>"
        "-DSMOKE_ARGUMENT=--smoke-test;--physics-props" -DREQUIRE_VULKAN=OFF
        -DREQUIRE_PHYSICS_PROPS=ON -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunGameSmoke.cmake")
    set_tests_properties(nemisis_physics_props_smoke PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 120)
    get_target_property(nemisis_physics_engine_defines Novacore::Engine INTERFACE_COMPILE_DEFINITIONS)
    if("NOVACORE_HAS_SDL3=1" IN_LIST nemisis_physics_engine_defines)
        # --no-vulkan still creates a visible SDL window in a graphical build.
        set_tests_properties(nemisis_physics_props_smoke PROPERTIES LABELS "gpu;gui")
    endif()
endif()

add_executable(nemisis_weapon_shot_tests
    game/src/weapons/WeaponShot.cpp
    tests/weapon_shot_tests.cpp
)

target_include_directories(nemisis_weapon_shot_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_weapon_shot_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_weapon_shot_tests COMMAND nemisis_weapon_shot_tests)

add_executable(nemisis_weapon_metrics_tests
    game/src/weapons/WeaponMetrics.cpp
    tests/weapon_metrics_tests.cpp
)

target_include_directories(nemisis_weapon_metrics_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_weapon_metrics_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_weapon_metrics_tests COMMAND nemisis_weapon_metrics_tests)

add_executable(nemisis_weapon_attachments_tests
    game/src/weapons/WeaponAttachments.cpp
    tests/weapon_attachments_tests.cpp
)

target_include_directories(nemisis_weapon_attachments_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_weapon_attachments_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_weapon_attachments_tests COMMAND nemisis_weapon_attachments_tests)

add_executable(nemisis_game_settings_tests
    game/src/settings/GameSettings.cpp
    tests/game_settings_tests.cpp
)

target_include_directories(nemisis_game_settings_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_game_settings_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_game_settings_tests COMMAND nemisis_game_settings_tests)

add_executable(nemisis_user_settings_persistence_tests
    game/src/settings/GameSettings.cpp
    game/src/settings/UserSettingsPersistence.cpp
    game/src/weapons/WeaponAttachments.cpp
    tests/user_settings_persistence_tests.cpp
)

target_include_directories(nemisis_user_settings_persistence_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_user_settings_persistence_tests PRIVATE Novacore::Engine Threads::Threads)
add_test(NAME nemisis_user_settings_persistence_tests COMMAND nemisis_user_settings_persistence_tests)

add_executable(nemisis_dev_range_session_tests
    game/src/dev/DevRangeSession.cpp
    tests/dev_range_session_tests.cpp
)

target_include_directories(nemisis_dev_range_session_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_dev_range_session_tests PRIVATE nemisis_match)
add_test(NAME nemisis_dev_range_session_tests COMMAND nemisis_dev_range_session_tests)

add_executable(nemisis_dev_target_range_tests
    game/src/dev/DebugTarget.cpp
    game/src/dev/DevTargetRange.cpp
    game/src/dev/GreyboxWorld.cpp
    tests/dev_target_range_tests.cpp
)

target_include_directories(nemisis_dev_target_range_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_dev_target_range_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_dev_target_range_tests COMMAND nemisis_dev_target_range_tests)

add_executable(nemisis_player_profile_tests
    game/src/player/PlayerProfile.cpp
    tests/player_profile_tests.cpp
)

target_include_directories(nemisis_player_profile_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_profile_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_profile_tests COMMAND nemisis_player_profile_tests)

add_executable(nemisis_player_view_tests
    game/src/player/PlayerView.cpp
    tests/player_view_tests.cpp
)

target_include_directories(nemisis_player_view_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_view_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_view_tests COMMAND nemisis_player_view_tests)

add_executable(nemisis_player_camera_rig_tests
    game/src/player/PlayerCameraRig.cpp
    game/src/player/PlayerView.cpp
    tests/player_camera_rig_tests.cpp
)

target_include_directories(nemisis_player_camera_rig_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_player_camera_rig_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_player_camera_rig_tests COMMAND nemisis_player_camera_rig_tests)

add_executable(nemisis_debug_target_tests
    game/src/dev/DebugTarget.cpp
    tests/debug_target_tests.cpp
)

target_include_directories(nemisis_debug_target_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/include
)

target_link_libraries(nemisis_debug_target_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_debug_target_tests COMMAND nemisis_debug_target_tests)

add_executable(nemisis_game_audio_tests tests/game_audio_tests.cpp game/src/audio/GameAudio.cpp)
target_include_directories(nemisis_game_audio_tests PRIVATE game/include)
target_link_libraries(nemisis_game_audio_tests PRIVATE Novacore::Engine)
add_test(NAME nemisis_game_audio_tests COMMAND nemisis_game_audio_tests)
nemisis_copy_mingw_runtime(nemisis_game_audio_tests)

foreach(nemisis_runtime_target IN ITEMS
    nemisis_game
    nemisis_movement_replay_tests
    nemisis_input_command_tests
    nemisis_game_menu_tests
    nemisis_ui_canvas_tests
    nemisis_dev_range_render_scene_tests
    nemisis_player_animation_tests
    nemisis_player_first_person_rig_tests
    nemisis_weapon_simulation_tests
    nemisis_player_command_queue_tests
    nemisis_player_health_tests
    nemisis_asset_catalog_tests
    nemisis_dev_asset_bindings_tests
    nemisis_command_messages_tests
    nemisis_loopback_command_bridge_tests
    nemisis_prediction_history_tests
    nemisis_snapshot_messages_tests
    nemisis_player_spawn_tests
    nemisis_dev_sandbox_tests
    nemisis_greybox_world_tests
    nemisis_greybox_collision_tests
    nemisis_authored_world_tests
    nemisis_weapon_shot_tests
    nemisis_weapon_metrics_tests
    nemisis_weapon_attachments_tests
    nemisis_game_settings_tests
    nemisis_user_settings_persistence_tests
    nemisis_dev_range_session_tests
    nemisis_dev_target_range_tests
    nemisis_player_profile_tests
    nemisis_player_view_tests
    nemisis_player_camera_rig_tests
    nemisis_debug_target_tests
)
    nemisis_copy_mingw_runtime(${nemisis_runtime_target})
endforeach()

option(NEMISIS_BUILD_OZZ_IK_PROBE "Build the opt-in CPU arm-IK adoption probe" OFF)
option(NEMISIS_ENABLE_HAND_IK "Build opt-in first-person hand constraints (visual acceptance pending)" OFF)
if(NEMISIS_BUILD_OZZ_IK_PROBE OR NEMISIS_ENABLE_HAND_IK)
    include(cmake/OzzAnimation.cmake)
endif()
if(NEMISIS_BUILD_OZZ_IK_PROBE)
    include(cmake/OzzIKProbe.cmake)
endif()
if(NEMISIS_ENABLE_HAND_IK)
    add_library(nemisis_hand_ik STATIC
        game/src/player/PlayerHandConstraints.cpp
        game/src/player/ProjectHandConstraints.cpp)
    target_include_directories(nemisis_hand_ik PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/game/include)
    target_compile_definitions(nemisis_hand_ik PUBLIC NEMISIS_ENABLE_HAND_IK=1)
    target_link_libraries(nemisis_hand_ik PUBLIC Novacore::Engine PRIVATE ozz_animation)
    if(MSVC)
        target_compile_options(nemisis_hand_ik PRIVATE /W4 /permissive-)
    else()
        target_compile_options(nemisis_hand_ik PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    foreach(hand_target IN ITEMS nemisis_game nemisis_player_skeletal_animator_tests)
        target_link_libraries(${hand_target} PRIVATE nemisis_hand_ik)
        nemisis_copy_ozz_notice(${hand_target})
    endforeach()
    if(NEMISIS_BUILD_PROJECT_FPS_CANDIDATE)
        target_link_libraries(nemisis_dev_range_render_scene_tests PRIVATE nemisis_hand_ik)
        nemisis_copy_ozz_notice(nemisis_dev_range_render_scene_tests)
        add_dependencies(nemisis_dev_range_render_scene_tests nemisis_project_rifle_ready)
        add_test(NAME nemisis_project_rifle_ready_tests COMMAND nemisis_dev_range_render_scene_tests --ready-only)
        add_test(NAME nemisis_project_rifle_ready_smoke
            COMMAND "${CMAKE_COMMAND}" "-DGAME_EXECUTABLE=$<TARGET_FILE:nemisis_game>"
                "-DSMOKE_ARGUMENT=--smoke-test;--project-rifle-ready" -DREQUIRE_PROJECT_FPS=ON
                -DREQUIRE_HAND_IK=ON -DREQUIRE_VULKAN=OFF -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunGameSmoke.cmake")
        set_tests_properties(nemisis_project_rifle_ready_smoke PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 120)
        add_test(NAME nemisis_iris_finish_tests
            COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/iris_finish_tests.py")
        add_test(NAME nemisis_project_iris_cook_tests
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/project_iris_cook_tests.py"
                "${project_fps_candidate_dir}")
        add_test(NAME nemisis_project_rifle_ready_cook_tests
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/project_rifle_ready_cook_tests.py"
                "${project_fps_candidate_dir}")
    endif()

    add_executable(nemisis_player_hand_constraints_tests
        tests/player_hand_constraints_tests.cpp
        game/src/player/locomotion/TraversalPose.cpp
        game/src/player/PlayerSkeletalAnimator.cpp
        game/src/dev/DevRangeRenderScene.cpp
        game/src/dev/HoloStepPresentation.cpp
        game/src/dev/DebugTarget.cpp
        game/src/dev/DevTargetRange.cpp
        game/src/dev/GreyboxWorld.cpp
        game/src/player/locomotion/EquipmentMotion.cpp
        game/src/player/PlayerAnimation.cpp
        game/src/player/PlayerFirstPersonRig.cpp
        game/src/player/PlayerView.cpp)
    target_link_libraries(nemisis_player_hand_constraints_tests PRIVATE nemisis_hand_ik nemisis_match)
    target_compile_definitions(nemisis_player_hand_constraints_tests PRIVATE NEMISIS_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    nemisis_copy_mingw_runtime(nemisis_player_hand_constraints_tests)
    nemisis_copy_ozz_notice(nemisis_player_hand_constraints_tests)
    add_test(NAME nemisis_player_hand_constraints_tests COMMAND nemisis_player_hand_constraints_tests)
    if(NEMISIS_BUILD_PROJECT_FPS_CANDIDATE)
        add_dependencies(nemisis_player_hand_constraints_tests nemisis_project_rifle_ready)
        target_compile_definitions(nemisis_player_hand_constraints_tests PRIVATE
            NEMISIS_PROJECT_FPS_CANDIDATE_ROOT="${project_fps_candidate_dir}")
        get_target_property(transition_sources nemisis_player_hand_constraints_tests SOURCES)
        list(REMOVE_ITEM transition_sources tests/player_hand_constraints_tests.cpp)
        add_executable(nemisis_gait_transition_tests
            tools/animation/r55_gait/transition_test.cpp ${transition_sources})
        target_link_libraries(nemisis_gait_transition_tests PRIVATE nemisis_hand_ik nemisis_match)
        add_dependencies(nemisis_gait_transition_tests nemisis_project_rifle_ready)
        nemisis_copy_mingw_runtime(nemisis_gait_transition_tests)
        nemisis_copy_ozz_notice(nemisis_gait_transition_tests)
        add_test(NAME nemisis_gait_transition_tests
            COMMAND nemisis_gait_transition_tests "${project_fps_candidate_dir}")
        add_executable(nemisis_project_hand_constraints_tests tests/project_hand_constraints_tests.cpp)
        target_link_libraries(nemisis_project_hand_constraints_tests PRIVATE nemisis_hand_ik)
        target_compile_definitions(nemisis_project_hand_constraints_tests PRIVATE
            NEMISIS_PROJECT_FPS_CANDIDATE_ROOT="${project_fps_candidate_dir}")
        add_dependencies(nemisis_project_hand_constraints_tests nemisis_project_palm_proposal)
        nemisis_copy_mingw_runtime(nemisis_project_hand_constraints_tests)
        nemisis_copy_ozz_notice(nemisis_project_hand_constraints_tests)
        add_test(NAME nemisis_project_hand_constraints_tests COMMAND nemisis_project_hand_constraints_tests)
    endif()
    add_test(NAME nemisis_hand_ik_headless_smoke
        COMMAND ${CMAKE_COMMAND}
            "-DGAME_EXECUTABLE=$<TARGET_FILE:nemisis_game>"
            "-DSMOKE_ARGUMENT=--smoke-test;--first-person-hand-ik;--dev-range"
            -DREQUIRE_VULKAN=OFF -DREQUIRE_HAND_IK=ON
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunGameSmoke.cmake")
    set_tests_properties(nemisis_hand_ik_headless_smoke PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 120)
endif()

include(cmake/RmlUi.cmake)
include(cmake/FacilityMatch.cmake)
add_executable(nemisis_holo_step_tests tests/holo_step_tests.cpp game/src/dev/HoloStepPresentation.cpp)
target_link_libraries(nemisis_holo_step_tests PRIVATE nemisis_match)
nemisis_copy_mingw_runtime(nemisis_holo_step_tests)
add_test(NAME nemisis_holo_step_tests COMMAND nemisis_holo_step_tests)
if(NEMISIS_LATEST_DEV_PROFILE AND TARGET nemisis_match_server)
    add_custom_target(nemisis_server_dev DEPENDS nemisis_match_server)
endif()

if(Python3_Interpreter_FOUND)
    add_test(NAME nemisis_route_report_tests
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/route_report_tests.py")
    add_test(NAME nemisis_match_report_tests
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/match_report_tests.py")
endif()
