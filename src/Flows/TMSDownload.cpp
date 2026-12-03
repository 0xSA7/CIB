
#include "TMSDownload.h"
#include <sys/sendfile.h> // sendfile
#include <sys/stat.h>	  // fstat
#include <sys/types.h>	  // fstat
#include <log/liblog.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <agt/svc_tms.h>
#include <log/liblog.h>
#include <html/gui.h>
#include <com/libcom.h>
#include "Framework/Core/TMS/HTTPDownloader.h"

#include <algorithm>
#include <sstream>
#include <fstream>
#include <fcntl.h>

#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework/AppComponents/Config/iConfigProvider.h"
#include "Framework\AppComponents\Config\ConfigINI\ConfigINI.h"
#include "Framework/AppComponents/Acquirer/CIBAcquirer/AcquirerError.h"
#include "ClearBatchFlow.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include <libsecins.h>
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\Views\DataEntryView.h"

#include "Framework\Presentation\Controllers\BViewController.h"
#include "Framework\Presentation\Views\ButtonsView.h"
#include "Framework\Presentation\Views\InputView.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Presentation\Views\ButtonListView.h"
#include "Framework\Presentation\Views\TextInputView.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework\Presentation\Controllers\ButtonsVC.h"
#include "version.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "Framework/AppComponents/Acquirer/CIBAcquirer/Acquirer.h"
#include <com/libcom.h>
#include <html/types.h>
#include <html/gui.h>
#include <agt/svc_tms.h>
#include <sysinfo/mac.h>
#include <sysinfo/sysinfo.h>
#include "Framework\Core\TMS\DBParams.h"
#include "RefPayAppApp.h"
#include "Framework\Core\Shared\FileIO.h"
#include <iomanip>
#include "Framework\Core\Utilities\SystemUtils.h"

extern "C"
{
#include <svc.h>

	//	#include "configIni/configIni.h"
};

namespace RefPayApp
{
#define CONFIG_TEMP_INI "./VHQconfig.ini"
#define TMS_CONFIG_FILE "/mnt/flash/userdata/share/VHQconfig.ini"

	struct tmsEventData *appEvent;
	char complex_status_str[64];
	typedef unsigned int uint32;

#ifndef boolean
#define boolean unsigned char
#define TRUE 1
#define FALSE 0
#endif

#define CHECK_FOR_UPDATES 1
#define PARTIAL_DOWNLOAD 2
#define FULL_DOWNLOAD 3

	boolean waiting_for_usr_response = FALSE;
	int EVTflag;
	static boolean backup_active = FALSE;
	static char SVRInstance[MAX_SERVER_INSTANCE_NAME_LEN];

#ifdef _VRXEVO
#define APP_PARM_DATA_FILE "I:/AppParmFile.dat"
#else
#define APP_PARM_DATA_FILE "/tmp/share/AppParmFile.dat"
#endif

#define APP_PARM_DATA_FILE_TEST_DATA "test.ini SHA-1 1234567890123456789012345678901234567890"

	struct tmsAppParameter custom_parameters[5];
	static int app_Registered = 0;
#define SEND_DEFINED_NUM_PARAMS 0
#define NUM_DIAG_PARAMS_TO_SEND 10000

	static int get_Success = 0;
	static int set_Success = 0;
	static int call_Success = 0;

	//////////////////

	//////////Functions

	static std::string secInsError_to_string(int aSecInstError)
	{
		std::string lSecInsErrMsg;
		switch (aSecInstError)
		{

		case ERROR_SECINS_NO_MEMORY: // (ERROR_SECINS + 0)   /**< Memory allocation failure */
			lSecInsErrMsg = "Memory allocation failure";
			break;
		case ERROR_SECINS_MKDIR: // (ERROR_SECINS + 1)   /**< Failed to make directory */
			lSecInsErrMsg = "Failed to make directory";
			break;
		case ERROR_SECINS_FILE_AUTH: // (ERROR_SECINS + 2)   /**< Failed to authenticate package */
			lSecInsErrMsg = "Failed to authenticate package";
			break;
		case ERROR_SECINS_MOUNT_RFS: // (ERROR_SECINS + 3)   /**< Failed to mount file system */
			lSecInsErrMsg = "Failed to mount file system";
			break;
		case ERROR_SECINS_INVALID_INIT_FILE: // (ERROR_SECINS + 4)   /**< System init file not found */
			lSecInsErrMsg = "System init file not found";
			break;
		case ERROR_SECINS_PATHNAME_TOO_LONG: // (ERROR_SECINS + 5)   /**< Pathname too long */
			lSecInsErrMsg = "Pathname too long";
			break;
		case ERROR_SECINS_CHROOT: // (ERROR_SECINS + 6)   /**< Switch root operation failed */
			lSecInsErrMsg = "Switch root operation failed";
			break;
		case ERROR_SECINS_EXEC_INIT: // (ERROR_SECINS + 7)   /**< Failed to run the system init file */
			lSecInsErrMsg = "Failed to run the system init file";
			break;
		case ERROR_SECINS_OPENDIR: // (ERROR_SECINS + 8)   /**< Failed to open directory */
			lSecInsErrMsg = "Failed to open directory";
			break;
		case ERROR_SECINS_RENAME_DIR: // (ERROR_SECINS + 9)   /**< Failed to rename directory */
			lSecInsErrMsg = "Failed to rename directory";
			break;

		case ERROR_SECINS_CHMOD: // (ERROR_SECINS + 10)  /**< Failed to set file permissions */
			lSecInsErrMsg = "Failed to set file permissions";
			break;
		case ERROR_SECINS_CHOWN: // (ERROR_SECINS + 11)  /**< Failed to set file ownership */
			lSecInsErrMsg = "Failed to set file ownership";
			break;
		case ERROR_SECINS_FILE_CREATE: // (ERROR_SECINS + 12)  /**< Failed to create file */
			lSecInsErrMsg = "Failed to create file";
			break;
		case ERROR_SECINS_FILE_OPEN: // (ERROR_SECINS + 13)  /**< Failed to open file */
			lSecInsErrMsg = "Failed to open file";
			break;
		case ERROR_SECINS_FILE_WRITE: // (ERROR_SECINS + 14)  /**< Failed to write file */
			lSecInsErrMsg = "Failed to write file";
			break;
		case ERROR_SECINS_NO_SIG: // (ERROR_SECINS + 15)  /**< No package signature file */
			lSecInsErrMsg = "No package signature file";
			break;
		case ERROR_SECINS_NO_PKG: // (ERROR_SECINS + 16)  /**< No matching package file with signature */
			lSecInsErrMsg = "No matching package file with signature";
			break;
		case ERROR_SECINS_INVALID_FILENAME: // (ERROR_SECINS + 17)  /**< Invalid p7s signature filename */
			lSecInsErrMsg = "Invalid p7s signature filename";
			break;
		case ERROR_SECINS_INVALID_INSTALL: // (ERROR_SECINS + 18)  /**< Installed package is invalid */
			lSecInsErrMsg = "Installed package is invalid";
			break;
		case ERROR_SECINS_INVALID_INI_SECTION: // (ERROR_SECINS + 19)  /**< Invalid ini file section */
			lSecInsErrMsg = "Invalid ini file section";
			break;

		case ERROR_SECINS_MKNOD: // (ERROR_SECINS + 20)  /**< Filed to create device node */
			lSecInsErrMsg = "Filed to create device node";
			break;
		case ERROR_SECINS_INVALID_INI_PROPERTY: // (ERROR_SECINS + 21)  /**< Invalid ini file property */
			lSecInsErrMsg = "Invalid ini file property";
			break;
		case ERROR_SECINS_NO_CONTROL_FILE: // (ERROR_SECINS + 22)  /**< No control file in package */
			lSecInsErrMsg = "No control file in package";
			break;
		case ERROR_SECINS_INVALID_CONTROL_FILE: // (ERROR_SECINS + 23)  /**< Invalid control file in package */
			lSecInsErrMsg = "Invalid control file in package";
			break;
		case ERROR_SECINS_CREATE_CONTROL_FILE: // (ERROR_SECINS + 24)  /**< Failed to install control file */
			lSecInsErrMsg = "Failed to install control file";
			break;
		case ERROR_SECINS_OLD_PKG_VERSION: // (ERROR_SECINS + 25)  /**< More up-to-date package already installed */
			lSecInsErrMsg = "More up-to-date package already installed";
			break;
		case ERROR_SECINS_INVALID_PKG_TYPE: // (ERROR_SECINS + 26)  /**< Invalid package type */
			lSecInsErrMsg = "Invalid package type";
			break;
		case ERROR_SECINS_EXTRACT_PKG_CONTROL: // (ERROR_SECINS + 27)  /**< Failed to extract pkg CONTROL dir */
			lSecInsErrMsg = "Failed to extract pkg CONTROL dir";
			break;
		case ERROR_SECINS_EXTRACT_PKG: // (ERROR_SECINS + 28)  /**< Failed to extract package archive */
			lSecInsErrMsg = "Failed to extract package archive";
			break;
		case ERROR_SECINS_INVALID_PKG: // (ERROR_SECINS + 29)  /**< Invalid package */
			lSecInsErrMsg = "Invalid package";
			break;

		case ERROR_SECINS_PKG_LIST: // (ERROR_SECINS + 30)  /**< Failed to read pkg contents */
			lSecInsErrMsg = "Failed to read pkg contents";
			break;
		case ERROR_SECINS_PKG_FILENAME_TOO_LONG: // (ERROR_SECINS + 31)  /**< Package filename too long */
			lSecInsErrMsg = "Package filename too long";
			break;
		case ERROR_SECINS_INSTALL_CONTROL_FILE: // (ERROR_SECINS + 32)  /**< Failed to install pkg control file */
			lSecInsErrMsg = "Failed to install pkg control file";
			break;
		case ERROR_SECINS_INSTALL_PKG: // (ERROR_SECINS + 33)  /**< Failed to install pkg */
			lSecInsErrMsg = "Failed to install pkg";
			break;
		case ERROR_SECINS_INSTALL_SIG: // (ERROR_SECINS + 34)  /**< Failed to install pkg signature */
			lSecInsErrMsg = "Failed to install pkg signature";
			break;
		case ERROR_SECINS_PKG_NOT_FOUND: // (ERROR_SECINS + 35)  /**< Incomplete pkg install */
			lSecInsErrMsg = "Incomplete pkg install";
			break;
		case ERROR_SECINS_ADD_GROUP: // (ERROR_SECINS + 36)  /**< Failed to add group */
			lSecInsErrMsg = "Failed to add group";
			break;
		case ERROR_SECINS_ADD_USER: // (ERROR_SECINS + 37)  /**< Failed to add user */
			lSecInsErrMsg = "Failed to add user";
			break;
		case ERROR_SECINS_ADD_SHADOW: // (ERROR_SECINS + 38)  /**< Failed to add shadow password entry */
			lSecInsErrMsg = "Failed to add shadow password entry";
			break;
		case ERROR_SECINS_GET_USER: // (ERROR_SECINS + 39)  /**< User not found */
			lSecInsErrMsg = "User not found";
			break;

		case ERROR_SECINS_GET_GROUP: // (ERROR_SECINS + 40)  /**< Group not found */
			lSecInsErrMsg = "Group not found";
			break;
		case ERROR_SECINS_PROCESS_FORK: // (ERROR_SECINS + 41)  /**< */
			lSecInsErrMsg = "SECINS_PROCESS_FORK : 41";
			break;
		case ERROR_SECINS_CHECK_GRSEC: // (ERROR_SECINS + 42)  /**< Grsecuity policy check failed */
			lSecInsErrMsg = "Grsecuity policy check failed";
			break;
		case ERROR_SECINS_START_GRSEC: // (ERROR_SECINS + 43)  /**< Failed to enable Grsecurity */
			lSecInsErrMsg = "Failed to enable Grsecurity";
			break;
		case ERROR_SECINS_FORK: // (ERROR_SECINS + 44)  /**< Failed to create child process */
			lSecInsErrMsg = "Failed to create child process";
			break;
		case ERROR_SECINS_GET_RESOURCE: // (ERROR_SECINS + 45)  /**< Failed to get system resource limits */
			lSecInsErrMsg = "Failed to get system resource limits";
			break;
		case ERROR_SECINS_SETSID: // (ERROR_SECINS + 46)  /**< Failed to create new session */
			lSecInsErrMsg = "Failed to create new session";
			break;
		case ERROR_SECINS_START_LINE_TOO_LONG: // (ERROR_SECINS + 47)  /**< Start file line too long */
			lSecInsErrMsg = "Start file line too long";
			break;
		case ERROR_SECINS_START_LINE_INVALID: // (ERROR_SECINS + 48)  /**< Start file line invalid */
			lSecInsErrMsg = "Start file line invalid";
			break;
		case ERROR_SECINS_START_ENTRY_UNKNOWN: // (ERROR_SECINS + 49)  /**< Start file entry unknown */
			lSecInsErrMsg = "Start file entry unknown";
			break;

		case ERROR_SECINS_EXEC_APP: // (ERROR_SECINS + 50)  /**< Failed to start app */
			lSecInsErrMsg = "Failed to start app";
			break;
		case ERROR_SECINS_MODE_APP: // (ERROR_SECINS + 51)  /**< Start file entry not executable */
			lSecInsErrMsg = "Start file entry not executable";
			break;
		case ERROR_SECINS_SYMLINK: // (ERROR_SECINS + 52)  /**< Failed to create symlink */
			lSecInsErrMsg = "Failed to create symlink";
			break;
		case ERROR_SECINS_INVALID_INSTALL_FILE: // (ERROR_SECINS + 53)  /**< Invalid install archive type */
			lSecInsErrMsg = "Invalid install archive type";
			break;
		case ERROR_SECINS_EXTRACT_INSTALL_FILE: // (ERROR_SECINS + 54)  /**< Failed to extract download file */
			lSecInsErrMsg = "Failed to extract download file";
			break;
		case ERROR_SECINS_INVALID_PKG_FORMAT: // (ERROR_SECINS + 55)  /**< Invalid package file type */
			lSecInsErrMsg = "Invalid package file type";
			break;
		case ERROR_SECINS_AUTH_GID: // (ERROR_SECINS + 56)  /**< Invalid filetype for authing */
			lSecInsErrMsg = "Invalid filetype for authing";
			break;
		case ERROR_SECINS_ADD_CERT: // (ERROR_SECINS + 57)  /**< Failed to add Certificate */
			lSecInsErrMsg = "Failed to add Certificate";
			break;
		case ERROR_SECINS_PATCH_VERSION: // (ERROR_SECINS + 58)  /**< Patch SrcVersion does not match the installed pkg */
			lSecInsErrMsg = "Patch SrcVersion does not match the installed pkg";
			break;
		case ERROR_SECINS_PATCH: // (ERROR_SECINS + 59)  /**< Failed to patch package */
			lSecInsErrMsg = "Failed to patch package";
			break;

		case ERROR_SECINS_START_SVCSEC: // (ERROR_SECINS + 60)  /**< Failed to start svcsec application */
			lSecInsErrMsg = "Failed to start svcsec application";
			break;
		case ERROR_SECINS_INVALID_CERT: // (ERROR_SECINS + 61)  /**< Invalid cert file */
			lSecInsErrMsg = "Invalid cert file";
			break;
		case ERROR_SECINS_PUT_ENV: // (ERROR_SECINS + 62)  /**< Failed to process package config file */
			lSecInsErrMsg = "Failed to process package config file";
			break;
		case ERROR_SECINS_SET_USER: // (ERROR_SECINS + 63)  /**< Failed to set user id */
			lSecInsErrMsg = "Failed to set user id";
			break;
		case ERROR_SECINS_INVALID_PKG_CATEGORY: // (ERROR_SECINS + 64)  /**< Invalid package category specified */
			lSecInsErrMsg = "Invalid package category specified";
			break;
		case ERROR_SECINS_INVALID_CMD: // (ERROR_SECINS + 65)  /**< Invalid command in remove file */
			lSecInsErrMsg = "Invalid command in remove file";
			break;
		case ERROR_SECINS_INVALID_BUNDLE_FILE: // (ERROR_SECINS + 66)  /**< Invalid bundle file */
			lSecInsErrMsg = "Invalid bundle file";
			break;
		case ERROR_SECINS_EXTRACT_BUNDLE_CONTROL: // (ERROR_SECINS + 67)  /**< Failed to extract bundle control file */
			lSecInsErrMsg = "Failed to extract bundle control file";
			break;
		case ERROR_SECINS_INVALID_BUNDLE_USER: // (ERROR_SECINS + 68)  /**< Invalid bundle user specified */
			lSecInsErrMsg = "Invalid bundle user specified";
			break;
		case ERROR_SECINS_INVALID_PKG_USER: // (ERROR_SECINS + 69)  /**< Package user does not match bundle user */
			lSecInsErrMsg = "Package user does not match bundle user";
			break;

		case ERROR_SECINS_NO_BUNDLE: // (ERROR_SECINS + 70)  /**< No bundle file matching bundle p7s signature */
			lSecInsErrMsg = "No bundle file matching bundle p7s signature";
			break;
		case ERROR_SECINS_OPEN_SOCKET: // (ERROR_SECINS + 71)  /**< Failed to open socket */
			lSecInsErrMsg = "Failed to open socket";
			break;
		case ERROR_SECINS_BIND_FAILURE: // (ERROR_SECINS + 72)  /**< Failed to bind unix domain address */
			lSecInsErrMsg = "Failed to bind unix domain address";
			break;
		case ERROR_SECINS_UNKNOWN_MSG: // (ERROR_SECINS + 73)  /**< Unknown secure installer msg */
			lSecInsErrMsg = "Unknown secure installer msg";
			break;
		case ERROR_SECINS_MSG_SND: // (ERROR_SECINS + 74)  /**< Failed to send API response msg */
			lSecInsErrMsg = "Failed to send API response msg";
			break;
		case ERROR_SECINS_MSG_RCV: // (ERROR_SECINS + 75)  /**< Failed to read API msg */
			lSecInsErrMsg = "Failed to read API msg";
			break;
		case ERROR_SECINS_MSG_SIZE: // (ERROR_SECINS + 76)  /**< API message too big */
			lSecInsErrMsg = "API message too big";
			break;
		case ERROR_SECINS_RESP_SIZE: // (ERROR_SECINS + 77)  /**< API response message too big */
			lSecInsErrMsg = "API response message too big";
			break;
		case ERROR_SECINS_INVALID_RESP: // (ERROR_SECINS + 78)  /**< Invalid API response */
			lSecInsErrMsg = "Invalid API response";
			break;
		case ERROR_SECINS_FILE_READ: // (ERROR_SECINS + 79)  /**< Failed to read file */
			lSecInsErrMsg = "Failed to read file";
			break;

		case ERROR_SECINS_FILE_RENAME: // (ERROR_SECINS + 80)  /**< Failed to rename file */
			lSecInsErrMsg = "Failed to rename file";
			break;
		case ERROR_SECINS_USER_APP_START: // (ERROR_SECINS + 81)  /**< Failed to start app */
			lSecInsErrMsg = "Failed to start app";
			break;
		case ERROR_SECINS_GET_CWD: // (ERROR_SECINS + 82)  /**< Failed to get current working dir */
			lSecInsErrMsg = "Failed to get current working dir";
			break;
		case ERROR_SECINS_INVALID_PARAM: // (ERROR_SECINS + 83)  /**< Invalid parameter specified */
			lSecInsErrMsg = "Invalid parameter specified";
			break;
		case ERROR_SECINS_NOT_ALLOWED: // (ERROR_SECINS + 84)  /**< Permission denied */
			lSecInsErrMsg = "Permission denied";
			break;
		case ERROR_SECINS_SYSMODE_START: // (ERROR_SECINS + 85)  /**< No sysmode loaded */
			lSecInsErrMsg = "No sysmode loaded";
			break;
		case ERROR_SECINS_INVALID_PKGLIST: // (ERROR_SECINS + 86)  /**< Package list file invalid */
			lSecInsErrMsg = "Package list file invalid";
			break;
		case ERROR_SECINS_SOCK_LISTEN: // (ERROR_SECINS + 87)  /**< Failed to setup API socket */
			lSecInsErrMsg = "Failed to setup API socket";
			break;
		case ERROR_SECINS_CONNECT_FAIL: // (ERROR_SECINS + 88)  /**< Failed to connect to secins API socket */
			lSecInsErrMsg = "Failed to connect to secins API socket";
			break;
		case ERROR_SECINS_PATCH_APPLIED: // (ERROR_SECINS + 89)  /**< Low Layer patch already applied */
			lSecInsErrMsg = "Low Layer patch already applied";
			break;
		case ERROR_SECINS_RELOAD_GRSEC: // (ERROR_SECINS + 90)  /**< Failed to reload the grsecurity policy */
			lSecInsErrMsg = "Failed to reload the grsecurity policy";
			break;
		case ERROR_SECINS_CREATE_GRSEC_FILE: // (ERROR_SECINS + 91)  /**< Failed to create grsec policy file */
			lSecInsErrMsg = "Failed to create grsec policy file";
			break;
		case ERROR_SECINS_GRSEC_SUBJECT: // (ERROR_SECINS + 92)  /**< Subject in grsec file does not exist */
			lSecInsErrMsg = "Subject in grsec file does not exist";
			break;
		case ERROR_SECINS_INVALID_POLICY_FILE: // (ERROR_SECINS + 93)  /**< Invalid grsec policy file */
			lSecInsErrMsg = "Invalid grsec policy file";
			break;
		case ERROR_SECINS_INVALID_OBJECT: // (ERROR_SECINS + 94)  /**< Object in grsec file invalid or not allowed */
			lSecInsErrMsg = "Object in grsec file invalid or not allowed";
			break;
		case ERROR_SECINS_INVALID_OBJECT_MODE: // (ERROR_SECINS + 95)  /**< Object mode in grsec file not allowed */
			lSecInsErrMsg = "Object mode in grsec file not allowed";
			break;
		case ERROR_SECINS_NO_POLICY_FILE: // (ERROR_SECINS + 96)  /**< System grsec policy file not found */
			lSecInsErrMsg = "System grsec policy file not found";
			break;
		case ERROR_SECINS_INVALID_CAPABILITY: // (ERROR_SECINS + 97)  /**< Capability in grsec file not allowed */
			lSecInsErrMsg = "Capability in grsec file not allowed";
			break;
		case ERROR_SECINS_OBJECT_NOT_HIDDEN: // (ERROR_SECINS + 98)  /**< Object in grsec file must be hidden */
			lSecInsErrMsg = "Object in grsec file must be hidden";
			break;
		case ERROR_SECINS_OBJECT_NOT_FOUND: // (ERROR_SECINS + 99)  /**< Required object in grsec file not found */
			lSecInsErrMsg = "Required object in grsec file not found";
			break;

		case ERROR_SECINS_FILE_CAPS: // (ERROR_SECINS + 100) /**< Failed to add file capabilities */
			lSecInsErrMsg = "Failed to add file capabilities";
			break;
		case ERROR_SECINS_SUBJECT_MODE: // (ERROR_SECINS + 101) /**< Invalid subject mode in grsec file */
			lSecInsErrMsg = "Invalid subject mode in grsec file";
			break;
		case ERROR_SECINS_REMOVE_USER: // (ERROR_SECINS + 102) /**< Failed to remove user */
			lSecInsErrMsg = "Failed to remove user";
			break;
		case ERROR_SECINS_REMOVE_GROUP: // (ERROR_SECINS + 103) /**< Failed to remove group */
			lSecInsErrMsg = "Failed to remove group";
			break;
		case ERROR_SECINS_PID_NOT_FOUND: // (ERROR_SECINS + 104) /**< Process does not exist */
			lSecInsErrMsg = "Process does not exist";
			break;
		case ERROR_SECINS_SIGNAL_FAIL: // (ERROR_SECINS + 105) /**< Failed to send signal */
			lSecInsErrMsg = "Failed to send signal";
			break;
		case ERROR_SECINS_LOAD_VSS: // (ERROR_SECINS + 106) /**< Failed to load VSS script to vault */
			lSecInsErrMsg = "Failed to load VSS script to vault";
			break;
		case ERROR_SECINS_UNSIGNED_PKG_USER: // (ERROR_SECINS + 107) /**< Unsigned pkg being installed by invalid user */
			lSecInsErrMsg = "Unsigned pkg being installed by invalid user";
			break;
		case ERROR_SECINS_PATCH_AUTH: // (ERROR_SECINS + 108) /**< Failed to auth patched pkg */
			lSecInsErrMsg = "Failed to auth patched pkg";
			break;
		case ERROR_SECINS_EXTRACT_PATCH_CONTROL: // (ERROR_SECINS + 109) /**< Failed to extract control file from patched pkg */
			lSecInsErrMsg = "Failed to extract control file from patched pkg";
			break;

		case ERROR_SECINS_GRSEC_ENTRY_UNKNOWN: // (ERROR_SECINS + 110) /**< grsec file entry unknown */
			lSecInsErrMsg = "grsec file entry unknown";
			break;
		case ERROR_SECINS_FILE_DELETE: // (ERROR_SECINS + 111) /**< Failed to delete file */
			lSecInsErrMsg = "Failed to delete file";
			break;
		case ERROR_SECINS_NO_SRC_PKG: // (ERROR_SECINS + 112) /**< Package to be patched does not exist */
			lSecInsErrMsg = "Package to be patched does not exist";
			break;
		case ERROR_SECINS_NO_SRC_BUNDLE: // (ERROR_SECINS + 113) /**< Bundle to be patched does not exist */
			lSecInsErrMsg = "Bundle to be patched does not exist";
			break;
		case ERROR_SECINS_BUNDLE_VERSION: // (ERROR_SECINS + 114) /**< Higher bundle version already installed */
			lSecInsErrMsg = "Higher bundle version already installed";
			break;
		case ERROR_SECINS_BUNDLE_SRCVERSION: // (ERROR_SECINS + 115) /**< Bundle SrcVersion does not match the installed bundle */
			lSecInsErrMsg = "Bundle SrcVersion does not match the installed bundle";
			break;
		case ERROR_SECINS_WRONG_BUNDLE: // (ERROR_SECINS + 116) /**< Package being installed already exists in a different bundle */
			lSecInsErrMsg = "Package being installed already exists in a different bundle";
			break;
		case ERROR_SECINS_TOKEN_FAIL: // (ERROR_SECINS + 117) /**< Failed to install feature enablement token */
			lSecInsErrMsg = "Failed to install feature enablement token";
			break;
		case ERROR_SECINS_BUNDLE_CHANGED: // (ERROR_SECINS + 118) /**< Reloading same bundle version with different pkg versions */
			lSecInsErrMsg = "Reloading same bundle version with different pkg versions";
			break;
		case ERROR_SECINS_BUNDLE_NOT_CHANGED: // (ERROR_SECINS + 119) /**< New bundle version with same pkg versions */
			lSecInsErrMsg = "New bundle version with same pkg versions";
			break;
		case ERROR_SECINS_MANU_MODE: // (ERROR_SECINS + 120) /**< Not allowed when unit in manufacture mode */
			lSecInsErrMsg = "Not allowed when unit in manufacture mode";
			break;
		case ERROR_SECINS_MANU_MODE_REQD: // (ERROR_SECINS + 121) /**< Not allowed when unit not in manufacture mode */
			lSecInsErrMsg = "Not allowed when unit not in manufacture mode";
			break;
		case ERROR_SECINS_INVALID_UMASK: // (ERROR_SECINS + 122) /**< Invalid umask in package, must be octal */
			lSecInsErrMsg = "Invalid umask in package, must be octal";
			break;
		case ERROR_SECINS_FILE_SEEK: // (ERROR_SECINS + 123) /**< File seek operation failed */
			lSecInsErrMsg = "File seek operation failed";
			break;
		case ERROR_SECINS_MODULE_NOT_FOUND: // (ERROR_SECINS + 124) /**< Module not installed */
			lSecInsErrMsg = "Module not installed";
			break;
		case ERROR_SECINS_INVALID_HMAC_CFG: // (ERROR_SECINS + 125) /**< HMAC config file missing or invalid */
			lSecInsErrMsg = "HMAC config file missing or invalid";
			break;
		case ERROR_SECINS_HMAC_SETUP: // (ERROR_SECINS + 126) /**< Vault HMAC setup error */
			lSecInsErrMsg = "Vault HMAC setup error";
			break;
		case ERROR_SECINS_HMAC_CHECK: // (ERROR_SECINS + 127) /**< Vault HMAC check error */
			lSecInsErrMsg = "Vault HMAC check error";
			break;
		case ERROR_SECINS_CERT_NOT_FOUND: // (ERROR_SECINS + 128) /**< Certificate not found */
			lSecInsErrMsg = "Certificate not found";
			break;
		case ERROR_SECINS_BUNDLE_NOT_FOUND: // (ERROR_SECINS + 129) /**< Bundle not found */
			lSecInsErrMsg = "Bundle not found";
			break;
		case ERROR_SECINS_TARGET_ERROR: // (ERROR_SECINS + 130) /**< Not installing as target not met */
			lSecInsErrMsg = "Not installing as target not met";
			break;
		case ERROR_SECINS_REG_CALLBACK: // (ERROR_SECINS + 131) /**< Failed to register callback(full table) */
			lSecInsErrMsg = "Failed to register callback(full table)";
			break;
		case ERROR_SECINS_SET_RESOURCE: // (ERROR_SECINS + 132) /**< Failed to set system resource */
			lSecInsErrMsg = "Failed to set system resource";
			break;
		case ERROR_SECINS_PATCHLIST_FILE: //	(ERROR_SECINS + 133)
			lSecInsErrMsg = "SECINS_PATCHLIST_FILE : 133";
			break;
		case ERROR_SECINS_SHA_COMPUTE: //(ERROR_SECINS + 134)
			lSecInsErrMsg = "SECINS_SHA_COMPUTE : 134";
			break;
		case ERROR_SECINS_SHA_MISMATCH: //(ERROR_SECINS + 135)
			lSecInsErrMsg = "SECINS_SHA_MISMATCH : 135";
			break;
		case ERROR_SECINS_COMPRESS_PKG: //(ERROR_SECINS + 136)
			lSecInsErrMsg = "SECINS_COMPRESS_PKG : 136";
			break;
		case ERROR_SECINS_FILE_COPY: //(ERROR_SECINS + 137)
			lSecInsErrMsg = "SECINS_FILE_COPY : 137";
			break;
		case ERROR_SECINS_IS_APP_DEV: //	(ERROR_SECINS + 138)
			lSecInsErrMsg = "SECINS_IS_APP_DEV :138";
			break;
		case ERROR_SECINS_APP_DEV_TOKEN: //(ERROR_SECINS + 139)
			lSecInsErrMsg = "SECINS_APP_DEV_TOKEN : 139";
			break;
		case ERROR_SECINS_APP_DEV_CERTS: //(ERROR_SECINS + 140)
			lSecInsErrMsg = "SECINS_APP_DEV_CERTS : 140";
			break;
		case ERROR_SECINS_DEL_CERTFILE: //(ERROR_SECINS + 141)
			lSecInsErrMsg = "SECINS_DEL_CERTFILE : 141";
			break;
		case ERROR_SECINS_APP_DEV_SVID: //(ERROR_SECINS + 142)
			lSecInsErrMsg = "SECINS_APP_DEV_SVID : 142";
			break;
		case ERROR_SECINS_SPARSE_PATCH: //(ERROR_SECINS + 143)
			lSecInsErrMsg = "SECINS_SPARSE_PATCH : 143";
			break;
		case ERROR_SECINS_HMAC_KEY_TOO_LONG: //(ERROR_SECINS + 146)
			lSecInsErrMsg = "SECINS_HMAC_KEY_TOO_LONG : 146";
			break;
		case ERROR_SECINS_VER_NOT_SUPPORTED: // (ERROR_SECINS + 147)
			lSecInsErrMsg = "SECINS_VER_NOT_SUPPORTED : 147";
			break;

		case ERROR_SECINS_NO_KEY_ELEMENT: // (ERROR_SECINS + 148)
			lSecInsErrMsg = "SECINS_NO_KEY_ELEMENT : 148";
			break;
		case ERROR_SECINS_NOT_SUPPORTED: // (ERROR_SECINS + 149)
			lSecInsErrMsg = "SECINS_NOT_SUPPORTED : 149";
			break;
		case ERROR_SECINS_PARSING_ERROR: // (ERROR_SECINS + 150)
			lSecInsErrMsg = "SECINS_PARSING_ERROR : 150";
			break;
		case ERROR_SECINS_INVALID_CMS: // (ERROR_SECINS + 151)
			lSecInsErrMsg = "SECINS_INVALID_CMS : 151";
			break;
		case ERROR_SECINS_INSTALL_TR34JSON: // (ERROR_SECINS + 152)
			lSecInsErrMsg = "SECINS_INSTALL_TR34JSON : 152";
			break;
		case ERROR_SECINS_INVALID_RETVAL: // (ERROR_SECINS + 153)
			lSecInsErrMsg = "SECINS_INVALID_RETVAL : 153";
			break;

		case ERROR_SECINS_LOW_LAYER_INSTALL: //(ERROR_SECINS + 154) /* Low layer images failed to install */
			lSecInsErrMsg = "Low layer images failed to install";
			break;
		case ERROR_SECINS_NO_SN_MATCH: //(ERROR_SECINS + 155) /* VRK bundle did not contain file for this unit */
			lSecInsErrMsg = "VRK bundle did not contain file for this unit";
			break;
		case ERROR_SECINS_INSTALL_BUSY_SYSTEM: //(ERROR_SECINS + 156) /* Do not install as the critical section on by some user */
			lSecInsErrMsg = "Do not install as the critical section on by some user";
			break;
		case ERROR_SECINS_DL_ERROR: //(ERROR_SECINS + 157) /* Dynamic lib errors */
			lSecInsErrMsg = "Dynamic lib errors";
			break;
		case ERROR_SECINS_READ_LL_IMAGE: //(ERROR_SECINS + 158) /**< Failed to read lowlayer image from flash */
			lSecInsErrMsg = "Failed to read lowlayer image from flash";
			break;
		case ERROR_SECINS_FILE_TRUNCATE: //(ERROR_SECINS + 159) /**< Failed to truncate file */
			lSecInsErrMsg = "Failed to truncate file";
			break;
		case ERROR_SECINS_FILE_MMAP: //(ERROR_SECINS + 160)
			lSecInsErrMsg = "SECINS_FILE_MMAP : 160";
			break;
		case ERROR_SECINS_FILE_STAT: //(ERROR_SECINS + 161)
			lSecInsErrMsg = "SECINS_FILE_STAT : 161";
			break;

		case ERROR_SECINS_INSTSTAT_FAIL: //(ERROR_SECINS + 162)
			lSecInsErrMsg = "SECINS_INSTSTAT_FAIL : 162";
			break;
		case ERROR_SECINS_CRITSEC_OP_FAILED: //(ERROR_SECINS + 163)
			lSecInsErrMsg = "SECINS_CRITSEC_OP_FAILED : 163";
			break;
		default:
			lSecInsErrMsg = "Unknown error!";
			break;
		}

		return lSecInsErrMsg;
	}

	int CopyFile(const char *src, const char *dst)
	{

		int source = open(src, O_RDONLY, 0);
		int dest = open(dst, O_WRONLY | O_CREAT | O_EXCL /*| O_TRUNC/**/, 0755);

		// struct required, rationale: function stat() exists also
		struct stat stat_source;
		fstat(source, &stat_source);

		int rc = sendfile(dest, source, 0, stat_source.st_size);

		close(source);
		close(dest);

		return rc;
	}
	void createParamList(struct tmsAppInfo *appInfo, uint32 param_mask)
	{
		int i, entry_index;
		int num_params = 0;
		struct tmsAppParameter *parameter_array = NULL;

		/* Find out how many parameters to send */
		for (i = 0; i < (int)(sizeof(custom_parameters) / sizeof(struct tmsAppParameter)); i++)
		{
			if (custom_parameters[i].parameterType & param_mask)
			{
				num_params++;
				// LOGF_INFO("%s: custom_parameter[%d] (type = %d) matches mask 0x%08x - num_params incremented to %d", __FUNCTION__, i, custom_parameters[i].parameterType, param_mask, num_params);
			}
		}

#if SEND_DEFINED_NUM_PARAMS
		if (param_mask & TMS_PARAMETER_TYPE_DIAGNOSTIC)
		{
			LOGF_INFO("%s: Allocating %d bytes for %d parameters", __FUNCTION__, NUM_DIAG_PARAMS_TO_SEND * sizeof(struct tmsAppParameter), NUM_DIAG_PARAMS_TO_SEND);
			parameter_array = malloc(NUM_DIAG_PARAMS_TO_SEND * sizeof(struct tmsAppParameter));
		}
		else
#endif
		{
			LOGF_INFO("%s: Allocating %d bytes for %d parameters", __FUNCTION__, num_params * sizeof(struct tmsAppParameter), num_params);
			parameter_array = (struct tmsAppParameter *)malloc(num_params * sizeof(struct tmsAppParameter));
		}
		if (parameter_array)
		{
			memset(parameter_array, 0, (num_params * sizeof(struct tmsAppParameter)));
			for (i = 0, entry_index = 0; ((i < (int)(sizeof(custom_parameters) / (int)sizeof(struct tmsAppParameter))) && (entry_index < num_params)); i++)
			{
				if (custom_parameters[i].parameterType & param_mask)
				{
					// LOGF_INFO("%s: custom_parameter[%d] (type = %d) matches mask 0x%08x - adding to index %d", __FUNCTION__, i, custom_parameters[i].parameterType, param_mask, entry_index);
					memcpy(&parameter_array[entry_index], &custom_parameters[i], sizeof(struct tmsAppParameter));
					entry_index++;
				}
			}
			appInfo->parameterCount = num_params;
		}
		else
			appInfo->parameterCount = 0;

#if SEND_DEFINED_NUM_PARAMS
		if (param_mask & TMS_PARAMETER_TYPE_DIAGNOSTIC)
		{
			for (entry_index = num_params; entry_index < NUM_DIAG_PARAMS_TO_SEND; entry_index++)
			{
				struct tmsAppParameter temp_param;

				sprintf(temp_param.parameterName, "temp_parm_%d", entry_index);
				sprintf(temp_param.parameterValue, "%d", entry_index);
				temp_param.parameterType = TMS_PARAMETER_TYPE_DIAGNOSTIC;
				// LOGF_INFO("%s: adding temp_parm %s to index %d", __FUNCTION__, temp_param.parameterName, entry_index);
				memcpy(&parameter_array[entry_index], &temp_param, sizeof(struct tmsAppParameter));
			}
			appInfo->parameterCount = NUM_DIAG_PARAMS_TO_SEND;
		}
#endif

		appInfo->parameterList = parameter_array;
	}

	using namespace RefPayApp;
	TMSDownloadFlow::TMSDownloadFlow() : BaseFlow()
	{

		params.type = common::TMS_MENU;
		params.name = "TMS Download";

		mBaseDir = "./flash/" + getApplication()->getApplicationBaseDire();
		std::string Deftrx;
		AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_DEFTRX, Deftrx);
		if (Deftrx == "2")
		{
			utility::SystemUtils::checkSwitchMPGSSIM(true);
		}
	}
	TMSDownloadFlow::TMSDownloadFlow(std::string aBaseDir) : BaseFlow()
	{

		params.type = common::TMS_MENU;
		params.name = "TMS Download";

		mBaseDir = "./flash/" + aBaseDir;
		std::string Deftrx;
		AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_DEFTRX, Deftrx);
		if (Deftrx == "2")
		{
			utility::SystemUtils::checkSwitchMPGSSIM(true);
		}
	}
	TMSDownloadFlow::~TMSDownloadFlow()
	{
		std::string Deftrx;
		AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_DEFTRX, Deftrx);
		if (Deftrx == "2")
		{
			utility::SystemUtils::checkSwitchMPGSSIM(false);
		}

		// TODO Auto-generated destructor stub
	}
	static char *msgType_to_string(int msgType)
	{

		memset(complex_status_str, 0, sizeof(complex_status_str));
		switch (msgType)
		{
		case TMS_EVT_CALL_SERVER_RESPONSE:
			strcpy(complex_status_str, "Call Server");
			return complex_status_str;
		case TMS_EVT_SET_APP_STATE:
			strcpy(complex_status_str, "Get APP State");
			return complex_status_str;
		case TMS_EVT_GET_TMS_CONFIG_RESPONSE:
			strcpy(complex_status_str, "Get TMS Config");
			return complex_status_str;
		case TMS_EVT_SET_TMS_CONFIG_RESPONSE:
			strcpy(complex_status_str, "Set TMS Config");
			return complex_status_str;
		case TMS_EVT_SET_APP_INFO:
			strcpy(complex_status_str, "Get APP Info");
			return complex_status_str;
		case TMS_EVT_SET_PARM_LIST:
			strcpy(complex_status_str, "Get Parameter List");
			return complex_status_str;
		case TMS_EVT_GET_FILE:
			strcpy(complex_status_str, "Get File");
			return complex_status_str;
		case TMS_EVT_PUT_FILE:
			strcpy(complex_status_str, "Put File");
			return complex_status_str;
		case TMS_EVT_DEL_FILE:
			strcpy(complex_status_str, "Delete File");
			return complex_status_str;
		case TMS_EVT_NOTIFICATION:
			strcpy(complex_status_str, "Event Notfication");
			return complex_status_str;
		case TMS_EVT_DO_TRANSACTION:
			strcpy(complex_status_str, "Do Transaction");
			return complex_status_str;
		case TMS_EVT_REGISTER_APP_RESPONSE:
			strcpy(complex_status_str, "Register");
			return complex_status_str;
		case TMS_EVT_UNREGISTER_APP_RESPONSE:
			strcpy(complex_status_str, "Un-Register");
			return complex_status_str;
		case TMS_EVT_GET_SERVER_INSTANCE:
			strcpy(complex_status_str, "Get Srv Inst");
			return complex_status_str;
		case TMS_EVT_LOCK_SERVER_INSTANCE:
			strcpy(complex_status_str, "Lock Srv Inst");
			return complex_status_str;
		case TMS_EVT_RELEASE_SERVER_INSTANCE:
			strcpy(complex_status_str, "Release Srv Inst");
			return complex_status_str;
		case TMS_EVT_APP_ALERT_RESULT:
			strcpy(complex_status_str, "App Event Result");
			return complex_status_str;
		default:
			strcpy(complex_status_str, "Unknown");
			return complex_status_str;
		}
	}
	static char *status_to_string(int status)
	{
		memset(complex_status_str, 0, sizeof(complex_status_str));
		switch (status)
		{
		case TMS_STATUS_SUCCESS:
			strcpy(complex_status_str, "Success");
			return complex_status_str;
		case TMS_STATUS_ERROR:
			strcpy(complex_status_str, "Error");
			return complex_status_str;
		case TMS_STATUS_UNSUPPORTED_FEATURE:
			strcpy(complex_status_str, "Unsupported Feature");
			return complex_status_str;
		case TMS_STATUS_CONTENT_AVAILABLE:
			strcpy(complex_status_str, "Content Avaliable");
			return complex_status_str;
		case TMS_STATUS_NO_CONSUMER:
			strcpy(complex_status_str, "No Consumer");
			return complex_status_str;
		case TMS_STATUS_FILENAME_ERROR:
			strcpy(complex_status_str, "Filename ERROR");
			return complex_status_str;
		case TMS_STATUS_CONTENT_FAILURE:
			strcpy(complex_status_str, "Status Content Failure");
			return complex_status_str;
		case TMS_STATUS_MSGQ_FAILURE:
			strcpy(complex_status_str, "Message Queue FAILURE");
			return complex_status_str;
		case TMS_STATUS_MSGSND_FAILURE:
			strcpy(complex_status_str, "Message Send FAILURE");
			return complex_status_str;
		case TMS_STATUS_MSGRCV_FAILURE:
			strcpy(complex_status_str, "Message Receive FAILURE");
			return complex_status_str;
		case TMS_STATUS_APP_EVENT_AVAIL:
			strcpy(complex_status_str, "App Event Available");
			return complex_status_str;
		case TMS_STATUS_REQUESTED:
			strcpy(complex_status_str, "Requested");
			return complex_status_str;
		case TMS_STATUS_REGISTER_FAIL:
			strcpy(complex_status_str, "Register Fail");
			return complex_status_str;
		case TMS_STATUS_REGISTER_NAME_TOO_LONG:
			strcpy(complex_status_str, "Register Name Too Long");
			return complex_status_str;
		case TMS_STATUS_EINVAL:
			strcpy(complex_status_str, "Error in Value");
			return complex_status_str;
		case TMS_STATUS_AGENT_NOT_RUNNING:
			strcpy(complex_status_str, "Agent Not Running");
			return complex_status_str;
		case TMS_STATUS_SERVER_INSTANCE_ERROR:
			strcpy(complex_status_str, "Srv Inst Error");
			return complex_status_str;
		case TMS_STATUS_SERVER_INSTANCE_LOCK_ERROR:
			strcpy(complex_status_str, "Srv Inst Lock Error");
			return complex_status_str;
		case TMS_STATUS_SERVER_INSTANCE_LOCK_TIMEOUT_ERROR:
			strcpy(complex_status_str, "Srv Inst Lock Timeout Error");
			return complex_status_str;
		case TMS_STATUS_SERVER_INSTANCE_ALREADY_LOCKED:
			strcpy(complex_status_str, "Srv Inst Already Locked");
			return complex_status_str;
		case TMS_STATUS_SERVER_INSTANCE_MAX_LOCK_REQ_EXCEEDED:
			strcpy(complex_status_str, "Too Many SrvInst Lock Requests");
			return complex_status_str;
		case TMS_STATUS_SERVER_INSTANCE_UNLOCK_ERROR:
			strcpy(complex_status_str, "Srv Inst Unlock Error");
			return complex_status_str;
		case TMS_STATUS_SERVER_INSTANCE_CONFIG_LOAD_ERROR:
			strcpy(complex_status_str, "Srv Inst Config Load Error");
			return complex_status_str;
		default:
			sprintf(complex_status_str, "Unknown (%d)", status);
			return complex_status_str;
		}
	}
	static int HandleApplicationEvent(struct tmsEventData eventData)
	{
		int param_count;
		int ret_val, result;
		int fd;
		char disp_str[256];
		char param_file_copy_name[MAX_TMS_FILENAME_LENGTH];
		struct tmsAppInfo appInfo;

		appEvent = &eventData;

		LOGF_INFO("%s: Received App Message - %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
		LOGF_INFO("Event Status = %s [%d]", status_to_string(appEvent->status), appEvent->status);
		LOGF_INFO("Event Type = %s [%d]", msgType_to_string(appEvent->evtType), appEvent->evtType);
		LOGF_INFO("Handle = %d", appEvent->handle);
		LOGF_INFO("Filename = %s", appEvent->filename);
		LOGF_INFO("FileLocation = %s", appEvent->filepath);
		LOGF_INFO("Event Mask = 0x%08x", appEvent->eventMask);
		LOGF_INFO("Transaction Type = %s", appEvent->transactionType);

		switch (appEvent->evtType)
		{
		case TMS_EVT_CALL_SERVER_RESPONSE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			if (appEvent->status == TMS_STATUS_SUCCESS)
			{
				sprintf(disp_str, "Call Server SUCCESSFUL");
				generic::StatusVC::displaySplashScreen("Call Server SUCCESSFUL", 0);
			}
			else
			{
				sprintf(disp_str, "Call Server FAILED");
			}

			LOGF_INFO("%s: ** %s", __FUNCTION__, disp_str);
			break;

		case TMS_EVT_SET_APP_STATE:
			LOGF_INFO("%s: Handling %s - eventMask = 0x%08x", __FUNCTION__, msgType_to_string(appEvent->evtType), appEvent->eventMask);
			/* Call service to set app state */

			LOGF_INFO("%s: Calling tms_setApplicationState(%d, APP_STATUS_FREE)", __FUNCTION__, appEvent->handle);
			ret_val = tms_setApplicationState(appEvent->handle, APP_STATUS_FREE);
			sprintf(disp_str, "tms_setApplicationState() returned %s", status_to_string(ret_val));
			LOGF_INFO("%s: ** %s", __FUNCTION__, disp_str);
			break;

		case TMS_EVT_GET_TMS_CONFIG_RESPONSE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			if (appEvent->status == TMS_STATUS_SUCCESS)
			{
				sprintf(disp_str, "Get Config Location SUCCESSFUL");
				LOGF_INFO("%s: ** %s", __FUNCTION__, disp_str);

				// generic::StatusVC::displaySplashScreen("Get Config Location SUCCESSFUL" , 0);
				if (strlen(appEvent->filename))
				{
					// generic::StatusVC::displaySplashScreen(appEvent->filename ,10);

					sprintf(disp_str, "Config file located at %s", appEvent->filename);
					remove("./flash/vhqcopy.ini");
					sleep(2);

					CopyFile(appEvent->filename, "./flash/vhqcopy.ini");
					sleep(2);

					remove("/mnt/flash/userdata/share/vhqcopyOrg.ini");
					sleep(2);

					CopyFile(appEvent->filename, "/mnt/flash/userdata/share/vhqcopyOrg.ini");
					sleep(2);
					get_Success = 1;
				}
				else
				{
					sprintf(disp_str, "No Config File Location Returned");
					// generic::StatusVC::displaySplashScreen("No Config File Location Returned" ,10);
				}
			}
			else
			{
				sprintf(disp_str, "Get Config Location FAILED");
				// generic::StatusVC::displaySplashScreen("Get Config Location FAILED" ,10);
			}

			LOGF_INFO("%s ** %s", __FUNCTION__, disp_str);
			break;

		case TMS_EVT_SET_TMS_CONFIG_RESPONSE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Call service to set app state */

			sprintf(disp_str, "Config Update returned %s", status_to_string(appEvent->status));
			// if(!strcpy(status_to_string(appEvent->status),"Success")){
			set_Success = 1;
			//}

			// generic::StatusVC::displaySplashScreen(disp_str ,20);
			LOGF_INFO("%s: ** %s", __FUNCTION__, disp_str);
			break;

		case TMS_EVT_SET_APP_INFO:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Call service to set app state */
			memset(&appInfo, 0, sizeof(struct tmsAppInfo));

			createParamList(&appInfo, appEvent->eventMask);

			LOGF_INFO("%s: Calling tms_setApplicationInfo(%d) - appInfo.parameterCount = %d, appInfo.parameterList = 0x%08x", __FUNCTION__, appEvent->handle,
					  appInfo.parameterCount, (uint32)appInfo.parameterList);
			for (param_count = 0; param_count < appInfo.parameterCount; param_count++)
			{
				LOGF_INFO("\tParameter %d: name = %s, value = %s, type = %d", param_count, appInfo.parameterList[param_count].parameterName,
						  appInfo.parameterList[param_count].parameterValue, appInfo.parameterList[param_count].parameterType);
			}

			ret_val = tms_setApplicationInfo(appEvent->handle, appInfo);
			sprintf(disp_str, "tms_setApplicationInfo() returned %s", status_to_string(ret_val));
			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_SET_PARM_LIST:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Call service to set parameter list */
			fd = open(APP_PARM_DATA_FILE, O_RDWR | O_CREAT | O_TRUNC);

			if (fd != -1)
			{
				write(fd, APP_PARM_DATA_FILE_TEST_DATA, strlen(APP_PARM_DATA_FILE_TEST_DATA));
				close(fd);
			}
			LOGF_INFO("%s: Calling tms_setApplicationParameterList(%d, 1, %s)", __FUNCTION__, appEvent->handle, APP_PARM_DATA_FILE);
			ret_val = tms_setApplicationParameterList(appEvent->handle, 1, APP_PARM_DATA_FILE);
			sprintf(disp_str, "tms_setApplicationParameterList() returned %s", status_to_string(ret_val));
			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_GET_FILE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Make sure filename is valid */
			if (strcmp(appEvent->filename, "test.ini") == 0)
			{
				int copy_result;
#ifdef _VRXEVO
				sprintf(param_file_copy_name, "I:/test.ini");
				LOGF_INFO("%s: Copying %s to %s", __FUNCTION__, appEvent->filename, param_file_copy_name);
				copy_result = file_copy("test.ini", param_file_copy_name);
				LOGF_INFO("%s: Copy result = %d", __FUNCTION__, copy_result);
#else
				sprintf(param_file_copy_name, "/tmp/share/test.ini");
				LOGF_INFO("%s: Copying %s to %s\n", __FUNCTION__, appEvent->filename, param_file_copy_name);
				copy_result = CopyFile("./test.ini", param_file_copy_name);
				LOGF_INFO("%s: Copy result = %d\n", __FUNCTION__, copy_result);
#endif
				if (copy_result == 0)
					result = TMS_STATUS_SUCCESS;
				else
				{
					LOGF_INFO("Error %d copying test.ini to %s", copy_result, param_file_copy_name);
					result = TMS_STATUS_ERROR;
				}
			}
			else
			{
				LOGF_INFO("%s: Invalid parameter File to Get - %s", __FUNCTION__, appEvent->filename);
				result = TMS_STATUS_FILENAME_ERROR;
			}

			LOGF_INFO("%s: Calling tms_getApplicationFileAvailable(%d, %s, %s, TRUE)", __FUNCTION__, appEvent->handle, status_to_string(result), param_file_copy_name);
			ret_val = tms_getApplicationFileAvailable(appEvent->handle, result, param_file_copy_name, TRUE);

			sprintf(disp_str, "tms_getApplicationFileAvailable() returned %s", status_to_string(ret_val));
			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_PUT_FILE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));

			if (strcmp(appEvent->filename, "test.ini") == 0)
			{
				int copy_result;
#ifdef _VRXEVO
				sprintf(param_file_copy_name, "test.ini");
				LOGF_INFO("%s: Copying %s to %s", __FUNCTION__, appEvent->filename, param_file_copy_name);
				copy_result = file_copy(appEvent->filename, param_file_copy_name);
				LOGF_INFO("%s: Copy result = %d", __FUNCTION__, copy_result);
#else
				sprintf(param_file_copy_name, "./flash/test.ini");
				LOGF_INFO("%s: Copying %s to %s", __FUNCTION__, appEvent->filename, param_file_copy_name);
				copy_result = CopyFile(appEvent->filename, "./flash/test.ini");
				LOGF_INFO("%s: Copy result = %d\n", __FUNCTION__, copy_result);
#endif
				if (copy_result == 0)
					result = TMS_STATUS_SUCCESS;
				else
				{
					sprintf(disp_str, "Error %d copying %s to %s", copy_result, appEvent->filename, param_file_copy_name);
					result = TMS_STATUS_ERROR;
				}

				LOGF_INFO("%s: Calling tms_setFileOperationResult(%d, %s, TMS_EVT_PUT_FILE)", __FUNCTION__, appEvent->handle, status_to_string(result));
				ret_val = tms_setFileOperationResult(appEvent->handle, result, TMS_EVT_PUT_FILE);

				if (result == TMS_STATUS_SUCCESS)
					sprintf(disp_str, "tms_setFileOperationResult() returned %s", status_to_string(ret_val));
				else
				{
				}
				LOGF_INFO("%s", disp_str);
			}
			else
			{
				result = TMS_STATUS_ERROR;
			}
			break;

		case TMS_EVT_DEL_FILE:
			LOGF_INFO("%s: Handling %s - Delete Filename = %s", __FUNCTION__, msgType_to_string(appEvent->evtType), appEvent->filename);
			/* Call service and just respond with a SUCCESS message */
			LOGF_INFO("%s: Calling tms_setFileOperationResult(%d, TMS_STATUS_ERROR, TMS_EVT_DEL_FILE) - svc_tms_tester does not delete files", __FUNCTION__, appEvent->handle);
			ret_val = tms_setFileOperationResult(appEvent->handle, TMS_STATUS_ERROR, TMS_EVT_DEL_FILE);
			sprintf(disp_str, "tms_setFileOperationResult() returned %s", status_to_string(ret_val));
			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_NOTIFICATION:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Just display a message with the notification event */
			memset(disp_str, 0, sizeof(disp_str));
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_REBOOT_DEVICE)
			{
				strcat(disp_str, "Device Rebooting ");
				EVTflag = TMS_EVENT_NOTIFY_REBOOT_DEVICE;
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_RESTART_APPS)
			{
				struct tmsReturn tms_ret;
				strcat(disp_str, "Restarting Apps ");
				LOGF_INFO("svc_tms_tester: Un-Registering App %s", "svc_tms_tester");
				tms_ret = tms_unregisterApplication("tms_tester12");
				if (tms_ret.status == TMS_STATUS_REQUESTED)
					LOGF_INFO("svc_tms_tester: Un-Register requested");

				EVTflag = TMS_EVENT_NOTIFY_RESTART_APPS;
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_DOWNLOAD_STARTED)
			{
				strcat(disp_str, "Download Started-file=");
				strcat(disp_str, appEvent->filename);
				strcat(disp_str, " ");
				EVTflag = TMS_EVENT_NOTIFY_DOWNLOAD_STARTED;
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_DOWNLOAD_PERCENT)
			{
				char percent_str[16];
				sprintf(percent_str, "%d", appEvent->notificationData.downloadPercent);
				strcat(disp_str, "Download Percent Update-file=");
				strcat(disp_str, appEvent->filename);
				strcat(disp_str, "at ");
				strcat(disp_str, percent_str);
				strcat(disp_str, " percent ");
				generic::StatusVC::displaySplashScreen("Downloading application..." + std::to_string(appEvent->notificationData.downloadPercent) + " %", appEvent->notificationData.downloadPercent);

				EVTflag = TMS_EVENT_NOTIFY_DOWNLOAD_PERCENT;
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_DOWNLOAD_COMPLETE)
			{
				strcat(disp_str, "Download Complete-file=");
				strcat(disp_str, appEvent->filename);
				strcat(disp_str, " ");
				EVTflag = TMS_EVENT_NOTIFY_DOWNLOAD_COMPLETE;

				if (strlen(appEvent->filename) > 0)
				{
					sprintf(param_file_copy_name, "/tmp/share/%s", appEvent->filename);
					int copy_result = CopyFile(appEvent->filename, param_file_copy_name);
					LOGF_INFO("%s: Copy result = %d\n", __FUNCTION__, copy_result);
				}
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_INSTALL_DOWNLOAD)
			{
				strcat(disp_str, "Installing downloaded file - ");
				strcat(disp_str, appEvent->filename);
				strcat(disp_str, " ");
				generic::StatusVC::displaySplashScreen("Installing Application", 100);
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_MAINTENANCE_END)
			{
				strcat(disp_str, "Maintenance Completed");
				strcat(disp_str, " ");
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_HEARTBEAT_RESULT)
			{
				strcat(disp_str, "Heartbeat Completed - ");
				if (appEvent->status == TMS_STATUS_SUCCESS)
					strcat(disp_str, "SUCCESSFUL");
				else
					strcat(disp_str, "FAILURE");
				strcat(disp_str, " ");
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_CLOCK_UPDATE)
			{
				strcat(disp_str, "Clock Updated ");
				strcat(disp_str, " ");
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_CONTACT_SERVER_START)
			{
				strcat(disp_str, "Contacting Server");
				strcat(disp_str, " ");
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_CONTACT_SERVER_END)
			{
				strcat(disp_str, "Server Contact Complete");
				strcat(disp_str, " ");

				// system("chmod u+x ./flash/comms_Config.db");

				// TMSDownloadFlow flow;
				// flow.Process_Params("P");

				AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_CHECKUPDATE), "1");
				call_Success = 1;
				// svcRestart();
				utility::util::terminalRestart();
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_CONTACT_SERVER_APPROVAL)
			{
				/* Should never get this notification.  It is a duplicate of CONTACT_SERVER_START, but when registering
				for this notifcation, it means the app wants to approve server contact */
				strcat(disp_str, "Contact Server Approval");
				strcat(disp_str, " ");
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_CONTENT_UPDATES)
			{
				strcat(disp_str, "Content Update");
				strcat(disp_str, " ");
			}

			if (appEvent->eventMask & TMS_EVENT_NOTIFY_CLOCK_UPDATE)
			{
				strcat(disp_str, "Clock Updated ");
				strcat(disp_str, " ");
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_SERVER_ERRORS)
			{
				char temp_str[128];

				LOGF_INFO("%s: Server Error Notification - Error = %s (%d)", __FUNCTION__, appEvent->filename, appEvent->status);
				sprintf(temp_str, "Server Error %d", appEvent->status);
				strcat(disp_str, temp_str);
				strcat(disp_str, " ");
			}
			if (appEvent->eventMask & TMS_EVENT_NOTIFY_INSTALL_STATUS)
			{
				strcat(disp_str, "TMS_EVENT_NOTIFY_INSTALL_STATUS");
				strcat(disp_str, " ");
				generic::StatusVC::displaySplashScreen("Installing Application", 100);
			}

			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_DO_TRANSACTION:
			LOGF_INFO("%s: Handling %s - transaction = %s", __FUNCTION__, msgType_to_string(appEvent->evtType), appEvent->transactionType);
			/* Call service and just respond with a SUCCESS message */

			LOGF_INFO("%s: Calling tms_setTransactionResult(%d, TMS_STATUS_SUCCESS)", __FUNCTION__, appEvent->handle);
			ret_val = tms_setTransactionResult(appEvent->handle, TMS_STATUS_SUCCESS);

			sprintf(disp_str, "tms_setTransactionResult() returned %s", status_to_string(ret_val));
			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_REGISTER_APP_RESPONSE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			if (appEvent->status == TMS_STATUS_SUCCESS)
				sprintf(disp_str, "Registration SUCCESSFUL");
			else
				sprintf(disp_str, "Registration FAILED");

			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_UNREGISTER_APP_RESPONSE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			if (appEvent->status == TMS_STATUS_SUCCESS)
			{
				sprintf(disp_str, "Un-Registration SUCCESSFUL");
			}
			else
			{
				sprintf(disp_str, "Un-Registration FAILED");
			}
			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_GET_SERVER_INSTANCE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Call service to set app state */
			if (appEvent->status == TMS_STATUS_SUCCESS)
			{
				sprintf(disp_str, "GetServerInstance returned %s SUCCESSFULLY", appEvent->filename);
				memset(SVRInstance, 0, sizeof(SVRInstance));
				strcpy(SVRInstance, appEvent->filename);
			}
			else
				sprintf(disp_str, "GetServerInstance returned ERROR %s", status_to_string(appEvent->status));

			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_LOCK_SERVER_INSTANCE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Call service to set app state */
			if (appEvent->status == TMS_STATUS_SUCCESS)
			{
				backup_active = TRUE;
				strcpy(SVRInstance, appEvent->filename);
				sprintf(disp_str, "LockServerInstance 'backup' SUCCESSFUL - Old Instance = %s", SVRInstance);
			}
			else
				sprintf(disp_str, "LockServerInstance returned ERROR %s", status_to_string(appEvent->status));

			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_RELEASE_SERVER_INSTANCE:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Call service to set app state */
			if (appEvent->status == TMS_STATUS_SUCCESS)
			{
				if (backup_active)
				{
					backup_active = FALSE;
					sprintf(disp_str, "ReleaseServerInstance 'backup' %s SUCCESSFUL", appEvent->filename);
				}
			}
			else
				sprintf(disp_str, "ReleaseServerInstance returned ERROR %s", status_to_string(appEvent->status));

			LOGF_INFO("%s", disp_str);
			break;

		case TMS_EVT_APP_ALERT_RESULT:
			LOGF_INFO("%s: Handling %s", __FUNCTION__, msgType_to_string(appEvent->evtType));
			/* Call service to set app state */
			if (appEvent->status == TMS_STATUS_SUCCESS)
			{
				sprintf(disp_str, "App Alert sent SUCCESSFULLY");
			}
			else
				sprintf(disp_str, "App Alert ERROR %s", status_to_string(appEvent->status));

			LOGF_INFO("%s", disp_str);
			break;
		}

		LOGF_INFO("%s: returning from handler", __FUNCTION__);
		// uiDisplay(1, uiPrint(" Handler: %s", disp_str));
		//	generic::AlertMessageViewController::displayStatus("TMS",std::string(disp_str));

		return 0;
	}
	int TMSCallServer()
	{
		struct tmsReturn tms_ret;

		LOGF_INFO("--> %s", __FUNCTION__);
		if (app_Registered)
		{

			// Set Config from DB
			// TMSDownloadFlow flow;
			// flow.ApplyTMSconfig();

			LOGF_INFO("VHQ_TEST_APP: calling server");
			// uiDisplay(0, "calling server ...");
			sleep(2);
			tms_ret = tms_callServer(0);
			if (tms_ret.status == TMS_STATUS_REQUESTED)
			{
				LOGF_INFO("Call server requested/n");
				LOGF_INFO("VHQ_TEST_APP: server call requested");
				//	uiConfirm("continue","Server call requested successfully!");

				// generic::StatusVC::displayWaitingStatus("TMS","PLEASE WAIT","DOWNLOADING");
				/*generic::StatusVC statusMsg;

				statusMsg.setStyle(generic::WAIT_STYLE);
				statusMsg.setTitle("TMS");
				statusMsg.setHeader("PLEASE WAIT");
				statusMsg.setMessage("DOWNLOADING");
				statusMsg.executeAsMessage();*/
				do
				{
					sleep(1);
				} while (call_Success != 1);
			}
			else
			{
				LOGF_INFO("Call server failed/n");
				LOGF_INFO("VHQ_TEST_APP: server call request FAILED (tms_ret.status = %d)!!!!", errno);
				// uiConfirm("continue","Server call request FAILED!");

				// generic::AlertMessageViewController::displayError("TMS", "CALL Server Failed");
			}
		}
		else
		{
			LOGF_INFO("ERROR: APP is not registered!");
			// uiConfirm("continue","ERROR: APP is not registered!");
			// generic::AlertMessageViewController::displayError("TMS", "APP is not registered!");
		}

		LOGF_INFO("<-- %s", __FUNCTION__);
		return 0;
	}

	int TMSCheckForUpdates()
	{
		struct tmsReturn tms_ret;

		LOGF_INFO("--> %s", __FUNCTION__);
		if (app_Registered)
		{
			LOGF_INFO("VHQ_TEST_APP: calling server");
			// uiDisplay(0, "calling server ...");
			sleep(2);
			tms_ret = tms_callServer2(0, 1);
			if (tms_ret.status == TMS_STATUS_REQUESTED)
			{
				LOGF_INFO("Call server requested/n");
				LOGF_INFO("VHQ_TEST_APP: server call requested");
				//	uiConfirm("continue","Server call requested successfully!");

				// generic::StatusVC::displayWaitingStatus("TMS","PLEASE WAIT","DOWNLOADING");
			}
			else
			{
				LOGF_INFO("Call server failed/n");
				LOGF_INFO("VHQ_TEST_APP: server call request FAILED (tms_ret.status = %d)!!!!", errno);
				// uiConfirm("continue","Server call request FAILED!");

				// generic::AlertMessageViewController::displayError("TMS", "CALL Server Failed");
				// generic::StatusVC::displayWaitingStatus("TMS","Status","CALL Server Failed");
			}
		}
		else
		{
			LOGF_INFO("ERROR: APP is not registered!");
			// uiConfirm("continue","ERROR: APP is not registered!");
			// generic::AlertMessageViewController::displayError("TMS", "APP is not registered!");
		}

		LOGF_INFO("<-- %s", __FUNCTION__);
		return 0;
	}

	int TMSDownloadFlow::ApplyConfigtoDB()
	{
		DBParams dbp;
		int ret = dbp.ProcessConfigParams(mBaseDir);
		return ret;
	}

	int TMSDownloadFlow::SelectDownloadType()
	{
		generic::ButtonsVC applSelectVC;
		applSelectVC.setTitle("Select Download");
		applSelectVC.setMessage("Select Download Type");

		applSelectVC.addButton(generic::Button("Check for updates", CHECK_FOR_UPDATES));
		applSelectVC.addButton(generic::Button("Partial Download", PARTIAL_DOWNLOAD));
		applSelectVC.addButton(generic::Button("Full Download", FULL_DOWNLOAD));
		applSelectVC.execute();

		// Process returns
		if (applSelectVC.getReturnType() != VC_EVT_RET_VALUE)
		{
			DBGF_TRACE("Select Download failed %d", applSelectVC.getReturnType());
			if (applSelectVC.getReturnType() == VC_EVT_RET_BACK_BUTTON)
				return -1;
		}

		generic::Button item = applSelectVC.getSelectedButton();
		DBGF_TRACE("Download Type Selected Is %d", item.Retcode);

		return item.Retcode;
	}

	FlowReturn TMSDownloadFlow::execute()
	{
		int DldType = SelectDownloadType();
		if (DldType <= 0)
			return FLOW_RET_FAIL;

		switch (DldType)
		{
		case CHECK_FOR_UPDATES:
			CheckForUpdates();
			break;
		case PARTIAL_DOWNLOAD:
			Execute_PartialDld();
			break;
		case FULL_DOWNLOAD:
			Execute_FullDld();
			break;
		}

		return FLOW_RET_OK;
	}

	FlowReturn TMSDownloadFlow::CheckForUpdates()
	{
		std::string conPath = "";
		conPath = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMS);

		int index = 0;
		index = conPath.find("com/");
		if (index != string::npos)
		{
			string c = conPath.substr(index);
			conPath = c;
		}

		std::string IP = "";
		std::string sPort = "";
		std::string TID = "";

		AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
		AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);
		// port = std::stoi(sPort);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), TID);

		IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL)
		{
			DBGF_TRACE("Acquirer is not setup");
			generic::AlertMessageViewController::displayError("TMS", "Failed to Connect");
			return FLOW_RET_FAIL;
		}
		// Download
		if (ProcessUpdateCheck(IP, sPort, TID))
			return FLOW_RET_OK;

		return FLOW_RET_FAIL;
	}
	int TMSDownloadFlow::ProcessUpdateCheck(std::string IP, std::string Port, std::string TID)
	{
		std::string rsp;

		std::string term_model = "";
		std::string OSVersion = "";
		std::string POSSerial = "";
		std::string DateTime;

		// http://192.168.160.246:3000/vericentreautomationserver/CheckUpdateHandler.asmx/IsUpdateAvailable?ReqPktId=V200T3GDE&TerminalId=5555555
		//&TerminalTime=21091027074412&NonBusinessHours=200-800&SerialNumber=325-600-257&DownloadMedium=GPRS&OSVersion=31010600

		// http://192.168.160.246:8094/VeriCentreAutomationServer/CheckUpdateHandler.asmx?op=IsUpdateAvailable
		// VeriCentreAutomationServer/CheckUpdateHandler.asmx/IsUpdateAvailable?SerialNumber=string&ReqPktId=string&TerminalId=string&TerminalTime=string&NonBusinessHours=string&DownloadMedium=string&OSVersion=string
		int result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_OS_VERSION, OSVersion);
		LOGF_ERROR("sysGetPropertyString return = [%d], OS Version = [%s]", result, OSVersion.c_str());
		result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_MODEL_NAME, term_model);
		result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_SERIALNO, POSSerial);
		LOGF_INFO("SYS_PROP_HW_SERIALNO returns %s", POSSerial.c_str());
		utility::getCurrentDateTime(utility::YYYYMMDDHHMMSS, DateTime);

		// generic::AlertMessageViewController::displayError("Update Check",term_model);
		term_model.erase(std::remove_if(term_model.begin(), term_model.end(), ::isspace), term_model.end());

		// generic::AlertMessageViewController::displayError("Update Check2",term_model);

		/*for(size_t index = term_model.find(' ');index != std::string::npos;index = term_model.find(' ')){
			term_model.replace(index,1,"%20");
		}*/

		std::string URL = "http://";
		URL.append(IP);
		URL.append(":");
		URL.append(Port);
		URL.append("/VeriCentreAutomationServer/CheckUpdateHandler.asmx/IsUpdateAvailable?SerialNumber=");
		URL.append(POSSerial);
		URL.append("&ReqPktId=");
		URL.append(term_model);
		URL.append("&TerminalId=");
		URL.append(TID);
		URL.append("&TerminalTime=");
		URL.append(DateTime);
		URL.append("&NonBusinessHours=2200-0800");
		URL.append("&OSVersion=");
		URL.append(OSVersion);
		URL.append("&DownloadMedium=GPRS");

		HTTPDownloader downloader;
		// new*
		bool ret = downloader.Download(URL, rsp, m_FlowContainer);
		//
		if (ret)
		{
			// LOGF_INFO("checkForUpdate = %s", rsp.c_str());
			if (rsp.find("<ErrorMessage>") != std::string::npos)
			{
				int startPos = rsp.find("<ErrorMessage>") + 14;
				int endPos = rsp.find("</ErrorMessage>");
				std::string errorMessage = rsp.substr(startPos, endPos - startPos);
				generic::AlertMessageViewController::displayError("Update Check", errorMessage);
				// svcRestart();
				// utility::util::terminalRestart();
				return 0;
			}
			else
			{
				// generic::AlertMessageViewController::displayNotification("Update Check","Application Update Available");
				return 1;
			}
		}
		else
		{
			generic::AlertMessageViewController::displayError("Update Check", "Failed to Check Update");
			// svcRestart();
			// utility::util::terminalRestart();
		}

		return 0;
	}
	bool TMSDownloadFlow::SendConfirmUpdate()
	{

		AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_CHECKUPDATE), "1");
		std::string conPath = "";
		conPath = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMS);

		int index = 0;
		index = conPath.find("com/");
		if (index != string::npos)
		{
			string c = conPath.substr(index);
			conPath = c;
		}

		std::string IP = "";
		std::string sPort = "";
		std::string TID = "";
		std::string APPName = "";
		std::string term_model = "";
		std::string rsp;
		AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
		AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), TID);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), APPName);
		int result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_MODEL_NAME, term_model);
		term_model.erase(std::remove_if(term_model.begin(), term_model.end(), ::isspace), term_model.end());

		std::string URL = "http://";
		URL.append(IP);
		URL.append(":");
		URL.append(sPort);
		URL.append("/download-app/TerminalServices.asmx/UpdateTerminalDateTime?terminalId=");
		URL.append(TID);
		URL.append("&famnm=");
		URL.append(term_model);
		URL.append("&&appnm=");
		URL.append(APPName);

		HTTPDownloader downloader;
		// new*
		bool ret = downloader.Download(URL, rsp, m_FlowContainer);
		//
		if (ret)
		{
			if (rsp.find("success") != std::string::npos)
			{
				AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_CHECKUPDATE), "0");
				return true;
			}
		}
		return false;
	}
	bool isSlave()
	{

		bool isSlave = false;
		std::string data = "";
		std::string col(config::CONFIG_ACQUIRER_MAPPS);
		col.append("1");
		AppComponents::getInstance()->getConfig()->get(col, data);
		if (data.length() <= 0 && data != "NA")
			isSlave = true;
		return isSlave;
	}
	FlowReturn TMSDownloadFlow::DoCheckUpdate()
	{

		FlowReturn TMSResult_overall = FLOW_RET_FAIL;
		std::string lAppName;
		int lNumberOfApps = getApplication()->getApplicationsCount();
		int ind = 0;
		bool isMultiapps = false;
		std::string currentBaseDir = "";
		std::string checkUpdate = "";
		mMasterDir = "";

		do
		{
			//			sleep(2);
			currentBaseDir.clear();
			checkUpdate.clear();
			mBaseDir = BASE_DIR;
			if (lNumberOfApps > 0)
			{
				vfiafc::AppStrct lApp;
				ind++;
				if (SUCCESS == getApplication()->getApplicationByIndex(lApp, ind))
				{
					getApplication()->switchApplication(lApp.BaseDir);
					isMultiapps = true;
					currentBaseDir = lApp.BaseDir;
					if (!isSlave())
						mMasterDir = lApp.BaseDir;
					mBaseDir += lApp.BaseDir;
				}
				else
				{
					lNumberOfApps--;
					continue;
				}
			}
			// check if initialization needed
			std::string lInitialized;
			std::string aMedia = "";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_TMS, aMedia);
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_DISPNAME), lAppName);
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INIT, lInitialized);
			if ((lInitialized == "" || lInitialized == "0") && (aMedia == "" || aMedia == "ETH/TMS"))
			{

				std::string disName = "";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);
				generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
			}
			else if ((SOFTWARE_VERSION == "0.00.00.00"))
			{
				generic::AlertMessageViewController::displayNotification("Update Check", lAppName + " " + "Application (F) Update needed");
				if (Process_Params("F") != FLOW_RET_OK)
				{
					lNumberOfApps--;
					continue;
				}
			}
			else
			{

				std::string checkUpdate = "";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CHECKUPDATE, checkUpdate);
				if (checkUpdate != "1")
				{
					if (CheckForUpdates() != FLOW_RET_OK)
					{
						lNumberOfApps--;
						continue;
					}
				}
				else
				{
					generic::AlertMessageViewController::displayNotification("Update Check", lAppName + " " + "Application (P) Update needed");
				}
				if (Process_Params("P") != FLOW_RET_OK)
				{
					lNumberOfApps--;
					continue;
				}
			}

			TMSResult_overall = FLOW_RET_OK;

			// mConfigProvider->set(config::CONFIG_TERMINAL_CHECKUPDATE, "1");

			lNumberOfApps--;
		} while (lNumberOfApps > 0);
		if (isMultiapps)
		{
			vfiafc::Application *app = getApplication();
			//			app->setLastTMSPartState(TMSResult_overall);
			vfiafc::AppStrct lApp;
			app->getApplicationByFileName(app->getLastActiveApp(), lApp);
			getApplication()->switchApplication(lApp.BaseDir);
		}
		return TMSResult_overall;
	}

	bool TMSDownloadFlow::isBatchExist()
	{

		int lNumberOfApps = getApplication()->getApplicationsCount();
		int ind = 0;
		bool isMultiapps = false;
		std::string currentBaseDir = "";
		do
		{
			//		sleep(2);
			currentBaseDir.clear();
			mBaseDir = BASE_DIR;
			if (lNumberOfApps > 0)
			{
				vfiafc::AppStrct lApp;
				ind++;
				if (SUCCESS == getApplication()->getApplicationByIndex(lApp, ind))
				{
					getApplication()->switchApplication(lApp.BaseDir);
					currentBaseDir = lApp.BaseDir;
					isMultiapps = true;
					mBaseDir += lApp.BaseDir;
				}
				else
				{
					lNumberOfApps--;
					continue;
				}
			}

			journal::VFIJournal *ljournal = (journal::VFIJournal *)AppComponents::getInstance()->getJournal();
			int isSuccess = -1;
			transaction::GenericDataContainer tempDataContainer;
			isSuccess = ljournal->GetFirstTxn(tempDataContainer);
			if (isSuccess != SUCCESS)
			{
				ljournal->DeleteJournal();
			}
			else
			{
				std::string disName = "";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);
				generic::AlertMessageViewController::displayError("TMS Update", "Close Batch First " + disName);
				return true;
			}
			lNumberOfApps--;

		} while (lNumberOfApps > 0);

		if (isMultiapps)
		{
			vfiafc::Application *app = getApplication();
			//			app->setLastTMSPartState(TMSResult_overall);
			vfiafc::AppStrct lApp;
			app->getApplicationByFileName(app->getLastActiveApp(), lApp);
			getApplication()->switchApplication(lApp.BaseDir);
		}

		return false;
	}
	FlowReturn TMSDownloadFlow::Execute_PartialDld()
	{
		std::string tid = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_TERMINAL_ID, tid);
		if (SOFTWARE_VERSION == "0.00.00.00" && tid == "00000000")
		{
			generic::AlertMessageViewController::displayError("TMS Update", "Invalid Terminal ID");
			return FLOW_RET_FAIL;
		}

		if (CheckBATBar())
		{
			return FLOW_RET_FAIL;
		}

		if (isBatchExist())
		{
			//			generic::AlertMessageViewController::displayError("Error","Upload Batch First");
			return FLOW_RET_FAIL;
		}

		std::string currApp = getApplication()->getApplicationBaseDire();

		if (FLOW_RET_OK != DoCheckUpdate())
		{ // no application has update
			return FLOW_RET_FAIL;
		}
		//	return FLOW_RET_OK;

		if (mMasterDir != "")
			getApplication()->switchApplication(mMasterDir);

		FlowReturn retVal = ProcessPartialDownload();

		vfiafc::AppStrct lApp;
		int lNumberOfApps = getApplication()->getApplicationsCount();
		if (currApp != "" && lNumberOfApps > 1)
		{
			getApplication()->switchApplication(currApp);
		}

		return retVal;
	}

	FlowReturn TMSDownloadFlow::Execute_PartialDld_Old()
	{
		std::string tid = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_TERMINAL_ID, tid);
		if (SOFTWARE_VERSION == "0.00.00.00" && tid == "00000000")
		{
			generic::AlertMessageViewController::displayError("TMS Update", "Invalid Terminal ID");
			return FLOW_RET_FAIL;
		}

		if (CheckBATBar())
		{
			return FLOW_RET_FAIL;
		}

		if (SOFTWARE_VERSION != "0.00.00.00")
		{
			std::string checkUpdate = "";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CHECKUPDATE, checkUpdate);
			if (checkUpdate != "1")
			{
				if (CheckForUpdates() != FLOW_RET_OK)
					return FLOW_RET_FAIL;
			}
		}

		bool isSlave = false;
		std::string data = "";
		std::string col(config::CONFIG_ACQUIRER_MAPPS);
		col.append("1");
		AppComponents::getInstance()->getConfig()->get(col, data);
		if (data.length() <= 0 && data != "NA")
			isSlave = true;

		FlowReturn paramsDone;
		if (SOFTWARE_VERSION == "0.00.00.00")
			paramsDone = Process_Params("F");
		else
			paramsDone = Process_Params("P");
		if (paramsDone != FLOW_RET_OK)
			return FLOW_RET_FAIL;
		if (isSlave)
		{
			int retVal = -1;

			std::string strInit = "";
			std::string aMedia = "";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INIT, strInit);
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_TMS, aMedia);

			std::string pfil = mBaseDir + "params.ini";
			ConfigINI config(pfil.c_str(), true);
			config.SelectSection("reg", false);
			std::string ver = "";
			bool ret = false;
			ret = config.get("1.TER.31.1", ver);
			if (ret)
			{
				if (ver == SOFTWARE_VERSION)
				{
					retVal = ApplyConfigtoDB();
					if (retVal < 0)
					{
						generic::AlertMessageViewController::displayError("TMS", "Failed to update configurations");
						// svcRestart();
						// utility::util::terminalRestart();
						return FLOW_RET_FAIL;
					}
					else
					{
						if ((strInit == "" || strInit == "0") && (aMedia == "" || aMedia == "ETH/TMS"))
						{ // Version 00
							std::string disName = "";
							AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);

							generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
						}
						else
						{ // new version
							bool confirm = SendConfirmUpdate();
							if (confirm)
							{
								std::string disName = "";
								AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);

								generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
								return FLOW_RET_OK;
							}
							else
							{
								generic::AlertMessageViewController::displayError("TMS", "Failed to send Confirm Update");
								return FLOW_RET_FAIL;
							}
						}

						return FLOW_RET_OK;
					}
				}
				else
				{
					generic::AlertMessageViewController::displayError("TMS", "Invalid Version, Update Master App");
					std::ofstream outFile("./flash/ver.txt");
					if (outFile.is_open())
					{
						outFile << ver;
						outFile.close();
						utility::util::terminalRestart();
					}

					return FLOW_RET_FAIL;
				}
			}
			else
			{
				generic::AlertMessageViewController::displayError("TMS", "Failed to update configurations");
				return FLOW_RET_FAIL;
			}
		}
		return ProcessPartialDownload();
	}

	FlowReturn TMSDownloadFlow::ProcessPartialDownload()
	{

		// showProgress();
		DBGF_TRACE("Download App Start");

		std::string conPath = "";
		conPath = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMS);

		int index = 0;
		index = conPath.find("com/");
		if (index != string::npos)
		{
			string c = conPath.substr(index);
			conPath = c;
		}
		std::string IP = "";
		std::string sPort = "";

		AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
		AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);

		std::string TID = "";
		std::string APPName = "";
		std::string term_model = "";

		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), TID);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), APPName);

		int result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_MODEL_NAME, term_model);
		utility::replaceStringInPlace(term_model, " ", "");

		stringstream strm;
		strm.clear();
		strm << "http://" << IP << ":" << sPort << "/download-app/TerminalServices.asmx/GetAppByVer2?version=1.0&terminalId=" << TID
			 << "&famnm=" << term_model << "&appnm=" << APPName;

		std::string sUrl = strm.str();

		m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::TMS_FULL);
		char outfilename[FILENAME_MAX] = "/mnt/flash/install/dl/NEWAPP.tgz";
		//	generic::StatusVC::displayWaitingStatus("Downloading",
		//					tr(UI_STR_PLEASE_WAIT),
		//					tr(UI_STR_PROCESSING_MESSAGE));
		HTTPDownloader downloader;
		bool resp = downloader.DownloadBundle(outfilename, sUrl.c_str(), m_FlowContainer);
		if (resp)
		{
			DBGF_TRACE("start res==CURLE_OK ");

			generic::StatusVC::displaySplashScreen("Installing Application\nDon't Turn OFF The Terminal", 100);
			//		generic::StatusVC::displayWaitingStatus("Installing",
			//				tr(UI_STR_PLEASE_WAIT),
			//				tr(UI_STR_PROCESSING_MESSAGE));
			int reboot_req;
			int error = Secins_install_pkgs(&reboot_req);
			DBGF_TRACE("start ERROR %d ", error);

			if (error == 0)
			{
				AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_CHECKUPDATE, "1");
				generic::AlertMessageViewController::displayNotification("TMS", std::string("Install done \n ") + APPName);

				// save installation time to be used at report update success
				time_t t = time(0);
				struct tm *dateTime = ::localtime(&t);
				char szTimeBuff[64];
				memset(szTimeBuff, 0, sizeof(szTimeBuff));
				strftime(szTimeBuff, 64, "%Y-%m-%d %H:%M:%S", dateTime);
				AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_REPORT_UPDATE_DATETIME), szTimeBuff);
				//				lRes=FlowReturn::FLOW_RET_OK;

				DBGF_TRACE("start Secins_install_pkgs %d ", error);
				Secins_reboot();
			}
			else
			{
				stringstream ss;
				ss << error;
				ss << " " << secInsError_to_string(error);
				string str = "installing " + ss.str();
				generic::AlertMessageViewController::displayError("Error", str);
			}
		}
		else
			generic::AlertMessageViewController::displayError("Error", "Faild to Download");

		return FLOW_RET_OK;
	}

	FlowReturn TMSDownloadFlow::Execute_FullDld()
	{
		bool ret = Process_Params("F");
		/*if(ret)
		{
			return ProcessPartialDownload();
		}*/

		return (ret ? FLOW_RET_OK : FLOW_RET_FAIL);
	}

	FlowReturn TMSDownloadFlow::Process_Params(std::string type)
	{
		std::string conPath = "";
		conPath = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMS);

		int index = 0;
		index = conPath.find("com/");
		if (index != string::npos)
		{
			string c = conPath.substr(index);
			conPath = c;
		}
		std::string IP = "";
		std::string sPort = "";
		std::string TID = "";
		std::string APPName = "";

		AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
		AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);
		// port = std::stoi(sPort);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), TID);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), APPName);

		IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL)
		{
			DBGF_TRACE("Acquirer is not setup");
			generic::AlertMessageViewController::displayError("TMS", "Failed to Connect");
			return FLOW_RET_FAIL;
		}

		// Remove User Config
		DBParams params;
		params.RemoveUserConfig();

		// Download
		bool ret = DownloadParams(IP, sPort, APPName, TID, type);
		if (!ret)
		{
			generic::AlertMessageViewController::displayError("TMS", "Failed to update configurations");
			return FLOW_RET_FAIL;
		}
		else
			AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_CHECKUPDATE), "1");

		int retVal = -1;
		if (type == "P" || SOFTWARE_VERSION == "0.00.00.00")
		{
			return FLOW_RET_OK;
		}

		std::string strInit = "";
		std::string aMedia = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INIT, strInit);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_TMS, aMedia);

		std::string pfil = mBaseDir + "params.ini";
		ConfigINI config(pfil.c_str(), true);
		config.SelectSection("reg", false);
		std::string ver = "";
		ret = false;
		ret = config.get("1.TER.31.1", ver);
		if (ret)
		{
			if (ver == SOFTWARE_VERSION)
			{
				retVal = ApplyConfigtoDB();
				if (retVal < 0)
				{
					generic::AlertMessageViewController::displayError("TMS", "Failed to update configurations");
					return FLOW_RET_FAIL;
				}
				else
				{
					AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_INIT, "1");
					if ((strInit == "" || strInit == "0") && (aMedia == "" || aMedia == "ETH/TMS"))
					{ // Version 00
						std::string disName = "";
						AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);

						generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
					}
					else
					{ // new version
						bool confirm = SendConfirmUpdate();
						if (confirm)
						{
							std::string disName = "";
							AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);

							generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
							return FLOW_RET_OK;
						}
						else
						{
							generic::AlertMessageViewController::displayError("TMS", "Failed to send Confirm Update");
							return FLOW_RET_FAIL;
						}
					}
				}
			}
		}
		else
		{
			generic::AlertMessageViewController::displayError("TMS", "Failed to update configurations");
			return FLOW_RET_FAIL;
		}

		return FLOW_RET_OK;
	}

	FlowReturn TMSDownloadFlow::Init()
	{
		FlowReturn ret = Process_Params("F");
		if (ret == FLOW_RET_OK)
		{
			SwitchtoVeriCenter();
			// svcRestart();
			utility::util::terminalRestart();
		}
		return FLOW_RET_OK;
	}

	bool TMSDownloadFlow::DownloadParams(std::string IP, std::string Port, std::string AppName, std::string TID, std::string Type)
	{
		// http://192.168.160.246:8094/TMS/TerminalServices.asmx/GetTerminalPars?terminalId=88888888
		// http://192.168.160.246:8094/TMS/TerminalServices.asmx/GetTerminalPars2?terminalId=5555555&famnm=V200t3G&appnm=TEST&dld=P

		std::string term_model = "";
		int result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_MODEL_NAME, term_model);
		//	for(size_t index = term_model.find(' ');index != std::string::npos;index = term_model.find(' ')){
		//			term_model.replace(index,1,"%20");
		//	}
		term_model.erase(std::remove_if(term_model.begin(), term_model.end(), ::isspace), term_model.end());
		std::string URL = "http://";
		URL.append(IP);
		URL.append(":");
		URL.append(Port);
		// URL.append("/tms1/TerminalServices.asmx/GetTerminalPars2?terminalId=");//TEST Salah
		URL.append("/TMS/TerminalServices.asmx/GetTerminalPars2?terminalId="); // LIVE
		URL.append(TID);
		URL.append("&famnm=");
		URL.append(term_model);
		URL.append("&appnm=");
		URL.append(AppName);
		URL.append("&dld=");
		URL.append(Type);

		std::string FileName = mBaseDir + "params.xml";

		std::map<std::string, std::string> params;
		HTTPDownloader downloader;
		// new*
		bool ret = downloader.Download(FileName.c_str(), URL.c_str(), params, m_FlowContainer);
		//
		if (ret)
		{
			int retValue = -1;
			retValue = UpdateParameters(params);
			remove(FileName.c_str());
			if (retValue < 0)
				return false;
		}

		return ret;
	}
	bool TMSDownloadFlow::ParseGetParamsRsp(std::string &Rsp, std::map<string, string> &Params)
	{
		vfiipc::JSObject object;
		if (!object.load(Rsp))
			return false;

		std::string status = object("Message");
		if (status != "Success")
			return false;

		std::string item, key, val;
		vfiipc::JSObject updates = object("Updates");
		int size = updates.size();

		for (int i = 0; i < size; i++)
		{
			item = updates[i].getString();
			LOGF_INFO("Rsp[\"Updates\"][%d] = %s", i, item.c_str());
			if (ParseGetParamsItem(item, key, val))
				Params[key] = val;
		}

		return true;
	}

	int TMSDownloadFlow::ParseGetParamsItem(std::string &item, std::string &key, std::string &val)
	{
		int pos = item.find("=");
		if (pos != string::npos)
		{
			key = item.substr(0, pos);
			val = item.substr(pos + 1);

			return 1;
		}

		return 0;
	}
	/*int returnPercentage(int index, int size) {
		int perc = index * 100 / size;
		if (perc <= 10) {
			return 10;
		}
		else if (perc <= 20) {
			return 20;
		}
		else if (perc <= 30) {
			return 30;
		}
		else if (perc <= 40) {
			return 40;
		}
		else if (perc <= 50) {
			return 50;
		}
		else if (perc <= 60) {
			return 60;
		}
		else if (perc <= 70) {
			return 70;
		}
		else if (perc <= 80) {
			return 80;
		}
		else if (perc <= 90) {
			return 90;
		}
		else {
			return 100;
		}
	}*/
	int TMSDownloadFlow::UpdateParameters(std::map<std::string, std::string> &params)
	{
		if (params.size() <= 0)
		{
			generic::AlertMessageViewController::displayError("TMS", "Invalid Terminal ID OR APP Name\nNo Configuration Found");
			return -1;
		}
		std::string path = mBaseDir + "params.ini";
		FILE *fp = fopen(path.c_str(), "w+");

		LOGF_INFO("fopen returned %p", fp);
		if (fp)
		{
			generic::StatusVC::displaySplashScreen("Saving Parameters..", 0);
			fputs("[reg]\n", fp);
			bool ret;

			for (std::map<std::string, std::string>::iterator it = params.begin(); it != params.end(); ++it)
			{
				std::string s = it->first + "=" + it->second + "\n";
				if (it->first == "tmsLocalTime")
				{

					LOGF_INFO("udpating DateTime %s", s.c_str());
					utility::util::setClock(it->second);
				}
				else
				{
					fputs(s.c_str(), fp);
					LOGF_INFO("fputs %s", s.c_str());
				}
			}
			fclose(fp);
			return 0;
		}
		return -1;
	}
	int GetConfigLocation()
	{
		get_Success = 0;
		struct tmsReturn tms_ret;
		tms_ret = tms_getConfigLocation();

		LOGF_INFO("%s: tms_getConfigLocation result = %s", __FUNCTION__, status_to_string(tms_ret.status));
		// uiDisplay(0, "Get Config location ...");
		// generic::AlertMessageViewController::displayStatus("TMS","Get Config location ...");
		// generic::StatusVC::displaySplashScreen("Get Config location ..." , 20);
		sleep(2);
		if (tms_ret.status == TMS_STATUS_REQUESTED)
		{
			LOGF_INFO("%s: Get Config Location REQUESTED", __FUNCTION__);
			// uiConfirm("continue", "Get Config Location REQUEST successful");
			// generic::AlertMessageViewController::displayStatus("TMS", "Get Config Location REQUEST successful");
			// generic::StatusVC::displaySplashScreen("Get Config Location REQUEST successful ..." , 50);
			return 1;
		}
		else
		{
			LOGF_INFO("%s: ERROR: Get Config Location request FAILED", __FUNCTION__);
			// uiConfirm("continue", "ERROR: Get Config Location REQUEST FAILED!");
			// generic::AlertMessageViewController::displayError("TMS", "Get Config Location REQUEST FAILED!");
			// generic::StatusVC::displaySplashScreen("Get Config Location REQUEST FAILED ..." , 100);
			return -1;
		}
		return 0;
	}
	int SetConfigLocation(char *ConfigFile)
	{
		set_Success = 0;
		remove(TMS_CONFIG_FILE);
		sleep(2);
		// FOLEIO::BinFile::Copy("./flash/VHQConfig.ini",TMS_CONFIG_FILE);
		CopyFile(ConfigFile, TMS_CONFIG_FILE);

		struct tmsReturn tms_ret;

		LOGF_INFO("%s: Requesting Config Update", __FUNCTION__);
		tms_ret = tms_setNewConfigAvailable(TMS_CONFIG_FILE);

		LOGF_INFO("%s: tms_setNewConfigAvailable(%s) result = %s", __FUNCTION__, TMS_CONFIG_FILE, status_to_string(tms_ret.status));

		if (tms_ret.status == TMS_STATUS_REQUESTED)
		{
			LOGF_INFO("%s: Set Config REQUESTED", __FUNCTION__);
			// uiConfirm("continue", "Set Config Location REQUEST successful");
			// generic::AlertMessageViewController::displayStatus("TMS", "Set Config Location REQUEST successful");
			// generic::StatusVC::displaySplashScreen("Set Config Location REQUEST successful ..." , 100);
			return 1;
		}
		else
		{
			LOGF_INFO("%s: Set Config request FAILED", __FUNCTION__);
			// uiConfirm("continue", "ERROR: Set Config Location REQUEST FAILED!");
			// generic::AlertMessageViewController::displayError("TMS", "Set Config Location REQUEST FAILED!");
			// generic::StatusVC::displaySplashScreen("Set Config Location REQUEST FAILED ..." , 100);
			return -1;
		}
		return 0;
	}
	int TMSDownloadFlow::ApplyTMSconfig(int isInit)
	{
		int retVal = GetConfigLocation();
		do
		{
			platform::PlatformDependencyOwner::getStub().sleep(4000);
			if (isInit != 1)
				break;
		} while (get_Success != 1);

		if (retVal != 1)
			return retVal;
		std::string conPath = "";
		conPath = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMSAPP);

		int index = 0;
		index = conPath.find("com/");
		if (index != string::npos)
		{
			string c = conPath.substr(index);
			conPath = c;
		}

		std::string IP = "";
		std::string sPort = "";
		std::string TID = "";
		std::string APPName = "";

		if (isInit)
		{
			AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
			AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);
		}
		else
		{
			Acquirer *acquirer = (Acquirer *)AppComponents::getInstance()->getCIBAcquirer();
			IP = acquirer->getConnectedIP();
			sPort = acquirer->getConnectedPort();
			if (IP.length() <= 0)
				AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
			if (sPort.length() <= 0)
				AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);
		}

		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), TID);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), APPName);

		std::string configFileName = "vhqcopy.ini";
		std::string fullPath = "./flash/vhqcopy.ini";
		if (access(fullPath.c_str(), F_OK) != -1)
		{
		}
		else
		{
			configFileName = "VHQconfig.ini";
			fullPath = "./flash/VHQconfig.ini";
		}

		ConfigINI vhqParams(/*"vhqcopy.ini"*/ configFileName.c_str(), true);
		vhqParams.SelectSection("server", true);

		std::ostringstream strm;

		std::string url = "http://" + IP;

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "url root";
		vhqParams.set(/*"url root"*/ strm.str(), url);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "vczontalkport";
		vhqParams.set(/*"VCZontalkPort"*/ strm.str(), sPort);

		vhqParams.SelectSection("vhq", true);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "operating mode";
		vhqParams.set(/*"operating mode"*/ strm.str(), /*"Direct"*/ "Vericentre");

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "deviceidbackupsource";
		vhqParams.set(/*"deviceidbackupsource"*/ strm.str(), /*"Disabled"*/ "VHQConfig");

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "terminalid";
		vhqParams.set(/*"TerminalID"*/ strm.str(), TID);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "vcappname";
		vhqParams.set(/*"VCAppName"*/ strm.str(), APPName);

		// std::string path ="./flash/vhqcopy.ini";
		retVal = SetConfigLocation((char *)/*path*/ fullPath.c_str());
		do
		{
			platform::PlatformDependencyOwner::getStub().sleep(4000);
			// if(isInit !=1)
			// break;
		} while (set_Success != 1);

		return retVal;
	}
	void TMSDownloadFlow::ApplyNewConfigIfExist()
	{
		std::string checkUpdate = "";
		std::string strInit = "";
		std::string aMedia = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INIT, strInit);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_TMS, aMedia);

		if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CHECKUPDATE, checkUpdate))
		{
			if (checkUpdate == "1")
			{
				std::string pfil = mBaseDir + "params.ini";
				ConfigINI config(pfil.c_str(), true);
				config.SelectSection("reg", false);
				std::string ver = "";
				bool ret = false;
				ret = config.get("1.TER.31.1", ver);
				if (ret)
				{
					if (ver == SOFTWARE_VERSION)
					{
						int retVal = -1;
						retVal = ApplyConfigtoDB();
						if (retVal >= 0)
						{
							AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_CHECKUPDATE), "0");
							AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_LAST_PAN), "2");
							remove(pfil.c_str());

							// Remove the batch if the update success and the batch is empty
							journal::VFIJournal *ljournal = (journal::VFIJournal *)AppComponents::getInstance()->getJournal();
							int isSuccess = -1;
							transaction::GenericDataContainer tempDataContainer;
							isSuccess = ljournal->GetFirstTxn(tempDataContainer);
							if (isSuccess != SUCCESS)
							{
								ljournal->DeleteJournal();
							}

							if ((strInit == "" || strInit == "0") && (aMedia == "" || aMedia == "ETH/TMS"))
							{ // Version 00
								std::string disName = "";
								AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);

								generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
							}
							else
							{ // new version

								AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_CHECKUPDATE), "2");
								AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_REPORT_UPDATE_SUCCESS), "1");
								// we will send confirm in init apps
							}
						}
					}
					else
					{
						std::string sRetry = "";
						AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_LAST_PAN), sRetry);
						if (sRetry == "")
						{
							sRetry = "2";
							AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_LAST_PAN), sRetry);
						}
						int iRetry = std::stoi(sRetry);
						if (iRetry > 0)
						{
							iRetry--;
							sRetry = std::to_string(iRetry);
							AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_LAST_PAN), sRetry);

							journal::VFIJournal *ljournal = (journal::VFIJournal *)AppComponents::getInstance()->getJournal();
							int isSuccess = -1;
							transaction::GenericDataContainer tempDataContainer;
							isSuccess = ljournal->GetFirstTxn(tempDataContainer);
							if (isSuccess != SUCCESS)
							{
								ljournal->DeleteJournal();
								Execute_PartialDld();
							}
							else
							{
								std::string disName = "";
								AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);
								generic::AlertMessageViewController::displayError("TMS Update", "Close Batch First " + disName);
							}
						}
						else
						{
							/*generic::AlertYesNoViewController vc;
							vc.setTitle("TMS Update");
							vc.setHeader("New Software Available");
							vc.setMessage("Update Now?");
							vc.execute();
							if(vc.getReturnType() == VC_EVT_RET_YES)
							{
								Execute_PartialDld();
								//return true;
							}*/
						}
					}
				}
			}
		}
	}

	//////////////////////////////////////////////

	int TMSDownloadFlow::SwitchtoVeriCenter()
	{
		RegisterAPP();
		if (!app_Registered)
		{
			generic::AlertMessageViewController::displayError("TMS", "ERROR: Register APP FAILED!!!");
			return FLOW_RET_FAIL;
		}
		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "geting Config...");
		int retVal = GetConfigLocation();
		do
		{
			platform::PlatformDependencyOwner::getStub().sleep(4000);
		} while (get_Success != 1);

		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "get config done..");
		std::string conPath = "";
		conPath = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMSAPP);

		int index = 0;
		index = conPath.find("com/");
		if (index != string::npos)
		{
			string c = conPath.substr(index);
			conPath = c;
		}

		std::string IP = "";
		std::string sPort = "";
		std::string TID = "";
		std::string APPName = "";

		Acquirer *acquirer = (Acquirer *)AppComponents::getInstance()->getCIBAcquirer();

		transaction::GenericDataContainer m_pTxnDC;
		int result = acquirer->ConnectAsyncWait(m_pTxnDC, common::ActiveMediaModes::TMSAPP);
		if (result != common::commSuccess)
		{
			// generic::AlertMessageViewController::displayError("TMS","Failed to Connect");
			return FLOW_RET_FAIL;
		}

		IP = acquirer->getConnectedIP();
		sPort = acquirer->getConnectedPort();
		if (IP.length() <= 0)
			AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
		if (sPort.length() <= 0)
			AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);

		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), TID);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), APPName);

		std::string configFileName = "./flash/vhqcopy.ini";

		ConfigINI vhqParams(/*"vhqcopy.ini"*/ configFileName.c_str(), true);
		vhqParams.SelectSection("server", true);

		std::ostringstream strm;

		std::string url = "http://" + IP;

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "url root";
		vhqParams.set(/*"url root"*/ strm.str(), " " + url);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "vczontalkport";
		vhqParams.set(/*"VCZontalkPort"*/ strm.str(), " " + sPort);

		vhqParams.SelectSection("vhq", true);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "operating mode";
		vhqParams.set(/*"operating mode"*/ strm.str(), /*"Direct"*/ " Vericentre");

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "deviceidbackupsource";
		vhqParams.set(/*"deviceidbackupsource"*/ strm.str(), /*"Disabled"*/ " VHQConfig");

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "terminalid";
		vhqParams.set(/*"TerminalID"*/ strm.str(), " " + TID);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "vcappname";
		vhqParams.set(/*"VCAppName"*/ strm.str(), " " + APPName);

		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "Seting Config..");
		retVal = SetConfigLocation((char *)/*path*/ configFileName.c_str());
		do
		{
			platform::PlatformDependencyOwner::getStub().sleep(4000);
		} while (set_Success != 1);

		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "Set Config done");

		return FLOW_RET_OK;
	}

	void TMSDownloadFlow::SwitchtoVeriCenterADK()
	{
		RegisterAPP();
		if (!app_Registered)
		{
			generic::AlertMessageViewController::displayError("TMS", "ERROR: Register APP FAILED!!!");
			return;
		}
		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "geting Config...");
		int retVal = GetConfigLocation();
		do
		{
			platform::PlatformDependencyOwner::getStub().sleep(4000);
		} while (get_Success != 1);

		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "get config done..");
		std::string conPath = "";
		conPath = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMSAPP);

		int index = 0;
		index = conPath.find("com/");
		if (index != string::npos)
		{
			string c = conPath.substr(index);
			conPath = c;
		}

		std::string IP = "";
		std::string sPort = "";
		std::string TID = "";
		std::string APPName = "";

		Acquirer *acquirer = (Acquirer *)AppComponents::getInstance()->getCIBAcquirer();
		transaction::GenericDataContainer m_pTxnDC;
		int result = acquirer->ConnectAsyncWait(m_pTxnDC, common::ActiveMediaModes::TMSAPP);

		IP = acquirer->getConnectedIP();
		sPort = acquirer->getConnectedPort();
		if (IP.length() <= 0)
			AppComponents::getInstance()->getConfig()->get(conPath + "/0/address", IP);
		if (sPort.length() <= 0)
			AppComponents::getInstance()->getConfig()->get(conPath + "/0/port", sPort);

		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), TID);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), APPName);

		std::string configFileName = "./flash/vhqcopy.ini";

		ConfigINI vhqParams(/*"vhqcopy.ini"*/ configFileName.c_str(), true);
		vhqParams.SelectSection("server", true);

		std::ostringstream strm;

		std::string url = "http://" + IP;

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "url root";
		vhqParams.set(/*"url root"*/ strm.str(), " " + url);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "vczontalkport";
		vhqParams.set(/*"VCZontalkPort"*/ strm.str(), " " + sPort);

		vhqParams.SelectSection("vhq", true);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "operating mode";
		vhqParams.set(/*"operating mode"*/ strm.str(), " Direct" /*"VericentreADK"*/);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "deviceidbackupsource";
		vhqParams.set(/*"deviceidbackupsource"*/ strm.str(), " Disabled" /*" VHQConfig"*/);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "terminalid";
		vhqParams.set(/*"TerminalID"*/ strm.str(), " " + TID);

		strm.str("");
		strm.clear();
		strm << std::setw(31) << std::setfill(' ') << std::left << "vcappname";
		vhqParams.set(/*"VCAppName"*/ strm.str(), " " + APPName);

		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "Seting Config..");
		retVal = SetConfigLocation((char *)/*path*/ configFileName.c_str());
		do
		{
			platform::PlatformDependencyOwner::getStub().sleep(4000);
		} while (set_Success != 1);

		generic::StatusVC::displayWaitingStatus("Configure TMS", "Please Wait", "Set Config done");
	}

	void TMSDownloadFlow::RegisterAPP()
	{
		struct tmsReturn regRtn;
		if (!app_Registered)
		{
			regRtn = tms_registerApplication("CIB", 0xffffffff, (uint32)HandleApplicationEvent);
			if (regRtn.status == TMS_STATUS_REQUESTED)
			{
				LOGF_INFO("VHQ_TEST_APP: Register APP REQUESTED");
				app_Registered = 1;
				sleep(3);
			}
			else
			{
				LOGF_INFO("VHQ_TEST_APP ERROR: tms_registerApplication() returned an error - regRtn->status = %s, errno = %d\n\tRetrying in 30 seconds", status_to_string(regRtn.status), errno);
				// generic::AlertMessageViewController::displayError("TMS","ERROR: Register APP FAILED!!!");
				sleep(3);
				// return FLOW_RET_OK;
			}
		}
	}
} /* namespace RefPayApp */
