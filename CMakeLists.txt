cmake_minimum_required(VERSION 3.16)
project(Interactive3DWorld VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if(APPLE)
    list(APPEND CMAKE_PREFIX_PATH /opt/homebrew /usr/local)
endif()

find_package(OpenGL REQUIRED)

# GLFW (usa quello di sistema se presente, altrimenti scarica con FetchContent)
find_package(glfw3 3.3 QUIET)
if(NOT TARGET glfw)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.3.10
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glfw)
endif()

# GLM (usa quello di sistema se presente, altrimenti scarica con FetchContent)
find_package(glm CONFIG QUIET)
if(NOT glm_FOUND)
    find_path(GLM_INCLUDE_DIR glm/glm.hpp HINTS /opt/homebrew/include /usr/local/include /usr/include)
    if(GLM_INCLUDE_DIR)
        add_library(glm_ext INTERFACE)
        target_include_directories(glm_ext INTERFACE "${GLM_INCLUDE_DIR}")
        set(GLM_TARGET glm_ext)
    else()
        FetchContent_Declare(
            glm
            GIT_REPOSITORY https://github.com/g-truc/glm.git
            GIT_TAG 1.0.1
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(glm)
        set(GLM_TARGET glm::glm)
    endif()
else()
    set(GLM_TARGET glm::glm)
endif()

# Assimp (usato da ObjLoader.cpp; usa quello di sistema o scarica solo importer OBJ)
find_package(assimp CONFIG QUIET)
if(NOT assimp_FOUND)
    find_library(ASSIMP_LIBRARY NAMES assimp HINTS /opt/homebrew/lib /usr/local/lib /usr/lib)
    find_path(ASSIMP_INCLUDE_DIR assimp/Importer.hpp HINTS /opt/homebrew/include /usr/local/include /usr/include)
    if(ASSIMP_LIBRARY)
        add_library(assimp_ext UNKNOWN IMPORTED)
        set_target_properties(assimp_ext PROPERTIES IMPORTED_LOCATION "${ASSIMP_LIBRARY}")
        if(ASSIMP_INCLUDE_DIR)
            set_target_properties(assimp_ext PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${ASSIMP_INCLUDE_DIR}")
        endif()
        set(ASSIMP_TARGET assimp_ext)
    else()
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
        set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
        set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
        set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
        set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
        set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
        set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
        FetchContent_Declare(
            assimp
            GIT_REPOSITORY https://github.com/assimp/assimp.git
            GIT_TAG v5.4.3
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(assimp)
        set(ASSIMP_TARGET assimp::assimp)
    endif()
else()
    set(ASSIMP_TARGET assimp::assimp)
endif()

set(DEPS "${CMAKE_CURRENT_SOURCE_DIR}/dependencies_GL_GLFW")
set(IMGUI "${DEPS}/ImGui")

# Libreria GLAD
add_library(glad STATIC "${DEPS}/glad.c")
target_include_directories(glad PUBLIC "${DEPS}/include")
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

# Libreria ImGui
add_library(imgui STATIC
    "${IMGUI}/imgui.cpp"
    "${IMGUI}/imgui_draw.cpp"
    "${IMGUI}/imgui_tables.cpp"
    "${IMGUI}/imgui_widgets.cpp"
    "${IMGUI}/imgui_impl_glfw.cpp"
    "${IMGUI}/imgui_impl_opengl3.cpp"
)
target_include_directories(imgui PUBLIC "${IMGUI}" "${DEPS}/include")
target_compile_definitions(imgui PUBLIC GLFW_INCLUDE_NONE)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

# Sorgenti del progetto
file(GLOB ALL_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(${PROJECT_NAME} ${ALL_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${DEPS}/include"
    "${IMGUI}"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glad
    imgui
    glfw
    OpenGL::GL
    ${GLM_TARGET}
    ${ASSIMP_TARGET}
)

if(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE Comdlg32)
endif()

# Copia automatica di shaders, textures e models accanto all'eseguibile
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/textures" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/models" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/models"
)
