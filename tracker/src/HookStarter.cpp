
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


    return FileName;
}

static std::string LastSlash(const std::string& Path) {
    size_t Trimmed = Path.find_last_of('\\');
    std::string LastFile = (Trimmed == std::string::npos) ? Path : Path.substr(Trimmed + 1);

    return LastFile;
}

static std::string Lower(std::string FileName) {
    std::transform(FileName.begin(), FileName.end(), FileName.begin(),
               [](unsigned char c) { return (char)std::tolower(c); });

    return FileName;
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

    std::string WindowTitle = WideToUFT(TitleBuffer,TitleGetSuccess);

    if (WindowTitle == "Unknown") {
        return "";
    }

    size_t Pos = WindowTitle.rfind(" - ");
    std::string Last = (Pos == std::string::npos) ? "" : WindowTitle.substr(Pos + 3);

    if (Last == "") {
        return WindowTitle;
    }
    else {
        return Last;
    }

    //This may still return blank because when u click the explorer bar, there is no window title
    //explorer.exe is the file name
}

static std::string GetFileExeName(HWND hwnd) {
 //EXE Name
    DWORD ProcessID(0);
    GetWindowThreadProcessId(hwnd, &ProcessID);

    if (ProcessID == 0) {
        return "Unknown";
    }

    HANDLE ProcessHandle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, false, ProcessID);

    if (ProcessHandle == NULL) {
        return "Unknown";
    }

    const DWORD BufferSize = 2048;
    DWORD Size = BufferSize;
    wchar_t Buffer[BufferSize] = {};

    BOOL QuerySuccess = QueryFullProcessImageNameW(ProcessHandle, 0, Buffer,  &Size);
    CloseHandle(ProcessHandle); 

    if (!QuerySuccess) {
        return  "Unknown";
    }

    return WideToUFT(Buffer,Size);
}


void CALLBACK OnForegroundChanged(HWINEVENTHOOK hook, DWORD event, HWND hwnd,LONG idObject, LONG idChild, DWORD eventThread, DWORD eventTime) {
    
    if (hwnd == NULL||idObject != OBJID_WINDOW) {
        return;
    }

    std::string FileName = GetFileExeName(hwnd);

    FileName = LastSlash(FileName);
    FileName = Lower(FileName);

    //Title Name

    std::string TitleWindow = GetWindowTitle(hwnd);

    dmLogInfo("Focused: %s", TitleWindow.c_str());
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