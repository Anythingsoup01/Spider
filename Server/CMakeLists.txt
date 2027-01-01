add_library(spider-server STATIC)

set_property(TARGET spider-server PROPERTY CXX_STANDARD 23)
target_sources(spider-server PRIVATE
src/Server/Core/Server.cpp
)

target_include_directories(spider-server PRIVATE
src/Server
${PROJECT_SOURCE_DIR}/Spider/src
)

target_link_libraries(spider-server
spider-core
)

target_compile_options(spider-server PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:-Wall>
$<$<COMPILE_LANGUAGE:C,CXX>:-Werror>
)

target_compile_options(spider-server PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-O0>>
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-g>>
)

target_compile_options(spider-server PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Release>:-O2>>
)



