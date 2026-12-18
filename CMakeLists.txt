# Minimum required version of CMake
cmake_minimum_required(VERSION 3.10)

# Project name
project(MyProgram)

# Set C/C++ standards
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED True)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)


if (MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

include_directories(${CMAKE_SOURCE_DIR}/Include)

set(SRC_FILES 
    ${CMAKE_SOURCE_DIR}/src/Utils/Parameters.cpp
    ${CMAKE_SOURCE_DIR}/src/Payoff/PayOff.cpp
    ${CMAKE_SOURCE_DIR}/src/Payoff/PayOffBridge.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/PathDependent.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/PathDependentArithmeticAsian.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/PathDependentGeometricAsian.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/PathDependentBarrier.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/PathDependentLookback.cpp
    ${CMAKE_SOURCE_DIR}/src/RNG/RandomBase.cpp
    ${CMAKE_SOURCE_DIR}/src/RNG/RandomMersenneTwister.cpp
    ${CMAKE_SOURCE_DIR}/src/RNG/RandomParkMiller.cpp
    ${CMAKE_SOURCE_DIR}/src/RNG/RandomHalton.cpp
    ${CMAKE_SOURCE_DIR}/src/RNG/VarianceReduction/AntiThetic.cpp
    ${CMAKE_SOURCE_DIR}/src/Engines/ExoticEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/Engines/ExoticBSEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/Engines/ControlVariateEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/Stats/StatisticsMeanVariance.cpp
    ${CMAKE_SOURCE_DIR}/src/Stats/ConvergenceTable.cpp
    ${CMAKE_SOURCE_DIR}/src/Stats/ConvergenceAnalysis.cpp
    ${CMAKE_SOURCE_DIR}/src/Apps/ExoticOption.cpp
    ${CMAKE_SOURCE_DIR}/src/RNG/VarianceReduction/AntiThetic.cpp
    ${CMAKE_SOURCE_DIR}/src/RNG/VarianceReduction/Stratified.cpp    
    ${CMAKE_SOURCE_DIR}/src/RNG/VarianceReduction/MomentMatching.cpp    
    ${CMAKE_SOURCE_DIR}/src/Apps/ExoticMCPricer.cpp
    ${CMAKE_SOURCE_DIR}/src/Apps/ExoticAnalyticPricer.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/AnalyticSolution/AnalyticSolution.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/AnalyticSolution/AnalyticSolutionBarrier.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/AnalyticSolution/AnalyticSolutionLookback.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/AnalyticSolution/AnalyticSolutionGeometricAsian.cpp
    ${CMAKE_SOURCE_DIR}/src/Products/AnalyticSolution/AnalyticSolutionArithmeticAsian.cpp



    
)

add_executable(my_program src/main.cpp ${SRC_FILES})
add_executable(convergence_analysis src/convergence_analysis.cpp ${SRC_FILES})


####################### TESTING STUFF STARTS HERE ###########################################################

enable_testing()
add_subdirectory(tests)
