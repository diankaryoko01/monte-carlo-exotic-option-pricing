add_executable(test_engine ${SRC_FILES} test_engine.cpp)
target_include_directories(test_engine PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME test_engine COMMAND test_engine)

add_executable(test_rng ${SRC_FILES} test_rng.cpp)
target_include_directories(test_rng PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME test_rng COMMAND test_rng)

add_executable(TestPathDependentArithmeticAsian ${SRC_FILES} TestPathDependentArithmeticAsian.cpp)
target_include_directories(TestPathDependentArithmeticAsian PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestPathDependentArithmeticAsian COMMAND TestPathDependentArithmeticAsian)

add_executable(TestPathDependentGeometricAsian ${SRC_FILES} TestPathDependentGeometricAsian.cpp)
target_include_directories(TestPathDependentGeometricAsian PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestPathDependentGeometricAsian COMMAND TestPathDependentGeometricAsian)


add_executable(TestAnalyticSolution ${SRC_FILES} TestAnalyticSolution.cpp)
target_include_directories(TestAnalyticSolution PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestAnalyticSolution COMMAND TestAnalyticSolution)

add_executable(TestAnalyticSolutionBarrier ${SRC_FILES} TestAnalyticSolutionBarrier.cpp)
target_include_directories(TestAnalyticSolutionBarrier PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestAnalyticSolutionBarrier COMMAND TestAnalyticSolutionBarrier)

add_executable(TestAnalyticSolutionArithmeticAsian ${SRC_FILES} TestAnalyticSolutionArithmeticAsian.cpp)
target_include_directories(TestAnalyticSolutionArithmeticAsian PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestAnalyticSolutionArithmeticAsian COMMAND TestAnalyticSolutionArithmeticAsian)

add_executable(TestAnalyticSolutionGeometricAsian ${SRC_FILES} TestAnalyticSolutionGeometricAsian.cpp)
target_include_directories(TestAnalyticSolutionGeometricAsian PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestAnalyticSolutionGeometricAsian COMMAND TestAnalyticSolutionGeometricAsian)


add_executable(TestAnalyticSolutionLookback ${SRC_FILES} TestAnalyticSolutionLookback.cpp)
target_include_directories(TestAnalyticSolutionLookback PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestAnalyticSolutionLookback COMMAND TestAnalyticSolutionLookback)

add_executable(TestExoticOption ${SRC_FILES} TestExoticOption.cpp)
target_include_directories(TestExoticOption PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestExoticOption COMMAND TestExoticOption)

add_executable(TestExoticMCPricer ${SRC_FILES} TestExoticMCPricer.cpp)
target_include_directories(TestExoticMCPricer PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestExoticMCPricer COMMAND TestExoticMCPricer)

add_executable(TestExoticAnalyticPricer ${SRC_FILES} TestExoticAnalyticPricer.cpp)
target_include_directories(TestExoticAnalyticPricer PUBLIC ${CMAKE_SOURCE_DIR}/extern/catch2 ${CMAKE_SOURCE_DIR}/src)
add_test(NAME TestExoticAnalyticPricer COMMAND TestExoticAnalyticPricer)
add_executable(test_cvengine ${SRC_FILES} test_cvengine.cpp)

target_include_directories(test_cvengine PUBLIC
    ${CMAKE_SOURCE_DIR}/extern/catch2
    ${CMAKE_SOURCE_DIR}/Include
    ${CMAKE_SOURCE_DIR}/Include/Utils
    ${CMAKE_SOURCE_DIR}/Include/Payoff
    ${CMAKE_SOURCE_DIR}/Include/Products
    ${CMAKE_SOURCE_DIR}/Include/RNG
    ${CMAKE_SOURCE_DIR}/Include/RNG/VarianceReduction
    ${CMAKE_SOURCE_DIR}/Include/Engines
    ${CMAKE_SOURCE_DIR}/Include/Stats
)
add_test(NAME test_cvengine COMMAND test_cvengine)
 




# Benchmarks
add_executable(benchmark_exotic_options ${SRC_FILES} benchmark_exotic_options.cpp)
target_include_directories(benchmark_exotic_options PUBLIC
    ${CMAKE_SOURCE_DIR}/extern/catch2
    ${CMAKE_SOURCE_DIR}/Include
    ${CMAKE_SOURCE_DIR}/Include/Utils
    ${CMAKE_SOURCE_DIR}/Include/Payoff
    ${CMAKE_SOURCE_DIR}/Include/Products
    ${CMAKE_SOURCE_DIR}/Include/RNG
    ${CMAKE_SOURCE_DIR}/Include/RNG/VarianceReduction
    ${CMAKE_SOURCE_DIR}/Include/Engines
    ${CMAKE_SOURCE_DIR}/Include/Stats
)
add_test(NAME benchmark_exotic_options COMMAND benchmark_exotic_options -r console -o benchmark.txt)
