#include <windows.h>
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
        /dmLogInfo("heartbeat");
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    
}


static void StartThread() {
    if (Running) { // If already running then return 
        return;
    }

    Running = true;
    WorkerThread = std::thread(EventTrackerFunction); //Connects thread to function
}


static void StopThread() {
    if (!WorkerThread.joinable()) { //Never running/stopped
        return;
    }

    Running = false;
    WorkerThread.join();
}