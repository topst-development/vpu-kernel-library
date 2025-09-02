# Required minimum CMake version
cmake_minimum_required(VERSION 3.13)

set(MODULE "vpu_hevc_enc")
set(OUTPUT_DRIVER "vpu_hevc_enc_lib")

# Check for BUILD_OUTPUT environment variable
if(DEFINED ENV{BUILD_OUTPUT})
    set(BUILD_OUTPUT_DIR $ENV{BUILD_OUTPUT})
elseif(DEFINED ENV{KERNEL_BUILD_DIR})
    set(BUILD_OUTPUT_DIR $ENV{KERNEL_BUILD_DIR})
else()
    set(BUILD_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR})
endif()

message("[BuildInfo] Output Directory: ${BUILD_OUTPUT_DIR}")

# Set the library name based on kernel version and VPU_CFI_FLAG
if(${KERNEL_NUMBER} VERSION_GREATER_EQUAL 5.4)
if (${VPU_CFI_FLAG})
    set(LIBS "lib_HEVC_E3_CODEC_${VPU_ARCH}${USE_CLANG}.lo")
else()
    set(LIBS "lib_HEVC_E3_CODEC_${VPU_ARCH}${USE_CLANG}.o")
endif()
else()
    set(LIBS "lib_HEVC_E3_CODEC_${VPU_ARCH}${USE_CLANG}.lo")
endif()

# Calculate the length of the CHIPSET and validate it
string(LENGTH ${CHIPSET} CHIPSET_LEN)
message("CHIPSET_LEN: ${CHIPSET_LEN}")

if (CHIPSET_LEN GREATER 1)
    # Convert all but the last character of CHIPSET to uppercase
    math(EXPR LAST_INDEX "${CHIPSET_LEN} - 1")
    string(SUBSTRING ${CHIPSET} 0 ${LAST_INDEX} PREFIX)
    message("PREFIX: ${PREFIX}")
    string(TOUPPER ${PREFIX} UPPER_PREFIX)
    message("UPPER_PREFIX: ${UPPER_PREFIX}")

    # Extract the last character and keep it lowercase
    string(SUBSTRING ${CHIPSET} ${LAST_INDEX} 1 LAST_CHAR)
    message("LAST_CHAR: ${LAST_CHAR}")

    # Generate the final CHIPSET_FAMILY
    set(CHIPSET_FAMILY "${UPPER_PREFIX}${LAST_CHAR}")
else()
    message(FATAL_ERROR "Invalid CHIPSET: ${CHIPSET}")
endif()

# Print the final CHIPSET_FAMILY
message("[BuildInfo] CHIPSET_FAMILY : ${CHIPSET_FAMILY}")

# Convert OS to uppercase for consistency
string(TOUPPER ${OS} UPPER_OS)

# Set ARCH_NAME to represent bit width (32-bit or 64-bit)
if (${VPU_ARCH} STREQUAL "arm64")
    set(ARM_MODE "AARCH64")
elseif(${VPU_ARCH} STREQUAL "arm")
    set(ARM_MODE "AARCH32")
else()
    set(ARM_MODE "UNKNOWN")
    message(FATAL_ERROR "Unsupported VPU_ARCH: ${VPU_ARCH}")
endif()

if(NOT DEFINED TOPST AND DEFINED ENV{TOPST})
    set(TOPST "$ENV{TOPST}")
endif()

set(KCONFIG_FILE "${BUILD_OUTPUT_DIR}/.config")

if(EXISTS "${KCONFIG_FILE}")
    file(STRINGS "${KCONFIG_FILE}" _topst_line REGEX "^CONFIG_TOPST=y$")

    if(_topst_line)
        set(TOPST_SDK "_TOPST" CACHE STRING "SDK suffix when TOPST=y" FORCE)
    else()
        message(STATUS "CONFIG_TOPST is not enabled in kernel .config")
    endif()
else()
    message(FATAL_ERROR ".config not found at: ${KCONFIG_FILE}")
endif()

# Find the .a file with the version pattern in the current directory
file(GLOB LIB_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.a")

set(LIB_VER "")
foreach(LIB_FILE ${LIB_FILES})
    # Extract version number using regex pattern (e.g., V5.1.0.5)
    string(REGEX MATCH "V[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+" MATCHED_VER ${LIB_FILE})

    # If a version was found, set LIB_VER and break the loop
    if (MATCHED_VER)
        set(LIB_VER ${MATCHED_VER})
        break()
    endif()
endforeach()

# Check if LIB_VER was successfully extracted
if (NOT LIB_VER)
    message(FATAL_ERROR "No valid version found in .a files in the current directory.")
endif()

# Output build information
message("[BuildInfo] OS       : ${OS}")
message("[BuildInfo] ARM_MODE : ${VPU_ARCH}")
message("[BuildInfo] CHIPSET  : ${CHIPSET_FAMILY}")
message("[BuildInfo] ARM_ARCH : ${ARM_ARCH_VER}")
message("[BuildInfo] LIB_VER  : ${LIB_VER}")

# Set LIBS_FROM using the extracted LIB_VER
set(LIBS_FROM "lib${CHIPSET_FAMILY}_HEVC_E3_${ARM_ARCH_VER}_${ARM_MODE}_${UPPER_OS}${TOPST_SDK}_${LIB_VER}.a")

add_lib_version_to_cflags("${LIB_VER}")

# Copy the library from source to destination
message(STATUS "copy: from ${LIBS_FROM} to ${CMAKE_CURRENT_BINARY_DIR}/${LIBS}")
configure_file(${LIBS_FROM} ${CMAKE_CURRENT_BINARY_DIR}/${LIBS} COPYONLY)


# Write the Kbuild configuration in the binary directory
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/Kbuild "obj-m := ${OUTPUT_DRIVER}.o\n")
file(APPEND ${CMAKE_CURRENT_BINARY_DIR}/Kbuild "${OUTPUT_DRIVER}-objs := ${MODULE}.o ${LIBS}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/.${LIBS}.cmd "")

# Copy source files to the binary directory for building
set(SRC_FILES ${MODULE}.c)
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/${SRC_FILES} DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

# Define the KBUILD command
set(KBUILD_CMD ${CMAKE_MAKE_PROGRAM} EXTRA_CFLAGS=${DESC_CFLAGS} -C ${KERNELHEADERS_DIR} M=${CMAKE_CURRENT_BINARY_DIR} modules )
message("[MakeInfo] ${KBUILD_CMD}")

# Define custom commands and targets for building the kernel module
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${OUTPUT_DRIVER}.ko"
    COMMAND ${KBUILD_CMD}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DEPENDS ${SRC_FILES} ${CMAKE_CURRENT_BINARY_DIR}/Kbuild
    VERBATIM)

# Create custom target
add_custom_target(${MODULE} ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${OUTPUT_DRIVER}.ko")
add_custom_target(${MODULE}-clean COMMAND ${KBUILD_CMD} clean)

# Copy the built .ko file to BUILD_OUTPUT_DIR
add_custom_command(TARGET ${MODULE} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/${OUTPUT_DRIVER}.ko ${BUILD_OUTPUT_DIR}/${OUTPUT_DRIVER}.ko
)