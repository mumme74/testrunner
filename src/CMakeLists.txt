set(testrunner_srcs
    executable_io.c
    testrunner.c
    testmain.c
)

set(testrunner_hdrs
    executable_io.h
    testrunner.h
)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}../lib)

add_library(testrunner SHARED ${testrunner_srcs} ${testrunner_hdrs})

file(COPY ${testrunner_hdrs}
    DESTINATION ${CMAKE_RUNTIME_LIBRARY_DIRECTORY}../include)

if (BUILD_INTERNAL_TESTS)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}../bin)

    add_executable(test_internals internaltests.c)
    target_link_libraries(test_internals PUBLIC testrunner)
    target_link_options(test_internals PUBLIC -Wl,-wrap,exit)
endif()