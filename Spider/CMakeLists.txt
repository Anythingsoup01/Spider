add_library(spider STATIC)

set_property(TARGET spider PROPERTY CXX_STANDARD 23)
target_sources(spider PRIVATE
src/Spider/File/FileReader.cpp
src/Spider/Format/Header.cpp
src/Spider/Network/Request.cpp
src/Spider/Network/Server.cpp
)

target_precompile_headers(spider PRIVATE src/spch.h)

target_include_directories(spider PRIVATE
src
)

target_compile_options(spider PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:-Wall>
$<$<COMPILE_LANGUAGE:C,CXX>:-Werror>
)

target_compile_options(spider PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-O0>>
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-g>>
)

target_compile_options(spider PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Release>:-O2>>
)



