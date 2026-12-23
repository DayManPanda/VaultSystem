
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
#include <string>
#include <algorithm>
#include <cctype>

static std::thread WorkerThread;
static std::atomic<bool> Running (false);
static std::atomic<DWORD> CurrentThreadID(0);

static std::string WideToUFT(const wchar_t* Buffer, DWORD Size) {
    std::wstring LastFile(Buffer,Size);

    int NeededBytes = WideCharToMultiByte(CP_UTF8,0,LastFile.c_str(),(int) LastFile.size(),nullptr,0,nullptr,nullptr);

    if (NeededBytes == 0) {

        return "Unknown";
    }

    std::string FileName(NeededBytes,'\0');
    BOOL ConvertSuccess = WideCharToMultiByte(CP_UTF8, 0, LastFile.c_str(), (int)LastFile.size(),&FileName[0], NeededBytes, nullptr, nullptr);

    if (!ConvertSuccess) {
        return "Unknown";
    }

    std::transform(FileName.begin(), FileName.end(), FileName.begin(),
               [](unsigned char c) { return (char)std::tolower(c); });


    return FileName;
}

static std::string LastSlash(std::string Path) {
    std::wstring Path(Buffer,Size);
    size_t Trimmed = Path.find_last_of(L'\\');
    std::wstring LastFile = (Trimmed == std::wstring::npos) ? Path : Path.substr(Trimmed + 1);

    return LastFile;
}

static std::string GetWindowTitle(HWND hwnd) {
    const DWORD TitleBufferSize = 512;
    DWORD TitleSize = TitleBufferSize;
    wchar_t TitleBuffer[TitleBufferSize] = {};

    int TitleGetSuccess = GetWindowTextW(hwnd,TitleBuffer,(int)TitleSize);
    //This return number of strings copied for some reason, so its a int, string stored in buffer
    if (!TitleGetSuccess) {
        return "";
    }

    return WideToUFT(TitleBuffer,TitleGetSuccess);
}

void CALLBACK OnForegroundChanged(HWINEVENTHOOK hook, DWORD event, HWND hwnd,LONG idObject, LONG idChild, DWORD eventThread, DWORD eventTime) {
    
    if (hwnd == NULL||idObject != OBJID_WINDOW) {
        return;
    }

    //EXE Name
    DWORD ProcessID(0);
    GetWindowThreadProcessId(hwnd, &ProcessID);

    if (ProcessID == 0) {
        return;
    }

    HANDLE ProcessHandle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, false, ProcessID);

    if (ProcessHandle == NULL) {
        return;
    }

    const DWORD BufferSize = 2048;
    DWORD Size = BufferSize;
    wchar_t Buffer[BufferSize] = {};

    BOOL QuerySuccess = QueryFullProcessImageNameW(ProcessHandle, 0, Buffer,  &Size);
    CloseHandle(ProcessHandle); 

    if (!QuerySuccess) {
        return;
    }

    std::string FileName = WideToUFT(Buffer,Size);
    FileName = LastSlash(FileName);

    //Title Name



    dmLogInfo("Focused: %s", FileName.c_str());

}



void EventTrackerFunction() {
    MSG msg;
    PeekMessage(&msg,nullptr,0,0,PM_NOREMOVE);

    CurrentThreadID.store(GetCurrentThreadId());

    HWINEVENTHOOK StopVal = SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,OnForegroundChanged,0,0,WINEVENT_OUTOFCONTEXT);
   
    if (StopVal == nullptr) {
        Running.store(false,std::memory_order_release);
        return;
    }

    while (GetMessage(&msg,nullptr,0,0) > 0)
    {
       TranslateMessage(&msg);
       DispatchMessage(&msg);
    }

    UnhookWinEvent(StopVal);
    Running.store(false,std::memory_order_release);
}


bool StartThread() {
    if (Running.load(std::memory_order_acquire)) { // If already running then return 
        return true;
    }

    if (WorkerThread.joinable()) {
        WorkerThread.join(); 
    }

    Running.store(true, std::memory_order_release);
    WorkerThread = std::thread(EventTrackerFunction);


    return true;
}


void StopThread() {
    if (!WorkerThread.joinable()) { //Never running/stopped
        return;
    }

    Running.store(false,std::memory_order_release);
    BOOL PostValue = PostThreadMessage(CurrentThreadID.load(), WM_QUIT, 0, 0);
    if (!PostValue) {
        dmLogError("Could not post quit message");
    }
    WorkerThread.join();
    CurrentThreadID = 0;
}