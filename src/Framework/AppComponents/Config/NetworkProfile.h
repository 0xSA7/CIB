#ifndef _NETWORKPROFILE_H_
#define _NETWORKPROFILE_H_

#pragma once

#include <string>

#define MEDIA_ETHERNET "ETH"
#define MEDIA_GPRS "GPRS"
#define MEDIA_WIFI "WIFI"

class NetworkProfile
{
public:
	NetworkProfile(void);
	~NetworkProfile(void);

	std::string GetConnectionString(int dcc =0);

	std::string GetCurrentSIM();
	std::string GetSIMSignal();

	bool Ping();
	std::string ApplyCurrentProfile();
	bool ApplyDCCProfile();
	std::string ApplyTMSProfile();
	void SetCurrentMedia(const char *Media);
	std::string GetCurrentMedia();

	std::string GetCurrentMediaDCC();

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
	std::string GetSSLEnabled();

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
private:

	bool setCFGParam(const char *key, const char *val); 
	std::string getCFGParam(const char *key);

	bool setCFGNetworkParam(const char *key, const char *media, const char *val); 
	std::string getCFGNetworkParam(const char *key, const char *media);
	std::string getNetworkParamKey(const char *key, const char *media, int profileNumber = 0);

	bool SaveConnProfileXML();

	std::string mCurrentMedia;

	std::string external_profile_name_;
	bool use_xml_profile_;
};

#endif


