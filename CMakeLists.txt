cmake_minimum_required(VERSION 3.26)

set(CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake/")
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(PROJECT_VERSION "1.0.0.0" CACHE STRING "Project version")
set(PLUGIN "zMiniPlugs" CACHE STRING "Plugin selected for this build")
set(PLUGIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/Plugins/${PLUGIN}")

if (NOT EXISTS "${PLUGIN_DIR}/Plugin.ipp")
	message(FATAL_ERROR "Unknown or incomplete plugin '${PLUGIN}'. Expected: ${PLUGIN_DIR}/Plugin.ipp")
endif()

include(target_add_versioninfo)
include(generate_ipp_translation_units)
include(configure_msvc_wine_intellisense)

project(${PLUGIN}
	DESCRIPTION "Union plugin for Gothic Games"
	VERSION ${PROJECT_VERSION}
)

if (WIN32)
	enable_language(RC)
endif()

if (NOT PROJECT_VERSION_PATCH)
	set(PROJECT_VERSION_PATCH 0)
endif()

if (NOT PROJECT_VERSION_TWEAK)
	set(PROJECT_VERSION_TWEAK 0)
endif()

if (GOTHIC_API_G1A OR GOTHIC_API_G2)
	message(FATAL_ERROR "This builder supports only Gothic I Classic (G1) and Gothic II Addon (G2A).")
endif()

if (NOT GOTHIC_API_G1 AND NOT GOTHIC_API_G2A)
	message(FATAL_ERROR "Select at least one supported engine: G1 or G2A.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Keep Union API dynamically linked, matching the recommended Framework setup.
# The installed Union runtime supplies UnionAPI.dll; build artifacts stay limited to plugin files.
option(GENERATE_UNION_API_DLL "Build and link the dynamic Union API runtime" ON)

# VDF packaging is optional. The normal workflow publishes the plugin DLL and sidecar files.
option(GENERATE_VDF "Generate a VDF package" OFF)

if (GENERATE_UNION_API_DLL AND NOT GENERATE_VDF)
	message(STATUS "UnionAPI.dll is a runtime dependency supplied by the installed Union Framework.")
endif()

set(IPP_FILES "${PLUGIN_DIR}/Plugin.ipp")

file(GLOB_RECURSE SRC CONFIGURE_DEPENDS
	"src/*.cpp"
)

generate_ipp_translation_units(
	INPUT ${IPP_FILES}
	OUTPUT IPP_TRANSLATION_UNITS
)

# Convert the selected engines' Gothic Names.txt exports into Union signature
# tables and embed them in the plugin DLL. This keeps SIGNATURE_OF hooks
# self-contained: no loose signature files are needed beside the plugin.
find_program(POWERSHELL_EXECUTABLE NAMES pwsh powershell REQUIRED)

set(SIGNATURE_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated/signatures")
file(MAKE_DIRECTORY "${SIGNATURE_OUTPUT_DIR}")

set(SIGNATURE_RC_FILE "${CMAKE_CURRENT_BINARY_DIR}/generated/Signatures.rc")
set(SIGNATURE_RC_CONTENT "")

if (GOTHIC_API_G1)
	set(SIGNATURE_INPUT "${CMAKE_CURRENT_SOURCE_DIR}/dependencies/union/gothic-api/ZenGin/Gothic_I_Classic/Names.txt")
	set(SIGNATURE_OUTPUT "${SIGNATURE_OUTPUT_DIR}/Signatures_G1.tsv")
	if (NOT EXISTS "${SIGNATURE_INPUT}")
		message(FATAL_ERROR "Gothic API G1 Names.txt is missing. Initialize submodules recursively.")
	endif()
	execute_process(
		COMMAND "${POWERSHELL_EXECUTABLE}" -NoProfile -ExecutionPolicy Bypass
			-File "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Convert-Gothic-Names.ps1"
			-Filename "${SIGNATURE_INPUT}"
			-OutputFilename "${SIGNATURE_OUTPUT}"
		RESULT_VARIABLE SIGNATURE_RESULT
		ERROR_VARIABLE SIGNATURE_ERROR
	)
	if (NOT SIGNATURE_RESULT EQUAL 0 OR NOT EXISTS "${SIGNATURE_OUTPUT}")
		message(FATAL_ERROR "Failed to generate G1 signatures: ${SIGNATURE_ERROR}")
	endif()
	file(SIZE "${SIGNATURE_OUTPUT}" SIGNATURE_SIZE)
	if (SIGNATURE_SIZE LESS 1)
		message(FATAL_ERROR "Generated G1 signature table is empty.")
	endif()
	file(TO_CMAKE_PATH "${SIGNATURE_OUTPUT}" SIGNATURE_OUTPUT_RC)
	string(APPEND SIGNATURE_RC_CONTENT "101 \"TXT\" \"${SIGNATURE_OUTPUT_RC}\"\n")
endif()

if (GOTHIC_API_G2A)
	set(SIGNATURE_INPUT "${CMAKE_CURRENT_SOURCE_DIR}/dependencies/union/gothic-api/ZenGin/Gothic_II_Addon/Names.txt")
	set(SIGNATURE_OUTPUT "${SIGNATURE_OUTPUT_DIR}/Signatures_G2A.tsv")
	if (NOT EXISTS "${SIGNATURE_INPUT}")
		message(FATAL_ERROR "Gothic API G2A Names.txt is missing. Initialize submodules recursively.")
	endif()
	execute_process(
		COMMAND "${POWERSHELL_EXECUTABLE}" -NoProfile -ExecutionPolicy Bypass
			-File "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Convert-Gothic-Names.ps1"
			-Filename "${SIGNATURE_INPUT}"
			-OutputFilename "${SIGNATURE_OUTPUT}"
		RESULT_VARIABLE SIGNATURE_RESULT
		ERROR_VARIABLE SIGNATURE_ERROR
	)
	if (NOT SIGNATURE_RESULT EQUAL 0 OR NOT EXISTS "${SIGNATURE_OUTPUT}")
		message(FATAL_ERROR "Failed to generate G2A signatures: ${SIGNATURE_ERROR}")
	endif()
	file(SIZE "${SIGNATURE_OUTPUT}" SIGNATURE_SIZE)
	if (SIGNATURE_SIZE LESS 1)
		message(FATAL_ERROR "Generated G2A signature table is empty.")
	endif()
	file(TO_CMAKE_PATH "${SIGNATURE_OUTPUT}" SIGNATURE_OUTPUT_RC)
	string(APPEND SIGNATURE_RC_CONTENT "104 \"TXT\" \"${SIGNATURE_OUTPUT_RC}\"\n")
endif()

file(WRITE "${SIGNATURE_RC_FILE}" "${SIGNATURE_RC_CONTENT}")

add_library(${CMAKE_PROJECT_NAME} SHARED)

target_sources(${CMAKE_PROJECT_NAME}
	PRIVATE
		${SRC}
		${IPP_TRANSLATION_UNITS}
		${SIGNATURE_RC_FILE}
)

target_precompile_headers(${CMAKE_PROJECT_NAME}
	PRIVATE
		<Union/Hook.h>
		<ZenGin/zGothicAPI.h>
		<gothic_intrusive_ptr.hpp>
)

target_include_directories(${CMAKE_PROJECT_NAME}
	INTERFACE
		"${CMAKE_CURRENT_SOURCE_DIR}/include"
	PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/src"
		"${PLUGIN_DIR}"
)

target_include_directories(${CMAKE_PROJECT_NAME}
 	BEFORE PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/userapi"
)

target_add_versioninfo(${CMAKE_PROJECT_NAME}
	VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}.${PROJECT_VERSION_TWEAK}"
	COMPANY_NAME "Gothic Community"
	PRODUCT_NAME "${CMAKE_PROJECT_NAME}"
)

# Copy plugin-side Daedalus scripts and configuration next to the DLL.
foreach(plugin_resource Plugin.d Plugin.ini)
	if (EXISTS "${PLUGIN_DIR}/${plugin_resource}")
		add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
				"${PLUGIN_DIR}/${plugin_resource}"
				"$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/${plugin_resource}"
		)
	endif()
endforeach()

if (GENERATE_VDF)
	set(VDF_DIR "${PROJECT_SOURCE_DIR}/vdf/")
	set(VDF_BUILD_DIR "${CMAKE_BINARY_DIR}/vdf/")
	set(VDF_BUILD_AUTORUN_DIR "${VDF_BUILD_DIR}System/Autorun/")

	file(COPY "${VDF_DIR}" DESTINATION "${VDF_BUILD_DIR}" FOLLOW_SYMLINK_CHAIN)

	set(VDF_BUILD_VM_FILE "${VDF_BUILD_DIR}build.vm")
	configure_file("${VDF_DIR}build.vm" "${VDF_BUILD_VM_FILE}")
	set(VDF_OUTPUT_FILE "${VDF_BUILD_DIR}${CMAKE_PROJECT_NAME}.vdf")

	if (GENERATE_UNION_API_DLL)
		add_custom_target(copy_union_api_dll
			ALL
				COMMAND ${CMAKE_COMMAND} -E make_directory ${VDF_BUILD_AUTORUN_DIR}
				COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:union_api_dll> ${VDF_BUILD_AUTORUN_DIR}
				COMMAND ${CMAKE_COMMAND} -E echo "[Post Build] $<TARGET_FILE_NAME:union_api_dll> copied to: ${VDF_BUILD_AUTORUN_DIR}"
			DEPENDS union_api_dll
		)
	endif()

	add_custom_command(TARGET ${CMAKE_PROJECT_NAME}
		POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E make_directory ${VDF_BUILD_AUTORUN_DIR}
			COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${VDF_BUILD_AUTORUN_DIR}
			COMMAND ${CMAKE_COMMAND} -E echo "[Post Build] $<TARGET_FILE_NAME:${CMAKE_PROJECT_NAME}> copied to: ${VDF_BUILD_AUTORUN_DIR}")

	add_custom_target(build_vdf
		ALL
			COMMAND ${CMAKE_COMMAND} -E echo "[VDF] Building ${CMAKE_PROJECT_NAME}.vdf ..."
			COMMAND ${CMAKE_COMMAND}
				"-DVDF_EXECUTABLE=${VDF_BUILD_DIR}/GothicVDFS.exe"
				"-DVDF_SCRIPT=${VDF_BUILD_VM_FILE}"
				"-DVDF_OUTPUT=${VDF_OUTPUT_FILE}"
				"-DVDF_WORKING_DIRECTORY=${VDF_BUILD_DIR}"
				-P "${CMAKE_SOURCE_DIR}/cmake/run_gothic_vdfs.cmake"
			COMMAND ${CMAKE_COMMAND} -E echo "[VDF] ${CMAKE_PROJECT_NAME}.vdf build successfully!"
		WORKING_DIRECTORY "${VDF_BUILD_DIR}"
		DEPENDS ${CMAKE_PROJECT_NAME}
	)

	if(GENERATE_UNION_API_DLL)
		add_dependencies(build_vdf copy_union_api_dll)
	endif()
endif()

add_subdirectory(dependencies)

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_EXPORT_COMPILE_COMMANDS)
	configure_msvc_wine_intellisense(
		TARGET ${CMAKE_PROJECT_NAME}
		INPUT ${IPP_FILES}
	)
endif()