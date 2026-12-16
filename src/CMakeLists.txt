find_package(Threads REQUIRED)

add_library(unfreeze_common STATIC
    common/clock.cpp
    common/file.cpp
    common/meminfo.cpp
    common/process.cpp
    common/psi.cpp
    common/signals.cpp
    common/size.cpp
    common/text.cpp
    common/vmstat.cpp
)
target_include_directories(unfreeze_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(unfreeze_bench STATIC
    bench/hog.cpp
    bench/machine.cpp
    bench/probe.cpp
    bench/report.cpp
    bench/run.cpp
    bench/samples.cpp
    bench/stats.cpp
    bench/workset.cpp
)
target_link_libraries(unfreeze_bench PUBLIC unfreeze_common Threads::Threads)

add_executable(unfreeze
    cli/args.cpp
    cli/bench_command.cpp
    cli/hog_command.cpp
    cli/main.cpp
    cli/probe_command.cpp
)
target_link_libraries(unfreeze PRIVATE unfreeze_bench)
