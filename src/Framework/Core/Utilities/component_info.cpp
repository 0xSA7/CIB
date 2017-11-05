#include "component_info.h"

#ifndef NO_CONTACT
#include <emv/EMV_CT_Interface.h>
#endif
#ifndef NO_CONTACTLESS
#include <emv/EMV_CTLS_Interface.h>
#endif
#include <html/gui.h>
#include <html/prt.h>

#include "log/liblog.h"
#include "version.h"
//#include "Config/ConfigData.h"
//#include "Config/Keys.h"
//#include "Config/Values.h"
#include "SystemUtils.h"
#include <string.h>


#define STRINGIFY(x) STR(x)
#define STR(x) #x

#ifdef SERVER_CONFIG
const static char* CONFIG_STR = "Client-Server";
#else
const static char* CONFIG_STR = "Monolithic";
#endif
//const static std::string APP_BLD_STR = STRINGIFY(BUILDINFO);
const static std::string APP_VER_STR = STRINGIFY(REL_VER);
//const static std::string GIT_VER_STR = STRINGIFY(GIT_VER);
//const static std::string SW_VER_STR = STRINGIFY(SW_VER);
//const static std::string COMPILED_EMV_VER_STR = STRINGIFY(EMV_VER);
//const static std::string COMPILED_GUI_VER_STR = STRINGIFY(GUI_VER);
//const static std::string COMPILED_PRT_VER_STR = STRINGIFY(PRT_VER);

namespace utility
{
namespace component_info
{

void getEMVversion(std::string& out)
{
	static std::string EMV_LIB_VER = "";

#ifndef NO_CONTACTLESS
	EMV_CTLS_TERMDATA_TYPE ctlsTermData;
	EMV_ADK_INFO resCTLS = EMV_CTLS_GetTermData(&ctlsTermData);
	if (resCTLS == EMV_ADK_OK)
		EMV_LIB_VER = ctlsTermData.FrameworkVersion;
#endif

#ifndef NO_CONTACT
	EMV_CT_TERMDATA_TYPE ctTermData;
	EMV_ADK_INFO resCT = EMV_CT_GetTermData(&ctTermData);
	if (resCT == EMV_ADK_OK)
		EMV_LIB_VER = ctTermData.FrameworkVersion;
#endif

	out = EMV_LIB_VER;
}

void getEMVCtlsversion(std::string& out)
{
    out = "";
#ifndef NO_CONTACTLESS
	EMV_CTLS_TERMDATA_TYPE temp_struct;
	EMV_ADK_INFO res = EMV_CTLS_GetTermData(&temp_struct);
	if (res == EMV_ADK_OK)
	{
		out = temp_struct.FrameworkVersion;
		out += ";";
		out += temp_struct.KernelVersion;
	}
#endif
}

void getEMVContactversion(std::string& out)
{
    out = "";

#ifndef NO_CONTACT
    EMV_CT_TERMDATA_TYPE temp_struct;
    EMV_ADK_INFO res = EMV_CT_GetTermData(&temp_struct);
    if (res == EMV_ADK_OK)
    {
        out = temp_struct.FrameworkVersion;
        out += ";";
        out += temp_struct.KernelVersion;
    }
#endif

}

void getGUIversion(std::string& out)
{
	static std::string GUI_LIB_VER;
	if (GUI_LIB_VER.size() == 0)
	{
		GUI_LIB_VER = vfigui::uiLibVersion();
	}
	out = GUI_LIB_VER;
}

void getPRTversion(std::string& out)
{
	static std::string PRT_LIB_VER;
	if (PRT_LIB_VER.size() == 0)
	{
		PRT_LIB_VER = vfiprt::prtLibVersion();
	}
	out = PRT_LIB_VER;

}

void getVersion(std::string& out, VersionComponent component)
{
	switch (component)
	{
	case vcApp:
		out = BUILD_INFO;
		break;
	case vcBuildConfig:
		out = CONFIG_STR;
		break;
	case vcEMV:
		getEMVversion(out);
		break;
	case vcEMVCtls:
	    getEMVCtlsversion(out);
	    break;
	case vcEMVContact:
	    break;
	case vcGUI:
		getGUIversion(out);
		break;
	case vcPrinter:
		getPRTversion(out);
		break;
	case vcGit:
		out = GIT_REVISION;
		break;
	case vcSoftwareVersion:
		out = SOFTWARE_VERSION;
		break;
	case vcAppVersion:
	    out = APP_VER_STR;
	    break;
	case vcAppBuildDate:
	    out = BUILD_DATE;
	    break;
	case vcAppBuildNumber:
	    out = BUILD_NUMBER;
	    break;
	}
}


void getCurrentVersionInfo(VersionInfo& verInfo)
{
	memset(&verInfo, 0, sizeof(VersionInfo));

	std::string versionStr = "";
	int size = 0;
	utility::component_info::getVersion(versionStr, vcApp);
	size = (versionStr.size()<=sizeof(verInfo.vcApp))? versionStr.size() : sizeof(verInfo.vcApp)-1;
	strncpy(verInfo.vcApp, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcGUI);
	size = (versionStr.size()<=sizeof(verInfo.vcGUI))? versionStr.size() : sizeof(verInfo.vcGUI)-1;
	strncpy(verInfo.vcGUI, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcEMV);
	size = (versionStr.size()<=sizeof(verInfo.vcEMV))? versionStr.size() : sizeof(verInfo.vcEMV)-1;
	strncpy(verInfo.vcEMV, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcEMVContact);
	size = (versionStr.size()<=sizeof(verInfo.vcEMVContact))? versionStr.size() : sizeof(verInfo.vcEMVContact)-1;
	strncpy(verInfo.vcEMVContact, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcEMVCtls);
	size = (versionStr.size()<=sizeof(verInfo.vcEMVCtls))? versionStr.size() : sizeof(verInfo.vcEMVCtls)-1;
	strncpy(verInfo.vcEMVCtls, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcPrinter);
	size = (versionStr.size()<=sizeof(verInfo.vcPrinter))? versionStr.size() : sizeof(verInfo.vcPrinter)-1;
	strncpy(verInfo.vcPrinter, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcBuildConfig);
	size = (versionStr.size()<=sizeof(verInfo.vcBuildConfig))? versionStr.size() : sizeof(verInfo.vcBuildConfig)-1;
	strncpy(verInfo.vcBuildConfig, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcGit);
	size = (versionStr.size()<=sizeof(verInfo.vcGit))? versionStr.size() : sizeof(verInfo.vcGit)-1;
	strncpy(verInfo.vcGit, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcAppBuildNumber);
	size = (versionStr.size()<=sizeof(verInfo.vcAppBuildNumber))? versionStr.size() : sizeof(verInfo.vcAppBuildNumber)-1;
	strncpy(verInfo.vcAppBuildNumber, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcAppBuildDate);
	size = (versionStr.size()<=sizeof(verInfo.vcAppBuildDate))? versionStr.size() : sizeof(verInfo.vcAppBuildDate)-1;
	strncpy(verInfo.vcAppBuildDate, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcAppVersion);
	size = (versionStr.size()<=sizeof(verInfo.vcAppVersion))? versionStr.size() : sizeof(verInfo.vcAppVersion)-1;
	strncpy(verInfo.vcAppVersion, versionStr.c_str(), size);

	utility::component_info::getVersion(versionStr, vcSoftwareVersion);
	size = (versionStr.size()<=sizeof(verInfo.vcSoftwareVersion))? versionStr.size() : sizeof(verInfo.vcSoftwareVersion)-1;
	strncpy(verInfo.vcSoftwareVersion, versionStr.c_str(), size);
}

/**
 * This function saves versions info of all components, and the idea is
 * to check current version on every boot and compare it with what is saved
 * and if different, we assume software is updated (and print, and do what you want)
 */
void saveCurrentVersionInfo(bool softwareUpdateStarted)
{
	// Prepare VersionInfo structure
	VersionInfo verInfo = {NULL};
	utility::component_info::getCurrentVersionInfo(verInfo);
	verInfo.softwareUpdateStarted = softwareUpdateStarted? 1:0;

	// Now save VersionInfo in a binary file, "version.bin" (VERSION_INFO_FILE) in I:15
#ifdef _VRXEVO
	set_group(15);
#endif
	utility::BinFile bFile;
	if (bFile.Open(VERSION_INFO_FILE, false))
	{
		DBGF_TRACE("saveCurrentVersionInfo: created file %s to write current version info", VERSION_INFO_FILE);
		int bytesWritten = bFile.Write(&verInfo, sizeof(VersionInfo));
		DBGF_TRACE("saveCurrentVersionInfo: bFile.Write returned %d", bytesWritten);
		bFile.Close();
	}
	else
	{
		LOGF_ERROR("saveCurrentVersionInfo: Failed to create %s %d", VERSION_INFO_FILE, errno);
	}
#ifdef _VRXEVO
	set_group(1);
#endif
}

bool getSavedVersionInfo(VersionInfo& verInfo)
{
	bool ret = false;

	memset(&verInfo, 0, sizeof(VersionInfo));

	// Now save VersionInfo in a binary file, "version.bin" (VERSION_INFO_FILE) in I:15
#ifdef _VRXEVO
	set_group(15);
#endif
	utility::BinFile bFile;
	if (bFile.Open(VERSION_INFO_FILE, true))
	{
		DBGF_TRACE("getSavedVersionInfo: opened file %s to read current version info", VERSION_INFO_FILE);
		int bytesRead = bFile.Read(&verInfo, sizeof(VersionInfo));
		DBGF_TRACE("getSavedVersionInfo: bFile.Read returned %d", bytesRead);
		bFile.Close();

		ret = (bytesRead == sizeof(VersionInfo));
	}
	else
	{
		LOGF_ERROR("getSavedVersionInfo: Failed to open %s %d", VERSION_INFO_FILE, errno);
	}
#ifdef _VRXEVO
	set_group(1);
#endif
	return ret;
}

bool isSoftwareUpdateAttempted(bool& isSuccess)
{
	isSuccess = false;
	VersionInfo savedVersion = {NULL};
	if (!utility::component_info::getSavedVersionInfo(savedVersion))
	{
		LOGF_ERROR("isSoftwareUpdateAttempted: - getSavedVersionInfo failed, unable to determine if this is new software or not, so assuming it is NOT!");
		return false;
	}

	VersionInfo verInfo = {NULL};
	utility::component_info::getCurrentVersionInfo(verInfo);

	/**
	 * Now compare saved version and current version of each component and
	 * if anything is different, consider it a new version
	 */
	if (strcmp(savedVersion.vcApp, verInfo.vcApp)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcGUI, verInfo.vcGUI)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcEMV, verInfo.vcEMV)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcEMVContact, verInfo.vcEMVContact)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcEMVCtls, verInfo.vcEMVCtls)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcPrinter, verInfo.vcPrinter)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcBuildConfig, verInfo.vcBuildConfig)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcGit, verInfo.vcGit)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcAppBuildNumber, verInfo.vcAppBuildNumber)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcAppBuildDate, verInfo.vcAppBuildDate)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcAppVersion, verInfo.vcAppVersion)) { isSuccess = true; return true; }
	if (strcmp(savedVersion.vcSoftwareVersion, verInfo.vcSoftwareVersion)) { isSuccess = true; return true; }
	if (savedVersion.softwareUpdateStarted==1) { isSuccess = false; return true; } // If none of the above versions got changed, we'll consider s/w update attempted but failed.

	// If nothing changed, and softwareUpdateStarted flag is false, then software update is not even attempted.
	return false;
}

} //namespace component_info
} //namespace utility
