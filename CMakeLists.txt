cmake_minimum_required(VERSION 3.14.0)
project(Emu68rom VERSION 1.2.0)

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
target_include_directories(Emu68rom PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(Emu68rom PRIVATE -Os -m68040 -msmall-code -mpcrel -mregparm=4 -fomit-frame-pointer)
target_compile_definitions(Emu68rom PRIVATE VERSION_STRING="${VERSTRING}")

set_target_properties(Emu68rom PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
