# Verify that the installed Vorbis package configuration finds Ogg through
# its own FindOgg module, also when Ogg has no CMake configuration file.

set(stage_dir "${VORBIS_BINARY_DIR}/test_cmake_package_stage")
set(source_dir "${VORBIS_BINARY_DIR}/test_cmake_package_source")
set(build_dir "${VORBIS_BINARY_DIR}/test_cmake_package_build")
file(REMOVE_RECURSE "${stage_dir}" "${source_dir}" "${build_dir}")
file(MAKE_DIRECTORY "${source_dir}")

file(WRITE "${source_dir}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.10)
project(vorbis_consumer C)
set(CMAKE_FIND_USE_CMAKE_SYSTEM_PATH OFF)
set(CMAKE_FIND_USE_SYSTEM_ENVIRONMENT_PATH OFF)
set(CMAKE_FIND_USE_PACKAGE_REGISTRY OFF)
set(CMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY OFF)
find_package(Vorbis CONFIG REQUIRED)
add_executable(vorbis_consumer main.c)
target_link_libraries(vorbis_consumer PRIVATE Vorbis::vorbis)
]=])
file(WRITE "${source_dir}/main.c" [=[
#include <vorbis/codec.h>
int main(void)
{
  vorbis_info vi;
  vorbis_info_init(&vi);
  vorbis_info_clear(&vi);
  return 0;
}
]=])

execute_process(
    COMMAND ${CMAKE_COMMAND} -E env "DESTDIR=${stage_dir}"
            ${CMAKE_COMMAND} --install "${VORBIS_BINARY_DIR}"
    RESULT_VARIABLE install_result
    OUTPUT_VARIABLE install_output
    ERROR_VARIABLE install_output
)
if(NOT install_result EQUAL 0)
    message(FATAL_ERROR "cmake --install failed:\n${install_output}")
endif()

set(install_prefix "${VORBIS_INSTALL_PREFIX}")
if(install_prefix STREQUAL "/")
    set(staged_prefix "${stage_dir}")
else()
    set(staged_prefix "${stage_dir}${install_prefix}")
endif()

execute_process(
    COMMAND ${CMAKE_COMMAND}
            -S "${source_dir}"
            -B "${build_dir}"
            "-DCMAKE_PREFIX_PATH=${staged_prefix}"
            "-DOGG_INCLUDE_DIR=${VORBIS_OGG_INCLUDE_DIR}"
            "-DOGG_LIBRARY=${VORBIS_OGG_LIBRARY}"
    RESULT_VARIABLE configure_result
    OUTPUT_VARIABLE configure_output
    ERROR_VARIABLE configure_output
)
if(NOT configure_result EQUAL 0)
    message(FATAL_ERROR "Configuring with installed Vorbis package failed:\n${configure_output}")
endif()

execute_process(
    COMMAND ${CMAKE_COMMAND} --build "${build_dir}"
    RESULT_VARIABLE build_result
    OUTPUT_VARIABLE build_output
    ERROR_VARIABLE build_output
)
if(NOT build_result EQUAL 0)
    message(FATAL_ERROR "Building with installed Vorbis package failed:\n${build_output}")
endif()
