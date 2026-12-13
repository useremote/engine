cmake_minimum_required(VERSION 3.22)
project(RemoteEngine LANGUAGES C CXX)
if(MSVC)
  # C and C++ only: NASM, used for openh264 when it is installed, rejects MSVC options.
  add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/utf-8;/MP>")
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
endif()
# The shipped engine uses openh264's C kernels. Its NASM kernels assemble but do not link with the Visual
# Studio generator yet, so a NASM found on the machine (GitHub's Windows images have one) is ignored unless
# REMOTE_ENGINE_NASM is on.
option(REMOTE_ENGINE_NASM "Build openh264's x86 assembly kernels" OFF)
if(NOT REMOTE_ENGINE_NASM)
  set(MW_NASM OFF CACHE FILEPATH "NASM for openh264, off unless REMOTE_ENGINE_NASM" FORCE)
  unset(ENV{VCPKG_ROOT})
endif()
add_subdirectory(../native-host native-host)
add_executable(remote-engine main.cpp)
target_link_libraries(remote-engine PRIVATE mw-native-host)
install(TARGETS remote-engine RUNTIME DESTINATION bin)
enable_testing()
add_executable(input-test test.cpp)
target_link_libraries(input-test PRIVATE mw-native-host)
add_test(NAME input-policy COMMAND input-test)
