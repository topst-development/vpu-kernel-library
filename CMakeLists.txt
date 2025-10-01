# Required minimum cmake version
cmake_minimum_required(VERSION 3.13)

###### Set project version
project(TCC_VPU)

# TODO: generate from Git tag
set(TCC_VPU_MAJOR_VERSION "1")
set(TCC_VPU_MINOR_VERSION "0")
set(TCC_VPU_PATCH_VERSION "0")

set(CHIPSET $ENV{CHIPSET})
set(KERNELHEADERS_DIR $ENV{KERNEL_BUILD_DIR})
set(ARM_ARCH_VER "ARMv8")

###### Include file to compile
include (${CMAKE_SOURCE_DIR}/vpudp.cmake)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${DESC_CFLAGS} -I${KERNELHEADERS_DIR}/include")

message("[BuildInfo] Chipset : ${CHIPSET}")
message("[BuildInfo] Kernel Dir : ${KERNELHEADERS_DIR}")


if(${CHIPSET} STREQUAL "tcc750x")
    add_subdirectory(vpu_hevc_enc)
elseif(${CHIPSET} STREQUAL "tcc805x")
    add_subdirectory(vpu_c7)
    add_subdirectory(vpu_4k_d2)
    add_subdirectory(vpu_hevc_enc)
else()
endif()
