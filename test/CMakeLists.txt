add_executable(vorbis_test util.c util.h write_read.c write_read.h test.c)
target_link_libraries(vorbis_test PRIVATE Vorbis::vorbisenc $<$<BOOL:${HAVE_LIBM}>:m>)
add_test(NAME vorbis_test COMMAND vorbis_test)

add_executable(test_codebook test_codebook.c)
target_link_libraries(test_codebook PRIVATE vorbis Ogg::ogg $<$<BOOL:${HAVE_LIBM}>:m>)
add_test(NAME test_codebook COMMAND test_codebook)

if(INSTALL_CMAKE_PACKAGE_MODULE AND NOT WIN32 AND NOT CMAKE_CROSSCOMPILING AND NOT CMAKE_CONFIGURATION_TYPES)
    add_test(NAME test_cmake_package
        COMMAND ${CMAKE_COMMAND}
            -DVORBIS_BINARY_DIR=${CMAKE_BINARY_DIR}
            -DVORBIS_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
            -DVORBIS_OGG_INCLUDE_DIR=${OGG_INCLUDE_DIR}
            -DVORBIS_OGG_LIBRARY=${OGG_LIBRARY}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/test_cmake_package.cmake
    )
endif()
