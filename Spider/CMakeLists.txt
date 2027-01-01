add_library(spider-core STATIC)

set_property(TARGET spider-core PROPERTY CXX_STANDARD 23)
target_sources(spider-core PRIVATE
src/Spider/File/FileReader.cpp
src/Spider/Format/Header.cpp
src/Spider/Network/Request.cpp
)

target_precompile_headers(spider-core PRIVATE src/spch.h)

target_include_directories(spider-core PRIVATE
src
)

target_compile_options(spider-core PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:-Wall>
$<$<COMPILE_LANGUAGE:C,CXX>:-Werror>
)

target_compile_options(spider-core PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-O0>>
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Debug>:-g>>
)

target_compile_options(spider-core PRIVATE
$<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Release>:-O2>>
)



