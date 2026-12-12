function(easytask_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE Qt6::Test ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

easytask_add_test(test_step easytask_core)
easytask_add_test(test_playback easytask_core)
easytask_add_test(test_macro_file easytask_core)
