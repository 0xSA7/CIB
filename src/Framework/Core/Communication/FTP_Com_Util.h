/*
 * FTP_Com_Util.h
 *
 *  Created on: Mar 28, 2018
 *      Author: Eid
 */

#ifndef SRC_FRAMEWORK_CORE_COMMUNICATION_FTP_COM_UTIL_H_
#define SRC_FRAMEWORK_CORE_COMMUNICATION_FTP_COM_UTIL_H_

#include <svc.h>
#include <string>

// Maximum sizes for the fields of ftp_parm_t structure
#define MAX_HOST_URL_LEN         95
#define MAX_PORT_LEN              7
#define MAX_USER_ID_LEN          31
#define MAX_PASSWORD_LEN         31
#define MAX_LOCAL_FILE_NAME_LEN  95
#define MAX_REMOTE_FILE_NAME_LEN 95
#define MAX_URL 255


struct stConfFTP {
	char szHost[MAX_HOST_URL_LEN];
	char szPort[MAX_PORT_LEN];
	char szUsr[MAX_USER_ID_LEN];
	char szPwd[MAX_PASSWORD_LEN];
};

struct stConfiguration {
	stConfFTP stFTP;
	stConfFTP stFTPS;
	char szHTTP_URL[MAX_URL];
	char szHTTPS_URL[MAX_URL];
	char szLocFile[MAX_LOCAL_FILE_NAME_LEN];
	char szRemFile[MAX_REMOTE_FILE_NAME_LEN];
};


class FTPcomUtil
{
public:
	FTPcomUtil(stConfiguration* Config);
	~FTPcomUtil();

	int FTP_PutFile(std::string szLocFile);

private:
	int vdLoadConfig();
	std::string base_name(std::string const & path);

  stConfiguration *mConfig;
};



#endif /* SRC_FRAMEWORK_CORE_COMMUNICATION_FTP_COM_UTIL_H_ */
