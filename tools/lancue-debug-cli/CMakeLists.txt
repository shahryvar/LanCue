add_executable(lancue-debug-cli
    main.cpp
)

target_link_libraries(lancue-debug-cli
    PRIVATE
        core-lib
)

set_target_properties(lancue-debug-cli PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${LANCUE_RUNTIME_DIR}")
