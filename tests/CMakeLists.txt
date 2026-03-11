link_libraries(logz)

enable_testing()

add_executable(benchmark_exe benchmark.cpp)
add_executable(concurrent_file_exe concurrent_files.cpp)


add_test(
    NAME Benchmark COMMAND benchmark_exe
)
add_test(
    NAME Concurrent_File_Log COMMAND concurrent_file_exe
)