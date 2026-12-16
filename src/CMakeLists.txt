find_package(Threads REQUIRED)

add_library(unfreeze_common STATIC
    common/cgroup.cpp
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

add_library(unfreeze_control STATIC
    control/actuator.cpp
    control/budget.cpp
    control/controller.cpp
    control/daemon.cpp
    control/events.cpp
    control/model.cpp
    control/paths.cpp
    control/policy.cpp
    control/tracker.cpp
)
target_link_libraries(unfreeze_control PUBLIC unfreeze_common)

find_package(ftxui REQUIRED)

add_library(unfreeze_tui STATIC
    tui/app.cpp
    tui/actions.cpp
    tui/explain.cpp
    tui/history.cpp
    tui/views.cpp
)
target_link_libraries(unfreeze_tui PUBLIC unfreeze_control ftxui::component)

add_executable(unfreeze
    cli/args.cpp
    cli/bench_command.cpp
    cli/daemon_command.cpp
    cli/job_commands.cpp
    cli/run_command.cpp
    cli/tui_command.cpp
    cli/hog_command.cpp
    cli/main.cpp
    cli/probe_command.cpp
)
target_link_libraries(unfreeze PRIVATE unfreeze_bench unfreeze_control unfreeze_tui)
