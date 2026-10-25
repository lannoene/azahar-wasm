#pragma once

#include <string>
#include <functional>
#include <source_location>

namespace Em {
void SetInfoTitle(std::string);
void AddLogEntry(std::string);
// must be run in main_loop
void _UpdateWebPageElements();
using main_thread_runner_type = void();
void RunOnMainThread(std::function<main_thread_runner_type>, bool run_async = false);
// returns: whether or not sync/async functions were run
bool __MainRunQueuedThreadFuncs();
void PrintDebugCanvasSize(std::source_location location = std::source_location::current());
} // namespace Em