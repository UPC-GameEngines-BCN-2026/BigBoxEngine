# ImGui is editor-only: the Engine does not link it
find_package(imgui CONFIG REQUIRED)
find_package(imguizmo CONFIG REQUIRED)

file(GLOB_RECURSE EDITOR_CODE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_executable(Editor ${EDITOR_CODE} "Selection.h" "Windows/HierarchyWindow.h" "Windows/HierarchyWindow.cpp" "Windows/InspectorWindow.h" "Windows/InspectorWindow.cpp" "Windows/ConsoleWindow.h" "Windows/ConsoleWindow.cpp" "Windows/AssetsWindow.h" "Windows/AssetsWindow.cpp" "Windows/GameWindow.h")
set_target_properties(Editor PROPERTIES OUTPUT_NAME "BigBoxEngine")

# root folder, so editor headers are included as "Editor/Windows/..."
target_include_directories(Editor PRIVATE "${CMAKE_SOURCE_DIR}")

target_link_libraries(Editor PRIVATE Engine)
target_link_libraries(Editor PRIVATE imgui::imgui)
target_link_libraries(Editor PRIVATE imguizmo::imguizmo)

# Copy Data next to Editor.exe, so "Data/..." paths also work when the working directory is the exe folder
add_custom_command(TARGET Editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/Data"
        "$<TARGET_FILE_DIR:Editor>/Data"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/Assets"
        "$<TARGET_FILE_DIR:Editor>/Assets"
)
