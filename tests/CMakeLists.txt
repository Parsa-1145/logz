link_libraries(logger)

enable_testing()

add_executable(benchmark_exe benchmark.cpp)


add_test(
    NAME Benchmark COMMAND benchmark_exe
)