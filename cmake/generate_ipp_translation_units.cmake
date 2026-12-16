function(generate_ipp_translation_units)
    cmake_parse_arguments(ARG "" "OUTPUT" "INPUT" ${ARGN})

    if (NOT DEFINED ARG_INPUT)
        message(SEND_ERROR "generate_ipp_translation_units function requires INPUT argument")
        return()
    endif()

    if (NOT DEFINED ARG_OUTPUT)
        message(SEND_ERROR "generate_ipp_translation_units function requires OUTPUT argument")
        return()
    endif()

    set(ipp_translation_units "")
    set(GENERATED_IPP_DIR "${CMAKE_CURRENT_BINARY_DIR}/src/generated_ipp")

    file(REMOVE_RECURSE "${GENERATED_IPP_DIR}")

    foreach(ipp IN LISTS ARG_INPUT)
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/src" "" filepath "${ipp}")
        cmake_path(GET filepath PARENT_PATH relative_dir)
        cmake_path(GET filepath STEM filename_no_ext)

        if(relative_dir STREQUAL "/")
            set(platform_filepath_no_ext "/${filename_no_ext}")
        else()
            set(platform_filepath_no_ext "${relative_dir}/${filename_no_ext}")
        endif()

        set(out "${GENERATED_IPP_DIR}/${platform_filepath_no_ext}.cpp")
        file(RELATIVE_PATH IppFile "${CMAKE_CURRENT_SOURCE_DIR}/src/" "${ipp}")

        configure_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/src/IppFileTemplate.in"
            "${out}"
            @ONLY
        )

        list(APPEND ipp_translation_units "${out}")
    endforeach()

    set(${ARG_OUTPUT} ${ipp_translation_units} PARENT_SCOPE)
endfunction()
