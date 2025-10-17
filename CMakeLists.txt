cmake_minimum_required(VERSION 3.11)
project(pbf)

include(FetchContent)

# 获取 GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# 获取 GLAD
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v0.1.36
)
FetchContent_MakeAvailable(glad)

# 获取 GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 0.9.9.8
)
FetchContent_MakeAvailable(glm)

set(SOURCE_DIRS 
    src
    src/renderer
    src/simulator
    src/common
    src/gui
    include
    include/imgui
)

foreach(DIR ${SOURCE_DIRS})
    file(GLOB DIR_SOURCES 
        ${DIR}/*.cpp
        ${DIR}/*.hpp
        ${DIR}/*.h   
    )
    list(APPEND SOURCES ${DIR_SOURCES})
endforeach()

add_executable(${PROJECT_NAME} ${SOURCES})

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    glad
    glm
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
) 