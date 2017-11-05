#ifndef COMPONENT_INFO_H
#define COMPONENT_INFO_H

#include <string>

namespace utility
{
namespace component_info
{

enum VersionComponent
{
    vcApp, vcGUI, vcEMV, vcEMVContact, vcEMVCtls, vcPrinter, vcBuildConfig, vcGit, vcAppBuildNumber, vcAppBuildDate, vcAppVersion, vcSoftwareVersion
};


#define VERSION_INFO_FILE	"version.bin"
struct VersionInfo
{
	char vcApp[64];
	char vcGUI[64];
	char vcEMV[64];
	char vcEMVContact[64];
	char vcEMVCtls[64];
	char vcPrinter[64];
	char vcBuildConfig[64];
	char vcGit[64];
	char vcAppBuildNumber[64];
	char vcAppBuildDate[64];
	char vcAppVersion[64];
	char vcSoftwareVersion[64];
	int	 softwareUpdateStarted;
};

/**
 * @brief Retrieves string containing version number comprised of date, git commit and compilation target
 * @param[in] component constituent of which to version will be returned
 * @param[out] out string for containing version string
 */
void getVersion(std::string& out, VersionComponent component);
void getCurrentVersionInfo(VersionInfo& verInfo);
void saveCurrentVersionInfo(bool softwareUpdateStarted);
bool getSavedVersionInfo(VersionInfo& verInfo);
bool isSoftwareUpdateAttempted(bool& isSuccess);

}
}

#endif
