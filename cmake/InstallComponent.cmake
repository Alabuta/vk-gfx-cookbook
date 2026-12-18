# Post-build `cmake --install` of one component, run by vkgc_install_chapter_target.
# The lock serializes chapters linked in parallel, which copy the same runtime DLLs.
# A failed install only warns: Windows locks an installed executable while it runs.

file(LOCK "${VKGC_BUILD_DIR}/install.lock")

execute_process(
    COMMAND "${CMAKE_COMMAND}" --install "${VKGC_BUILD_DIR}" --component "${VKGC_COMPONENT}"
    RESULT_VARIABLE result)

if (NOT result EQUAL 0)
    message(WARNING
            "vkgc: installing ${VKGC_COMPONENT} failed; is the installed executable running?")
endif ()
