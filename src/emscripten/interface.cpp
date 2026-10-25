#include "interface.h"

#include <emscripten.h>
#include <emscripten/html5_webgl.h>
#include <emscripten/threading.h>
#include <mutex>
#include <queue>
#include <string>
#include <semaphore>

extern "C" {
int pthread_setname_np(pthread_t, const char *) {
    return 0;
}
}

namespace Em {

std::mutex main_loop_mutex;
std::string new_web_title, old_web_title;
std::queue<std::string> new_log_entries;

void SetInfoTitle(std::string s) {
    std::scoped_lock lock(main_loop_mutex);
	new_web_title = s;
}

void AddLogEntry(std::string s) {
    std::scoped_lock lock(main_loop_mutex);
    new_log_entries.push(s);
}

void EscapeChar(std::string& s, char c) {
    for (int i = 0; i < s.size(); i++) {
        if (s[i] == c) {
            s.insert(s.begin() + i, '\\');
            i++;
        }
    }
}

void _UpdateWebPageElements() {
    std::scoped_lock lock(main_loop_mutex);
    if (new_web_title != old_web_title) {
        emscripten_run_script(("document.getElementById('status_text').innerHTML = `" + new_web_title + "`;").c_str());
        old_web_title = new_web_title;
    }
    for (; new_log_entries.size(); new_log_entries.pop()) {
        auto& entry = new_log_entries.front();
        EM_ASM({
            AddNewLogEntry(UTF8ToString($0));
        }, entry.c_str());
    }
}

struct ThreadElem {
    ThreadElem(std::function<main_thread_runner_type> f) : functor(f) {}
    std::function<main_thread_runner_type> functor;
    std::binary_semaphore sem{0};
};

struct FairMutex {
    void lock() {
        auto my_tik = cur_tik++;
        std::unique_lock lock(_m_tik);
        // the next 2 lines need to happen concurrently.
        if (my_tik != done_tik) {
            _cv.wait(lock, [&] {return my_tik == done_tik;});
        }
    }
    void unlock() {
        std::unique_lock lock(_m_tik);
        // the next 2 lines need to happen concurrently.
        done_tik++;
        _cv.notify_all();
    }
    using m_ticket_t = u64;
private:
    std::mutex _m_tik;
    std::condition_variable _cv;
    std::atomic<m_ticket_t> cur_tik;
    m_ticket_t done_tik; // this is always protected by a mutex
};

std::queue<std::shared_ptr<ThreadElem>> thread_queue;
FairMutex tq_mutex;

void RunOnMainThread(std::function<main_thread_runner_type> f, bool run_async) {
    if (emscripten_is_main_browser_thread()) {
        f();
        return;
    }
    auto e = std::make_shared<ThreadElem>(f);
    {
        std::scoped_lock lock(tq_mutex);
        thread_queue.push(e);
    }
    if (!run_async) {
        e->sem.acquire();
    }
}

bool __MainRunQueuedThreadFuncs() {
    std::scoped_lock lock(tq_mutex);
    size_t sz = thread_queue.size();
    for (; thread_queue.size(); thread_queue.pop()) {
        auto e = thread_queue.front();
        e->functor();
        e->sem.release();
    }
    return sz;
}

void PrintDebugCanvasSize(std::source_location location) {
    int x, y;
    emscripten_get_canvas_element_size("#canvas", &x, &y);
    LOG_INFO(Frontend, "{} Canvas size {}x{}", location.function_name(), x, y);
}

} // namespace Em