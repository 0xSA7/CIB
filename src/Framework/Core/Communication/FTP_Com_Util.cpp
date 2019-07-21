/*
 * FTP_Com_Util.cpp
 *
 *  Created on: Mar 28, 2018
 *      Author: eid
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <log/liblog.h> // ADK logging
#include "FTP_Com_Util.h"
#include "../../Core/PlatformSpecific/PlatformDependencyOwner.h"


using namespace std;

FTPcomUtil::FTPcomUtil(stConfiguration *Config)
{
	mConfig = NULL;

	if(Config != NULL)
		mConfig = Config;
}

FTPcomUtil::~FTPcomUtil()
{

}

int FTPcomUtil::FTP_PutFile(std::string szLocFile)
{
	/*
	if(!vdLoadConfig())
		return 0;
		*/


	strcpy(mConfig->stFTP.szHost, "192.168.160.148");
	strcpy(mConfig->stFTP.szPort, "21");
	strcpy(mConfig->stFTP.szUsr, "see");
	strcpy(mConfig->stFTP.szPwd, "123");


	ftp_parm_t  stFTP;

	strcpy(stFTP.ftpHost,mConfig->stFTP.szHost);
	strcpy(stFTP.port, mConfig->stFTP.szPort);
	strcpy(stFTP.userID, mConfig->stFTP.szUsr);
	strcpy(stFTP.password, mConfig->stFTP.szPwd);
	strcpy(stFTP.localFile, szLocFile.c_str());
	//This sample stores the file sent with the same name in the remote directory
	sprintf(stFTP.remoteFile, "%s%s", "/merch/10/11/","2.png"/*base_name(szLocFile.c_str()).c_str()*/);


	int ret;

	if((ret=ftpPut(&stFTP))==0)
	{
		LOGF_INFO("FTP Success!!!\n - Local: %s\n - Remote: %s)", stFTP.localFile, stFTP.remoteFile);
	}
	else
	{
		LOGF_ERROR("FTP error!!!\n%s", stFTP.errorMsg);
	}

	 platform::PlatformDependencyOwner::getStub().sleep(2);

	return ret;
}

int FTPcomUtil::vdLoadConfig()
{
	if(mConfig == NULL)
		return 0;

	LOGF_INFO("Loading Config file");

	int	inBytes;

	inBytes = getEnvFile((char*)"FTP",(char*)"HOST", mConfig->stFTP.szHost, MAX_HOST_URL_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTP -> HOST URL=%s", mConfig->stFTP.szHost);
	}
	else
	{
		LOGF_INFO("ERROR: FTP - HOST URL NOT PROVIDED!!!!!");
		return 0;
	}
	// Port
	inBytes = getEnvFile((char*)"FTP",(char*)"PORT", mConfig->stFTP.szPort, MAX_PORT_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTP -> PORT=%s", mConfig->stFTP.szPort);
	}
	else
	{
		LOGF_INFO("ERROR: FTP - PORT NOT PROVIDED!!!!!");
		return 0;
	}
	// User ID
	inBytes = getEnvFile((char*)"FTP", (char*)"USERID", mConfig->stFTP.szUsr, MAX_USER_ID_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTP -> USER ID=%s", mConfig->stFTP.szUsr);
	}
	else
	{
		LOGF_INFO("ERROR: FTP - USER ID NOT PROVIDED!!!!!");
		return 0;
	}
	// Password
	inBytes = getEnvFile((char*)"FTP", (char*)"PSW", mConfig->stFTP.szPwd, MAX_PASSWORD_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTP -> PASSWORD=%s", mConfig->stFTP.szPwd);
	}
	else
	{
		LOGF_INFO("NO FTP PASSWORD PROVIDED!!!!!\nSetting it to empty string");
		mConfig->stFTP.szPwd[0]=0;
	}

	inBytes = getEnvFile((char*)"FTPS",(char*)"HOST", mConfig->stFTPS.szHost, MAX_HOST_URL_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTPS -> HOST URL=%s", mConfig->stFTPS.szHost);
	}
	else
	{
		LOGF_INFO("ERROR: FTPS - HOST URL NOT PROVIDED!!!!!");
		return 0;
	}
	// Port
	inBytes = getEnvFile((char*)"FTPS",(char*)"PORT", mConfig->stFTPS.szPort, MAX_PORT_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTPS -> PORT=%s", mConfig->stFTPS.szPort);
	}
	else
	{
		LOGF_INFO("ERROR: FTPS - PORT NOT PROVIDED!!!!!");
		return 0;
	}
	// User ID
	inBytes = getEnvFile((char*)"FTPS", (char*)"USERID", mConfig->stFTPS.szUsr, MAX_USER_ID_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTPS -> USER ID=%s", mConfig->stFTPS.szUsr);
	}
	else
	{
		LOGF_INFO("ERROR: FTPS - USER ID NOT PROVIDED!!!!!");
		return 0;
	}
	// Password
	inBytes = getEnvFile((char*)"FTPS", (char*)"PSW", mConfig->stFTPS.szPwd, MAX_PASSWORD_LEN);
	if(inBytes)
	{
		LOGF_INFO("FTPS -> PASSWORD=%s", mConfig->stFTPS.szPwd);
	}
	else
	{
		LOGF_INFO("NO FTPS PASSWORD PROVIDED!!!!!\nSetting it to empty string");
		mConfig->stFTPS.szPwd[0]=0;
	}

	/*
	inBytes = getEnvFile((char*)"FILE",(char*)"LOCAL_FILE", mConfig->szLocFile, MAX_LOCAL_FILE_NAME_LEN);
	if(inBytes)
	{
		LOGF_INFO("LOCAL_FILE=%s", mConfig->szLocFile);
	}
	else
	{
		LOGF_INFO("ERROR: LOCAL_FILE NOT PROVIDED!!!!!");
		return 0;
	}

	inBytes = getEnvFile((char*)"FILE",(char*)"REMOTE_FILE", mConfig->szRemFile, MAX_LOCAL_FILE_NAME_LEN);
	if(inBytes)
	{
		LOGF_INFO("REMOTE_FILE=%s", mConfig->szRemFile);
	}
	else
	{
		LOGF_INFO("ERROR: REMOTE_FILE NOT PROVIDED!!!!!");
		return 0;
	}
	 */
	inBytes = getEnvFile((char*)"HTTP",(char*)"HTTP_URL", mConfig->szHTTP_URL, MAX_URL);
	if(inBytes)
	{
		LOGF_INFO("HTTP_URL=%s", mConfig->szHTTP_URL);
	}
	else
	{
		LOGF_INFO("ERROR: HTTP_URL NOT PROVIDED!!!!!");
		return 0;
	}

	inBytes = getEnvFile((char*)"HTTPS",(char*)"HTTPS_URL", mConfig->szHTTPS_URL, MAX_URL);
	if(inBytes)
	{
		LOGF_INFO("HTTPS_URL=%s", mConfig->szHTTPS_URL);
	}
	else
	{
		LOGF_INFO("ERROR: HTTPS_URL NOT PROVIDED!!!!!");
		return 0;
	}

	LOGF_INFO("FTPHost:%s",mConfig->stFTP.szHost);
	LOGF_INFO("FTPPort:%s",mConfig->stFTP.szPort);
	LOGF_INFO("FTPUserID:%s",mConfig->stFTP.szUsr);
	LOGF_INFO("FTPPassword:%s",mConfig->stFTP.szPwd);
	LOGF_INFO("FTPSHost:%s",mConfig->stFTPS.szHost);
	LOGF_INFO("FTPSPort:%s",mConfig->stFTPS.szPort);
	LOGF_INFO("FTPSUserID:%s",mConfig->stFTPS.szUsr);
	LOGF_INFO("FTPSPassword:%s",mConfig->stFTPS.szPwd);
	//LOGF_INFO("Local File:%s",mConfig->szLocFile);
	//LOGF_INFO("Remote File:%s",mConfig->szRemFile);
	LOGF_INFO("HTTP URL:%s",mConfig->szHTTP_URL);
	LOGF_INFO("HTTPS URL:%s",mConfig->szHTTPS_URL);

	return 1;

}

std::string FTPcomUtil::base_name(std::string const & path)
{
  return path.substr(path.find_last_of("/\\") + 1);
}
