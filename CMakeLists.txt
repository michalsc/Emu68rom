cmake_minimum_required(VERSION 3.14.0)
project(Emu68rom VERSION 1.1.0)

find_program(XXD xxd)

include(cmake/verstring.cmake)
get_verstring(VERSTRING)

set_source_files_properties(src/main.c PROPERTIES COMPILE_FLAGS -mno-pcrel)

add_executable(Emu68rom
    src/main.c
    src/init.c
)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -v -O binary "${CMAKE_CURRENT_BINARY_DIR}/Emu68rom" "${CMAKE_CURRENT_BINARY_DIR}/emu68rom.bin"
    COMMAND ${XXD} -i "emu68rom.bin" > "${CMAKE_CURRENT_BINARY_DIR}/emu68rom.h"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_options(Emu68rom PRIVATE -s -ffreestanding -nostdlib -nostartfiles -s -Wl,-e_rom_start -Wl,-T${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
target_compile_options(Emu68rom PRIVATE -Os -m68040 -msmall-code -mpcrel -mregparm=4 -fomit-frame-pointer)
target_compile_definitions(Emu68rom PRIVATE VERSION_STRING="${VERSTRING}")

add_subdirectory(devicetree.resource)
add_subdirectory(mailbox.resource)
add_subdirectory(unicam.resource)
add_subdirectory(68040.library)
add_subdirectory(brcm-sdhc.device)
add_subdirectory(brcm-emmc.device)
add_subdirectory(powerpc.library)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${XXD} -i devicetree.resource > "${CMAKE_CURRENT_BINARY_DIR}/devicetree.resource.h"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:devicetree.resource>
)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${XXD} -i mailbox.resource > "${CMAKE_CURRENT_BINARY_DIR}/mailbox.resource.h"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:mailbox.resource>
)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${XXD} -i unicam.resource > "${CMAKE_CURRENT_BINARY_DIR}/unicam.resource.h"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:unicam.resource>
)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${XXD} -i 68040.library > "${CMAKE_CURRENT_BINARY_DIR}/68040.library.h"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:68040.library>
)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${XXD} -i brcm-emmc.device > "${CMAKE_CURRENT_BINARY_DIR}/brcm-emmc.device.h"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:brcm-emmc.device>
)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${XXD} -i brcm-sdhc.device > "${CMAKE_CURRENT_BINARY_DIR}/brcm-sdhc.device.h"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:brcm-sdhc.device>
)

add_custom_command(
    TARGET Emu68rom POST_BUILD
    COMMAND ${XXD} -i powerpc.library > "${CMAKE_CURRENT_BINARY_DIR}/powerpc.library.h"
    WORKING_DIRECTORY $<TARGET_FILE_DIR:powerpc.library>
)

add_dependencies(Emu68rom 
    devicetree.resource 
    mailbox.resource
    unicam.resource
    68040.library
    brcm-sdhc.device
    brcm-emmc.device
    powerpc.library
)

set_target_properties(Emu68rom PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
