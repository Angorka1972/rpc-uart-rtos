
#include "rtos_port.h"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <chrono>
#include <vector>
#include <string.h>

struct QImpl {
    std::mutex m;
    std::condition_variable cv;
    std::queue<std::vector<uint8_t>> q;
    size_t item_size;
    size_t max_len;
};

QueueHandle_t xQueueCreate(size_t length, size_t item_size) {
    auto* qi = new QImpl();
    qi->item_size = item_size;
    qi->max_len = length;
    return qi;
}

bool xQueueSend(QueueHandle_t h, const void* item, uint32_t timeout_ms) {
    auto* qi = (QImpl*)h;
    std::unique_lock<std::mutex> lk(qi->m);
    if (qi->q.size() >= qi->max_len) {
        if (!qi->cv.wait_for(lk, std::chrono::milliseconds(timeout_ms), [&]{ return qi->q.size() < qi->max_len; }))
            return false;
    }
    std::vector<uint8_t> v(qi->item_size);
    memcpy(v.data(), item, qi->item_size);
    qi->q.push(std::move(v));
    lk.unlock();
    qi->cv.notify_all();
    return true;
}

bool xQueueReceive(QueueHandle_t h, void* out, uint32_t timeout_ms) {
    auto* qi = (QImpl*)h;
    std::unique_lock<std::mutex> lk(qi->m);
    if (qi->q.empty()) {
        if (!qi->cv.wait_for(lk, std::chrono::milliseconds(timeout_ms), [&]{ return !qi->q.empty(); }))
            return false;
    }
    auto v = std::move(qi->q.front()); qi->q.pop();
    memcpy(out, v.data(), qi->item_size);
    lk.unlock();
    qi->cv.notify_all();
    return true;
}

struct MImpl { std::mutex m; };
MutexHandle_t xMutexCreate(void) { return new MImpl(); }
void xMutexLock(MutexHandle_t m) { ((MImpl*)m)->m.lock(); }
void xMutexUnlock(MutexHandle_t m){ ((MImpl*)m)->m.unlock(); }

bool xTaskCreate(TaskFunction_t fn, const char* /*name*/, uint32_t /*stack*/, void* arg, uint32_t /*prio*/, TaskHandle_t* out) {
    std::thread* t = new std::thread([=]{ fn(arg); });
    t->detach();
    if (out) *out = (TaskHandle_t)t;
    return true;
}

void vTaskDelay(uint32_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

uint32_t xTaskGetTickCount(void) {
    using namespace std::chrono;
    static auto start = steady_clock::now();
    return (uint32_t)duration_cast<milliseconds>(steady_clock::now() - start).count();
}
