//LIBRARIES

#define LIB_NAME "VaultTracker"
#include <dmsdk/sdk.h>

#include <fstream>
#include <string>
#include "json.hpp"

#include <tracker/src/HookStarter.cpp>

using json = nlohmann::json;

//Stats File Location 
const std::string FilePath = "C:/Users/Sunny/Desktop/App/main/stats.JSON";


//Getting file info
static json GetFileInfo() {
    std::ifstream StatsFile(FilePath);

    // Default Text
    if (!StatsFile.is_open()) {
        json Defaultstats = json::object();

        Defaultstats["daily"] = json::object();
        //
        Defaultstats["weekly"] = json::object();
        //
        Defaultstats["monthly"] = json::object();
        //
        Defaultstats["alltime"] = json::object();
        //
        //
        Defaultstats["chrome"] = json::object();
        
        return Defaultstats;
    };

    //Info located in files
    
    //Parsing Data 
    json ReadStats = json::parse(StatsFile,nullptr,false);


    //Checking if Valid
    if (ReadStats.is_discarded()) {
        //Default Text 
        json Defaultstats = json::object();

        Defaultstats["daily"] = json::object();
        //
        Defaultstats["weekly"] = json::object();
        //
        Defaultstats["monthly"] = json::object();
        //
        Defaultstats["alltime"] = json::object();
        //
        //
        Defaultstats["chrome"] = json::object();
        
        return Defaultstats;
    };

    //Checking if ReadStats is not a object (5)

    if (!ReadStats.is_object()) {
        //Default Text 
        json Defaultstats = json::object();

        Defaultstats["daily"] = json::object();
        //
        Defaultstats["weekly"] = json::object();
        //
        Defaultstats["monthly"] = json::object();
        //
        Defaultstats["alltime"] = json::object();
        //
        //
        Defaultstats["chrome"] = json::object();
        
        return Defaultstats;
    };


    //Checking if all the keys exist 

    std::string Keys[5] {"daily","weekly","monthly","alltime","chrome"};

    for (int DataChecker = 0;DataChecker < 5;DataChecker++) {
        std::string CurrentKey = Keys[DataChecker];

        if (!ReadStats.contains(CurrentKey)||!ReadStats[CurrentKey].is_object()) {
            ReadStats[CurrentKey] = json::object();
            continue;
        }

       
    }

    

    return ReadStats;

     
}
json FileInfo;

//AdjustingInfo 
static void AdjustTabInfo(const std::string& HeaderKey,const std::string& NestedKey,int AdjustedValue) {
    FileInfo[HeaderKey][NestedKey] = AdjustedValue;
}










//Intilazation and Finilazition 
static dmExtension::Result AppInitialize(dmExtension::AppParams* params) {
    //Get file info once load
    FileInfo = GetFileInfo();
    dmLogInfo("Stats: %s", FileInfo.dump().c_str());
    StartThread();
    return dmExtension::RESULT_OK;
}

static dmExtension::Result Initialize(dmExtension::Params* params) {
    return dmExtension::RESULT_OK;
}

static dmExtension::Result AppFinalize(dmExtension::AppParams* params) {
    StopThread();
    return dmExtension::RESULT_OK;
}

static dmExtension::Result Finalize(dmExtension::Params* params) {
    return dmExtension::RESULT_OK;
}

DM_DECLARE_EXTENSION(VaultTracker, LIB_NAME, AppInitialize, AppFinalize, Initialize, 0, 0, Finalize)