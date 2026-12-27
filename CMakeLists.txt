prepare_source(emu2 dmsc/emu2 9d8698d06e67359bc8b230c2d19d5b1503e60819 src/voodoo3.c emu2.patch)
option(TRACE_DOSX "Send verbose DOSX and XMS traces to the serial console" OFF)
file(GLOB EMU2_SOURCES CONFIGURE_DEPENDS "upstream/src/*.c")
add_library(emu2 OBJECT src/jit.c ${EMU2_SOURCES})
target_link_libraries(emu2 PRIVATE kernel_platform)
target_compile_definitions(emu2 PRIVATE TRACE_DOSX=$<BOOL:${TRACE_DOSX}>)
set_source_files_properties(src/jit.c upstream/src/keyb.c PROPERTIES COMPILE_OPTIONS "-Os")
set_source_files_properties(upstream/src/cpu.c upstream/src/video.c
    upstream/src/voodoo3.c upstream/src/dosnames.c PROPERTIES COMPILE_OPTIONS "-O2")
