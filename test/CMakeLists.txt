if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
add_executable(webtest)

set_property(TARGET webtest PROPERTY CXX_STANDARD 23)
target_sources(webtest PRIVATE
main.cpp
)

target_include_directories(webtest PRIVATE
${PROJECT_SOURCE_DIR}/Server/src
)

target_link_libraries(webtest
spider-server
)

target_include_directories(webtest PRIVATE $<TARGET_PROPERTY:spider-server,INCLUDE_DIRECTORIES>)

target_compile_options(webtest PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:-Wall>
$<$<COMPILE_LANGUAGE:C,CXX>:-Werror>
)

target_compile_options(webtest PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-O0>>
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-g>>
)

target_compile_options(webtest PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Release>:-O2>>
)

add_test(NAME webtest COMMAND webtest WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()


