cmake_minimum_required(VERSION 3.24.0)
project(terminal_renderer VERSION 0.1.0)
cmake_policy(SET CMP0072 NEW)

#find_package(OpenGL REQUIRED)

# Find the PNG library
find_package(PNG REQUIRED)

# Include the PNG headers
include_directories(${PNG_INCLUDE_DIRS})

#Renderer
add_library(Renderer ../src/renderer.c ../include/renderer.h)
target_include_directories(Renderer PUBLIC ../include)

# Viewport
add_library(Viewport ../src/viewport.c ../include/viewport.h)
target_include_directories(Viewport PUBLIC ../include)

# TuiHandler
add_library(TuiHandler ../src/tuiHandler.c ../include/tuiHandler.h)
target_include_directories(TuiHandler PUBLIC ../include)
#target_link_libraries(terminal_renderer Viewport)

#Compiling options
#add_compile_options(-lm -pthread)

#Add the executable
add_executable(terminal_renderer ../src/main.c
	../src/glad.c
)


#Link the libraries
target_link_libraries(terminal_renderer ${PNG_LIBRARIES})
#target_link_libraries(terminal_renderer Viewport Renderer)
#target_link_libraries(terminal_renderer OpenGL::GL)
target_link_libraries(terminal_renderer Renderer)
target_link_libraries(terminal_renderer Viewport)
target_link_libraries(terminal_renderer TuiHandler)
target_link_libraries(terminal_renderer m)
target_link_libraries(terminal_renderer glfw)
