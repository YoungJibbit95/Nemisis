if(STAGE_PYTHON)
    execute_process(COMMAND "${STAGE_PYTHON}" -I -B "${CMAKE_CURRENT_LIST_DIR}/stage_runtime.py"
                    "${SOURCE}" "${DEST}" COMMAND_ERROR_IS_FATAL ANY)
    return()
endif()

# Keep a local playtest's saved settings across rebuilds.
file(COPY "${SOURCE}/configs" DESTINATION "${DEST}" PATTERN "user" EXCLUDE)
# The runtime consumes cooked meshes and sidecars. Blender sources stay in the checkout.
file(COPY "${SOURCE}/assets" DESTINATION "${DEST}" PATTERN "source" EXCLUDE PATTERN "briefs" EXCLUDE)
# These catalog surfaces are already runtime JPEGs despite their source/ path.
# Stage only the two texture sets, without copying Blender or source mesh data.
foreach(surface_set IN ITEMS lore_surfaces lore_industrial)
    file(COPY "${SOURCE}/assets/source/textures/${surface_set}"
         DESTINATION "${DEST}/assets/source/textures"
         FILES_MATCHING PATTERN "*.jpg")
endforeach()
