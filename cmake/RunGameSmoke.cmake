# Check real startup and process success together. CTest's PASS_REGULAR_EXPRESSION
# alone would ignore a nonzero exit status after a matching startup message.
set(smoke_arguments "${SMOKE_ARGUMENT}")
if(NOT REQUIRE_VULKAN)
    list(PREPEND smoke_arguments --no-vulkan)
endif()

list(FIND smoke_arguments "--private-match-smoke" private_match_index)
if(REQUIRE_DEPLOYMENT)
    set(smoke_timeout 220)
elseif(NOT private_match_index EQUAL -1)
    set(smoke_timeout 140)
else()
    set(smoke_timeout 110)
endif()
execute_process(
    COMMAND "${GAME_EXECUTABLE}" ${smoke_arguments}
    RESULT_VARIABLE smoke_result
    OUTPUT_VARIABLE smoke_output
    ERROR_VARIABLE smoke_error
    TIMEOUT ${smoke_timeout}
)
string(CONCAT smoke_output "${smoke_output}" "${smoke_error}")
message("${smoke_output}")

if(NOT smoke_result STREQUAL "0")
    message(FATAL_ERROR "Game smoke process failed: ${smoke_result}")
endif()
if(NOT smoke_output MATCHES "Asset catalog loaded: [1-9][0-9]* assets" OR
   NOT smoke_output MATCHES "Application shutdown: nemisis_game")
    message(FATAL_ERROR "Game smoke did not complete startup, asset loading and shutdown")
endif()
if(smoke_output MATCHES "Initial config load failed|Dev asset binding failed|Dev mesh resource missing|Dev mesh resource registration failed")
    message(FATAL_ERROR "Game smoke reported missing or invalid runtime data")
endif()
if(REQUIRE_DEPLOYMENT AND NOT smoke_output MATCHES
    "Deployment smoke complete: loading_frames=[1-9][0-9]* worker_frames=([2-9]|[1-9][0-9]+) cancelled=1 range_only_deferred=1 switched=1 returned=1 map=outer_facility")
    message(FATAL_ERROR "Deployment smoke requires rendered worker frames, cancellation and both map transitions")
endif()
if(REQUIRE_VULKAN AND NOT smoke_output MATCHES "Vulkan backend active:")
    message(FATAL_ERROR "Graphics smoke requires an active Vulkan backend; headless/null fallback is not graphics validation")
endif()

if(NOT private_match_index EQUAL -1)
    if(smoke_output MATCHES "Map resources ready: firing_range")
        message(FATAL_ERROR "Private play loaded unrelated training scenery")
    endif()
    foreach(expected IN ITEMS "PRIVATE_MATCH_MENU submitted=" "Map resources ready: nysa"
            "PRIVATE_MATCH_PLAY map=nysa tick=[0-9]+ remote=3 bot_hits=[1-9][0-9]*"
            "PRIVATE_MATCH_EXIT menu=1 active_sessions=0 active_remote_meshes=0")
        if(NOT smoke_output MATCHES "${expected}")
            message(FATAL_ERROR "Private match smoke did not reach ${expected}")
        endif()
    endforeach()
endif()

list(FIND smoke_arguments "--menu-flow-smoke-test" menu_flow_index)
if(NOT menu_flow_index EQUAL -1)
    string(REGEX MATCH "Launch profile:[^\r\n]*" launch_profile "${smoke_output}")
    if(NOT launch_profile MATCHES " start_screen=menu( |$)" OR
       NOT launch_profile MATCHES " lock_dev_range=false( |$)")
        message(FATAL_ERROR "Menu smoke requires an unlocked main-menu launch. Observed ${launch_profile}")
    endif()
    foreach(expected IN ITEMS "main_menu/settings"
            "Map resources ready: outer_facility" "Map resources ready: firing_range"
            "Entered playable map: outer_facility_01" "Entered playable map: dev_range_greybox_01" "main_menu/return")
        string(FIND "${smoke_output}" "${expected}" marker)
        if(marker EQUAL -1)
            message(FATAL_ERROR "Menu flow did not reach ${expected}")
        endif()
    endforeach()
endif()

if(REQUIRE_PHYSICS_PROPS AND NOT smoke_output MATCHES "Dev Range rigid-body fixture: ticks=[1-9][0-9]* dynamic_props=6")
    message(FATAL_ERROR "Physics smoke requires actual game-owned fixed-tick rigid-body updates")
endif()

if(REQUIRE_HAND_IK)
    if(NOT smoke_output MATCHES "Hand IK frames: applied=([1-9][0-9]*) samples=([1-9][0-9]*) skins=([1-9][0-9]*) vertex_updates=([1-9][0-9]*) invalid=0 unreachable=0")
        message(FATAL_ERROR "Opt-in hand IK smoke did not apply valid reachable constraints")
    endif()
    if(NOT CMAKE_MATCH_1 STREQUAL CMAKE_MATCH_2 OR NOT CMAKE_MATCH_2 STREQUAL CMAKE_MATCH_3 OR NOT CMAKE_MATCH_3 STREQUAL CMAKE_MATCH_4)
        message(FATAL_ERROR "Hand IK smoke must sample, constrain, skin and submit one accepted vertex update per pose")
    endif()
endif()

if(REQUIRE_PROJECT_FPS)
    if(smoke_output MATCHES "Skeletal asset ready: id=chr_project_male1 ")
        message(FATAL_ERROR "Project preview initialized an unused second full-body animator")
    endif()
    if(NOT smoke_output MATCHES "Project FPS preview loaded: body=chr_project_male1_fp_body_preview arms=chr_project_male1_fp_arms_preview vertices=50068")
        message(FATAL_ERROR "Preview did not load the actual Project subsets")
    endif()
    if(NOT smoke_output MATCHES "Project FPS preview frames: body_samples=([1-9][0-9]*) body_skins=([1-9][0-9]*) body_updates=([1-9][0-9]*) arms_samples=([1-9][0-9]*) arms_skins=([1-9][0-9]*) arms_updates=([1-9][0-9]*) world_updates=0 submitted_body=1 submitted_arms=1")
        message(FATAL_ERROR "Preview did not animate/update/submit both Project meshes without hidden full-body updates")
    endif()
    if(NOT CMAKE_MATCH_1 STREQUAL CMAKE_MATCH_2 OR NOT CMAKE_MATCH_2 STREQUAL CMAKE_MATCH_3 OR
       NOT CMAKE_MATCH_3 STREQUAL CMAKE_MATCH_4 OR NOT CMAKE_MATCH_4 STREQUAL CMAKE_MATCH_5 OR
       NOT CMAKE_MATCH_5 STREQUAL CMAKE_MATCH_6)
        message(FATAL_ERROR "Each visible pose must be sampled, skinned and uploaded once per subset")
    endif()
    set(sampled_poses "${CMAKE_MATCH_1}")
    if(NOT smoke_output MATCHES "logical_pose_owners=1 rendered_frames=([1-9][0-9]*)")
        message(FATAL_ERROR "Preview did not report its rendered frame count")
    endif()
    if(sampled_poses GREATER CMAKE_MATCH_1)
        message(FATAL_ERROR "Catch-up ticks generated more skinned poses than rendered frames")
    endif()
endif()
