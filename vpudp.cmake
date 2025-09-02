###########################################################

message("[BuildInfo] VPU_ARCH : $ENV{ARCH}")
message("[BuildInfo] OS : $ENV{OS}")
set(VPU_ARCH $ENV{ARCH})
set(OS $ENV{OS})

string(REPLACE "." ";" KERNER_VERSION_LIST $ENV{KERNEL_VERSION})
list(LENGTH KERNER_VERSION_LIST len)
list(GET KERNER_VERSION_LIST 0 KERNER_VERSION_MAIN)
list(GET KERNER_VERSION_LIST 1 KERNER_VERSION_MINOR)
list(GET KERNER_VERSION_LIST 2 KERNER_VERSION_REVISION)

set(KERNEL_VERSION "v${KERNER_VERSION_MAIN}_${KERNER_VERSION_MINOR}")
set(KERNEL_NUMBER  "${KERNER_VERSION_MAIN}.${KERNER_VERSION_MINOR}")
message("[BuildInfo] KERNEL_VERSION : ${KERNEL_VERSION}")

set(LIB_VERSION_STR "${VPU_ARCH}_${KERNEL_VERSION}")

set(USE_CLANG "")

set(VPU_CFI_FLAG false)

############################################################
#VPU_AUTOCONFIG_FLAG
#    true : include(default)
#    false : not include for k5.4
############################################################
set(VPU_AUTOCONFIG_FLAG true)
if(${KERNEL_NUMBER} VERSION_GREATER_EQUAL 5.4)
    message("[BuildInfo] VPU_AUTOCONFIG_FLAG set to false")
    set(VPU_AUTOCONFIG_FLAG false)
endif()

############################################################
#VPU_PROCFS_FLAG
#    true : enabled for kernel version more then 4.14
#    false: disable
set(VPU_PROCFS_FLAG false)
if(${KERNEL_NUMBER} VERSION_GREATER_EQUAL 4.14)
    message("[BuildInfo] VPU_PROCFS_FLAG pass the condition that greater equal v4_14")
    set(VPU_PROCFS_FLAG true)
endif()

############################################################
#Select options
set(DESC_VPU_DRV_CFLAGS "${DESC_VPU_DRV_CFLAGS} -DCONF_TCC_VPU_EXIT_VPU")

if(${OS} MATCHES "linux")
    message("[BuildInfo] DCONFIG_VPU_ALIGN_WITH_PAGE_SIZE")
    set(DESC_VPU_DRV_CFLAGS "${DESC_VPU_DRV_CFLAGS} -DCONFIG_VPU_ALIGN_WITH_PAGE_SIZE")
endif()

############################################################

if(NOT ${VPU_AUTOCONFIG_FLAG})
    set(DESC_VPU_DRV_CFLAGS "${DESC_VPU_DRV_CFLAGS} -DCONFIG_VPU_UNUSE_AUTOCONFIG")
endif()

if(${VPU_PROCFS_FLAG})
    set(DESC_VPU_DRV_CFLAGS "${DESC_VPU_DRV_CFLAGS} -DCONFIG_VPU_PROCFS")
endif()

set(DESC_CFLAGS "-DTELECHIPS")
set(DESC_CFLAGS "${DESC_CFLAGS} ${DESC_VPU_DRV_CFLAGS}")

# Define a function to append LIB_VERSION to DESC_CFLAGS
function(add_lib_version_to_cflags lib_version)
    # Escape double quotes and append to DESC_CFLAGS
    set(DESC_CFLAGS "${DESC_CFLAGS} -DLIB_VERSION=\\\"${LIB_VER}\\\"" PARENT_SCOPE)
    # Print the updated DESC_CFLAGS for debugging
    message("[Debug] Updated DESC_CFLAGS: ${DESC_CFLAGS}")
endfunction()

