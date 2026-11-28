#[[*****************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
******************************************************************************]]

list(TRANSFORM CAST_LANE PREPEND "--" OUTPUT_VARIABLE CAST_LANGUAGE_LANE)

execute_process(COMMAND cast "${CMAKE_CURRENT_LIST_DIR}/language/core/cast/spell.md" ${CAST_LANGUAGE_LANE} ENCODING UTF-8 COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND cast "${CMAKE_CURRENT_LIST_DIR}/language/cLang/cast/spell.md" ${CAST_LANGUAGE_LANE} ENCODING UTF-8 COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND cast "${CMAKE_CURRENT_LIST_DIR}/language/page/cast/spell.md" ${CAST_LANGUAGE_LANE} ENCODING UTF-8 COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND cast "${CMAKE_CURRENT_LIST_DIR}/language/tokens/cast/spell.md" ${CAST_LANGUAGE_LANE} ENCODING UTF-8 COMMAND_ERROR_IS_FATAL ANY)
