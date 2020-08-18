

#ifndef TMSDOWNLOAD_H
#define TMSDOWNLOAD_H
#include "BaseFlow.h"
#include <string.h>
#include <errno.h>

#include <html/gui.h>	// ADK DirectGUI
#include <log/liblog.h> // ADK logging
#include <com/libcom.h> // ADK Communication
extern "C"
{
#include <agt/zonetalk.h>
}
namespace RefPayApp {
struct TMS_App_Data{
	std::string mDName;//display name
	std::string mTID;//terminal ID
	std::string mAPPName;//tms application name
	std::string mIP;
	std::string mPort;
	int mTMS_Update_Info;
	std::string mConfigFile;

};

/*
 *
 */
class TMSDownloadFlow : public BaseFlow {
public:
	TMSDownloadFlow();
	TMSDownloadFlow(std::string aBaseDir);

    virtual ~TMSDownloadFlow();

    virtual FlowReturn execute();
    FlowReturn Execute_FullDld();
    FlowReturn Execute_PartialDld();
    FlowReturn Process_Params(std::string type);
    FlowReturn Init_App();
    FlowReturn Init_Params();
    static char* msgType_to_string(int msgType);
    int ApplyTMSconfig(int isInit = 0);

    int PrepareTMSconfig(TMS_App_Data* aTMS_App_Data);
    int ApplyConfigtoDB();

    void ApplyNewConfigIfExist();



    void RegisterAPP();
    void SwitchtoVeriCenterADK();
    int SwitchtoVeriCenter();
private:
    int DoCheckUpdate();

    FlowReturn ProcessMultiPartialDownload();
    int UpdateParameters(std::map<std::string,std::string>& params);
    int ParseGetParamsItem(std::string& item,std::string& key,std::string& val);
    bool ParseGetParamsRsp(std::string& Rsp,std::map<string,string>& Params);
    bool DownloadParams(std::string IP,std::string Port,std::string AppName,std::string TID,std::string Type);

    int SelectDownloadType();
    FlowReturn CheckForUpdates(bool restart=true);
    int ProcessUpdateCheck(std::string IP,std::string Port,std::string TID,bool restart);

    FlowReturn execute_Parameters(std::string conPath);



    FlowReturn ProcessPartialDownload();
    std::string mBaseDir;
};

} /* namespace RefPayApp */
#endif /* TMSDOWNLOADFLOW_H */
