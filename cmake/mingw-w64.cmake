# Cross-compile for 64-bit Windows from Linux with a MinGW-w64 toolchain
# (llvm-mingw, or the distribution's mingw-w64 package).
#
# The compilers are looked up in $LLVM_MINGW_ROOT/bin, ~/.local/opt/llvm-mingw/bin
# and then PATH.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(_triple x86_64-w64-mingw32)
set(_hints "$ENV{LLVM_MINGW_ROOT}/bin" "$ENV{HOME}/.local/opt/llvm-mingw/bin")

find_program(CMAKE_C_COMPILER NAMES ${_triple}-clang ${_triple}-gcc HINTS ${_hints} REQUIRED)
find_program(CMAKE_CXX_COMPILER NAMES ${_triple}-clang++ ${_triple}-g++ HINTS ${_hints} REQUIRED)
find_program(CMAKE_RC_COMPILER NAMES ${_triple}-windres HINTS ${_hints} REQUIRED)

# Search headers and libraries in the target sysroot only, programs on the host.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Lets ctest run the Windows test binaries when Wine is installed.
find_program(_wine NAMES wine64 wine)
if(_wine)
    set(CMAKE_CROSSCOMPILING_EMULATOR ${_wine})
endif()
