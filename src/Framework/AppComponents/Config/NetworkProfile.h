#ifndef _NETWORKPROFILE_H_
#define _NETWORKPROFILE_H_

#pragma once

#include <string>
#include "Framework\Core\Shared\Common.h"
#define MEDIA_ETHERNET "ETH"
#define MEDIA_GPRS "GPRS"
#define MEDIA_WIFI "WIFI"

class NetworkProfile
{
public:
	NetworkProfile(void);
	~NetworkProfile(void);

	std::string GetConnectionString(common::ActiveMediaModes Mode);


	std::string GetCurrentSIM();
	std::string GetSIMSignal();
	int GetIntSIMSignal();

	void GetSIMSerial(int currentSIM);
	bool Ping();
	std::string ApplyCurrentProfile();
	std::string ApplyProfile(common::ActiveMediaModes Mode);
	void comRestart();

	void SetCurrentMedia(const char *Media);
	std::string GetCurrentMedia();

	std::string GetCurrentMediaDynamic(common::ActiveMediaModes Mode);


	void SetTerminalID(const char *TID);
	std::string GetTerminalID();

	void SetNII(const char *NII);
	void SetNII(int val);
	std::string GetNII();

	void SetExternalProfileName(const char *profile_name);

	//////////////////////////////////////////////////////////////////////////
	//ETH
	void SetHostURL(const char *URL, const char *szMedia = NULL);
	std::string GetHostURL(const char *szMedia);
	
	//Static IP
	void SetTerminalIP(const char *IP, const char *szMedia);
	std::string GetTerminalIP(const char *szMedia);

	void SetGatewayIP(const char *IP, const char *szMedia);
	std::string GetGatewayIP(const char *szMedia);

	void SetSubmnetMask(const char *IP, const char *szMedia);
	std::string GetSubmnetMask(const char *szMedia);

	void SetPrimaryDNS(const char *IP, const char *szMedia);
	std::string GetPrimaryDNS(const char *szMedia);

	void SetSecondaryDNS(const char *IP, const char *szMedia);
	std::string GetSecondaryDNS(const char *szMedia);

	void SetHostPort(const char *Port);
	void SetHostPort(int Port);
	std::string GetHostPort();

	void SetSSLEnabled(const char *SSL);
	void SetSSLEnabled(bool SSL);


	void SetDHCPEnabled(const char *DHCP);
	std::string GetDHCPEnabled();

	//////////////////////////////////////////////////////////////////////////
	//GPRS
	void SetPhoneNumber(const char *Num);
	std::string GetPhoneNumber();

	void SetAPN(const char *APN);
	std::string GetAPN();

	std::string GetUserName();
	void SetUserName(const char *UserName);

	void SetPassword(const char *Pwd);

	std::string GetDeviceName();

	bool CheckConnection();

	std::string gitProfileProp(std::string profile,common::ProfileProps prop);
	bool SwitchSIM(std::string profile,int currentSIM);
	int WaitForSIMState(int aTimeOut=40);
private:

	bool setCFGParam(const char *key, const char *val); 
	std::string getCFGParam(const char *key);

	bool setCFGNetworkParam(const char *key, const char *media, const char *val); 
	std::string getCFGNetworkParam(const char *key, const char *media);
	std::string getNetworkParamKey(const char *key, const char *media, int profileNumber = 0);

	bool SaveConnProfileXML();
	std::string getNetwork();
	std::string mCurrentMedia;

	std::string external_profile_name_;
	bool use_xml_profile_;
};

#endif


