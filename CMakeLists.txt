cmake_minimum_required(VERSION 3.18)

project(game_of_life LANGUAGES CXX)

option(ENABLE_OPENMP "Build OpenMP backend when available" ON)
option(ENABLE_MPI "Build MPI backend when available" ON)
option(ENABLE_CUDA "Build CUDA backend when available" ON)
option(ENABLE_SFML "Build SFML renderer when available" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(COMMON_SOURCES
    src/core/Board.cpp
    src/core/Config.cpp
    src/core/Rules.cpp
    src/engines/SequentialEngine.cpp
    src/engines/OpenMPEngine.cpp
    src/engines/MPIEngine.cpp
    src/visual/NullRenderer.cpp
    src/visual/SFMLRenderer.cpp
    src/io/BoardLoader.cpp
    src/io/BoardWriter.cpp
    src/io/CsvLogger.cpp
    src/benchmark/Timer.cpp
)

add_library(gol_core ${COMMON_SOURCES})
target_include_directories(gol_core PUBLIC src)

if(ENABLE_OPENMP)
    find_package(OpenMP)
    if(OpenMP_CXX_FOUND)
        target_link_libraries(gol_core PUBLIC OpenMP::OpenMP_CXX)
        target_compile_definitions(gol_core PUBLIC HAVE_OPENMP=1)
    endif()
endif()

if(ENABLE_MPI)
    find_package(MPI)
    if(MPI_CXX_FOUND)
        target_link_libraries(gol_core PUBLIC MPI::MPI_CXX)
        target_compile_definitions(gol_core PUBLIC HAVE_MPI=1)
    endif()
endif()

if(ENABLE_SFML)
    find_package(SFML 2.5 COMPONENTS graphics window system)
    if(SFML_FOUND)
        target_link_libraries(gol_core PUBLIC sfml-graphics sfml-window sfml-system)
        target_compile_definitions(gol_core PUBLIC HAVE_SFML=1)
    endif()
endif()

if(ENABLE_CUDA)
    include(CheckLanguage)
    check_language(CUDA)
    if(CMAKE_CUDA_COMPILER)
        enable_language(CUDA)
        target_sources(gol_core PRIVATE src/engines/CudaEngine.cu)
        set_source_files_properties(src/engines/CudaEngine.cu PROPERTIES LANGUAGE CUDA)
        target_compile_definitions(gol_core PUBLIC HAVE_CUDA=1)
        set_target_properties(gol_core PROPERTIES
            CUDA_STANDARD 17
            CUDA_STANDARD_REQUIRED ON
            CUDA_ARCHITECTURES native
        )
    endif()
endif()

add_executable(game_of_life src/main.cpp)
target_link_libraries(game_of_life PRIVATE gol_core)

add_executable(pattern_maker src/tools/PatternMaker.cpp)
target_link_libraries(pattern_maker PRIVATE gol_core)

if(ENABLE_SFML AND SFML_FOUND)
    add_executable(pattern_painter src/tools/PatternPainter.cpp)
    target_link_libraries(pattern_painter PRIVATE gol_core)
endif()

add_executable(gol_correctness_tests tests/correctness.cpp)
target_link_libraries(gol_correctness_tests PRIVATE gol_core)

include(CTest)
add_test(NAME correctness COMMAND gol_correctness_tests)
