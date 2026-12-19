cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project (BigBoxEngine VERSION 0.1.0)

add_compile_definitions(
    BIGBOX_PROJECT_ROOT="${CMAKE_SOURCE_DIR}"
)

# Disable RTTI and exceptions, use utf-8 encoding for MSVC. Set here so both Engine and Editor get them
if(MSVC)
    string(REPLACE "/GR" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    add_compile_options(/GR- /EHs-c- /utf-8)
    add_compile_definitions(_HAS_EXCEPTIONS=0)
else()
    add_compile_options(-fno-rtti -fno-exceptions)
endif()

# Engine is a library, Editor is the executable that uses it. Engine must never depend on Editor
add_subdirectory(Engine)
add_subdirectory(Editor)


# move Data into assets
file(COPY ${CMAKE_SOURCE_DIR}/Data DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/Assets DESTINATION ${CMAKE_BINARY_DIR})


configure_file(
    "${CMAKE_SOURCE_DIR}/launch.vs.json"
    "${CMAKE_SOURCE_DIR}/.vs/launch.vs.json"
    COPYONLY
)


install(FILES README.md DESTINATION .) 
install(FILES LICENSE.md DESTINATION .)

