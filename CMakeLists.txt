cmake_minimum_required(VERSION 3.26)
set(CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake/")
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(PROJECT_VERSION "1.0.0.0" CACHE STRING "Project version")
set(PLUGIN "zMiniPlugs" CACHE STRING "Plugin selected for this build")
set(PLUGIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/Plugins/${PLUGIN}")
if (NOT EXISTS "${PLUGIN_DIR}/Plugin.ipp")
	message(FATAL_ERROR "Unknown or incomplete plugin '${PLUGIN}'. Expected: ${PLUGIN_DIR}/Plugin.ipp")
endif()
if (NOT EXISTS "${PLUGIN_DIR}/Plugin.cmake")
	message(FATAL_ERROR "Plugin '${PLUGIN}' is missing Plugin.cmake engine support metadata.")
endif()
include("${PLUGIN_DIR}/Plugin.cmake")
if (NOT DEFINED PLUGIN_SUPPORTED_ENGINES OR NOT PLUGIN_SUPPORTED_ENGINES)
	message(FATAL_ERROR "Plugin '${PLUGIN}' must define PLUGIN_SUPPORTED_ENGINES in Plugin.cmake.")
endif()
foreach(supported_engine IN LISTS PLUGIN_SUPPORTED_ENGINES)
	if (NOT supported_engine STREQUAL "G1" AND NOT supported_engine STREQUAL "G2A")
		message(FATAL_ERROR "Plugin '${PLUGIN}' declares unsupported engine '${supported_engine}'. Allowed values: G1, G2A.")
	endif()
endforeach()
if (NOT GOTHIC_API_G1 AND NOT GOTHIC_API_G2A)
	message(FATAL_ERROR "Select at least one supported engine: G1 or G2A.")
endif()
if (GOTHIC_API_G1 AND GOTHIC_API_G2A)
	set(PLUGIN_SELECTED_ENGINE "M2")
elseif (GOTHIC_API_G1)
	set(PLUGIN_SELECTED_ENGINE "G1")
else()
	set(PLUGIN_SELECTED_ENGINE "G2A")
endif()
if (PLUGIN_SELECTED_ENGINE STREQUAL "M2")
	if (NOT "G1" IN_LIST PLUGIN_SUPPORTED_ENGINES OR NOT "G2A" IN_LIST PLUGIN_SUPPORTED_ENGINES)
		message(FATAL_ERROR "Plugin '${PLUGIN}' does not support M2. M2 requires both G1 and G2A support. Supported engines: ${PLUGIN_SUPPORTED_ENGINES}.")
	endif()
elseif (NOT PLUGIN_SELECTED_ENGINE IN_LIST PLUGIN_SUPPORTED_ENGINES)
	message(FATAL_ERROR "Plugin '${PLUGIN}' does not support ${PLUGIN_SELECTED_ENGINE}. Supported engines: ${PLUGIN_SUPPORTED_ENGINES}.")
endif()

include(target_add_versioninfo)
include(generate_ipp_translation_units)
project(${PLUGIN} DESCRIPTION "Union plugin for Gothic Games" VERSION ${PROJECT_VERSION})
if (NOT PROJECT_VERSION_PATCH)
	set(PROJECT_VERSION_PATCH 0)
endif()
if (NOT PROJECT_VERSION_TWEAK)
	set(PROJECT_VERSION_TWEAK 0)
endif()
if (GOTHIC_API_G1A OR GOTHIC_API_G2)
	message(FATAL_ERROR "This builder supports only Gothic I Classic (G1) and Gothic II Addon (G2A).")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(GENERATE_UNION_API_DLL "Build and link the dynamic Union API runtime" ON)
option(GENERATE_VDF "Generate a VDF package" OFF)
if (GENERATE_UNION_API_DLL AND NOT GENERATE_VDF)
	message(STATUS "UnionAPI.dll is a runtime dependency supplied by the installed Union Framework.")
endif()
set(IPP_FILES "${PLUGIN_DIR}/Plugin.ipp")
file(GLOB_RECURSE SRC CONFIGURE_DEPENDS "src/*.cpp")
generate_ipp_translation_units(INPUT ${IPP_FILES} OUTPUT IPP_TRANSLATION_UNITS)
# HookSpace resolves signatures through the Framework API. Names.txt is not embedded.
add_library(${CMAKE_PROJECT_NAME} SHARED)
target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${SRC} ${IPP_TRANSLATION_UNITS})
if (GOTHIC_API_G1 AND GOTHIC_API_G2A)
	set(PLUGIN_ENGINE_SUFFIX "")
elseif (GOTHIC_API_G1)
	set(PLUGIN_ENGINE_SUFFIX "_G1")
else()
	set(PLUGIN_ENGINE_SUFFIX "_G2A")
endif()
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME "${PLUGIN}${PLUGIN_ENGINE_SUFFIX}")
target_precompile_headers(${CMAKE_PROJECT_NAME} PRIVATE <Union/Hook.h> <ZenGin/zGothicAPI.h> <gothic_intrusive_ptr.hpp>)
target_include_directories(${CMAKE_PROJECT_NAME}
	INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include"
	PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${PLUGIN_DIR}"
)
target_include_directories(${CMAKE_PROJECT_NAME} BEFORE PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/userapi")
target_add_versioninfo(${CMAKE_PROJECT_NAME}
	VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}.${PROJECT_VERSION_TWEAK}"
	COMPANY_NAME "Gothic Community"
	PRODUCT_NAME "${CMAKE_PROJECT_NAME}"
)
foreach(plugin_resource Plugin.d Plugin_Game.d Plugin.ini)
	if (EXISTS "${PLUGIN_DIR}/${plugin_resource}")
		if (plugin_resource STREQUAL "Plugin.d")
			set(plugin_output "${PLUGIN}.d")
		elseif (plugin_resource STREQUAL "Plugin_Game.d")
			set(plugin_output "${PLUGIN}_Game.d")
		else()
			set(plugin_output "${PLUGIN}.ini")
		endif()
		add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PLUGIN_DIR}/${plugin_resource}" "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/${plugin_output}"
		)
	endif()
endforeach()
if (GENERATE_VDF)
	set(VDF_DIR "${PROJECT_SOURCE_DIR}/vdf/")
	set(VDF_BUILD_DIR "${CMAKE_BINARY_DIR}/vdf/")
	set(VDF_BUILD_AUTORUN_DIR "${VDF_BUILD_DIR}System/Autorun/")
	set(VDF_BUILD_SYSTEM_DIR "${VDF_BUILD_DIR}System/")
	file(COPY "${VDF_DIR}" DESTINATION "${VDF_BUILD_DIR}" FOLLOW_SYMLINK_CHAIN)
	set(VDF_BUILD_VM_FILE "${VDF_BUILD_DIR}build.vm")
	configure_file("${VDF_DIR}build.vm" "${VDF_BUILD_VM_FILE}")
	set(VDF_OUTPUT_FILE "${VDF_BUILD_DIR}${PLUGIN}${PLUGIN_ENGINE_SUFFIX}.vdf")
	if (GENERATE_UNION_API_DLL)
		add_custom_target(copy_union_api_dll ALL
			COMMAND ${CMAKE_COMMAND} -E make_directory "${VDF_BUILD_AUTORUN_DIR}"
			COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:union_api_dll>" "${VDF_BUILD_AUTORUN_DIR}"
			COMMAND ${CMAKE_COMMAND} -E echo "[Post Build] $<TARGET_FILE_NAME:union_api_dll> copied to: ${VDF_BUILD_AUTORUN_DIR}"
			DEPENDS union_api_dll
		)
	endif()
	add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "${VDF_BUILD_AUTORUN_DIR}"
		COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>" "${VDF_BUILD_AUTORUN_DIR}"
		COMMAND ${CMAKE_COMMAND} -E echo "[Post Build] $<TARGET_FILE_NAME:${CMAKE_PROJECT_NAME}> copied to: ${VDF_BUILD_AUTORUN_DIR}"
	)
	foreach(plugin_resource Plugin.d Plugin_Game.d Plugin.ini)
		if (EXISTS "${PLUGIN_DIR}/${plugin_resource}")
			if (plugin_resource STREQUAL "Plugin.d")
				set(plugin_vdf_dir "${VDF_BUILD_AUTORUN_DIR}")
				set(plugin_vdf_name "${PLUGIN}.d")
			elseif (plugin_resource STREQUAL "Plugin_Game.d")
				set(plugin_vdf_dir "${VDF_BUILD_AUTORUN_DIR}")
				set(plugin_vdf_name "${PLUGIN}_Game.d")
			else()
				set(plugin_vdf_dir "${VDF_BUILD_SYSTEM_DIR}")
				set(plugin_vdf_name "${PLUGIN}.ini")
			endif()
			add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E make_directory "${plugin_vdf_dir}"
				COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PLUGIN_DIR}/${plugin_resource}" "${plugin_vdf_dir}${plugin_vdf_name}"
			)
		endif()
	endforeach()
	add_custom_target(build_vdf ALL
		COMMAND ${CMAKE_COMMAND} -E echo "[VDF] Building ${PLUGIN}${PLUGIN_ENGINE_SUFFIX}.vdf ..."
		COMMAND ${CMAKE_COMMAND} "-DVDF_EXECUTABLE=${VDF_BUILD_DIR}/GothicVDFS.exe" "-DVDF_SCRIPT=${VDF_BUILD_VM_FILE}" "-DVDF_OUTPUT=${VDF_OUTPUT_FILE}" "-DVDF_WORKING_DIRECTORY=${VDF_BUILD_DIR}" -P "${CMAKE_SOURCE_DIR}/cmake/run_gothic_vdfs.cmake"
		COMMAND ${CMAKE_COMMAND} -E echo "[VDF] ${PLUGIN}${PLUGIN_ENGINE_SUFFIX}.vdf build successfully!"
		WORKING_DIRECTORY "${VDF_BUILD_DIR}"
		DEPENDS ${CMAKE_PROJECT_NAME}
	)
	if (GENERATE_UNION_API_DLL)
		add_dependencies(build_vdf copy_union_api_dll)
	endif()
endif()
add_subdirectory(dependencies)
