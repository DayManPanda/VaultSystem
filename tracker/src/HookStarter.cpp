
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#define LIB_NAME "VaultTracker"
#include <dmsdk/sdk.h>

#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <chrono>


static std::thread WorkerThread;
static std::atomic<bool> Running (false);


static void EventTrackerFunction() {
    while (Running)
    {
        dmLogInfo("heartbeat");
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    
}


static bool StartThread() {
    if (Running.load(memory_order_acquire)) { // If already running then return 
        return;
    }

    if (WorkerThread.joinable()) {
        WorkerThread.join(); 
    }

    Running.store(true, std::memory_order_release);
    try {
        WorkerThread = std::thread(EventTrackerFunction);
    }
    catch (...) {
        Running.store(false,std::memory_order_release)
        return false;
    }
    return true;
}


static void StopThread() {
    if (!WorkerThread.joinable()) { //Never running/stopped
        return;
    }

    Running = false;
    WorkerThread.join();
}