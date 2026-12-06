#3.28 fo modules
cmake_minimum_required(VERSION 3.28)

project(Engine_HIY)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)

# 1. GLFW
include(FetchContent)
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
)
FetchContent_MakeAvailable(glfw)

# 2. Создаем исполняемый файл (без .ixx!)
add_executable(Engine_HIY engine_start.cpp)

# 3. Добавляем модуль
target_sources(Engine_HIY PRIVATE
        FILE_SET CXX_MODULES
        FILES base_render.ixx
)

# 4. ЖЕСТКО ПРОПИСЫВАЕМ ПУТИ К VULKAN (проверь версию папки!)
set(VULKAN_SDK_PATH "C:/VulkanSDK/1.4.350.0")

target_include_directories(Engine_HIY PRIVATE
        "${VULKAN_SDK_PATH}/Include"
)

# 5. Линкуем
target_link_directories(Engine_HIY PRIVATE
        "${VULKAN_SDK_PATH}/Lib"
)

target_link_libraries(Engine_HIY PRIVATE
        glfw
        vulkan-1 # В Windows линкуется именно эта библиотека
)