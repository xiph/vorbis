add_executable(vorbis_test util.c util.h write_read.c write_read.h test.c)
target_link_libraries(vorbis_test PRIVATE Vorbis::vorbisenc $<$<BOOL:${HAVE_LIBM}>:m>)
add_test(NAME vorbis_test COMMAND vorbis_test)

add_executable(test_codebook test_codebook.c)
target_link_libraries(test_codebook PRIVATE vorbis Ogg::ogg $<$<BOOL:${HAVE_LIBM}>:m>)
add_test(NAME test_codebook COMMAND test_codebook)

add_executable(test_stack test_stack.c)
target_link_libraries(test_stack PRIVATE Vorbis::vorbisenc $<$<BOOL:${HAVE_LIBM}>:m>)
add_test(NAME test_stack COMMAND test_stack)
set_tests_properties(test_stack PROPERTIES SKIP_RETURN_CODE 77)
