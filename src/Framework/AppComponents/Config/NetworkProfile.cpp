//////////////////////////////////////////////////////////////////////////

#include "NetworkProfile.h"
#include <log/liblog.h>
#include <sysinfo/sysinfo.h>
#include <com/libcom.h>
#include "Framework\AppComponents\AppComponents.h"

#include "keys.h"
#include "keys_comms.h"
#include "Framework\Core\PlatformSpecific\System.h"
#include <sstream>
#include <iomanip>
#include <fstream>
#include <errno.h>

#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"

NetworkProfile::NetworkProfile(void)
{
	use_xml_profile_ = false;
}

NetworkProfile::~NetworkProfile(void)
{
}

bool NetworkProfile::setCFGParam(const char *key, const char *val)
{
	std::string sVal(val), sKey(key); 
	return AppComponents::getInstance()->getConfig()->set(sKey, sVal);
}

std::string NetworkProfile::getCFGParam(const char *key)
{
	std::string sVal, sKey(key); 
	AppComponents::getInstance()->getConfig()->get(sKey, sVal);
	return sVal;
}

void NetworkProfile::SetCurrentMedia(const char *Media)
{
	mCurrentMedia = Media;
	setCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA, Media);
}

std::string NetworkProfile::GetCurrentMedia()
{
	return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA);
}

void NetworkProfile::SetTerminalID(const char *TID)
{
	setCFGParam(config::CONFIG_ACQUIRER_TERMINAL_ID, TID);
}

std::string NetworkProfile::GetTerminalID()
{
	return getCFGParam(config::CONFIG_ACQUIRER_TERMINAL_ID);
}

void NetworkProfile::SetNII(const char *NII)
{
	DBGF_TRACE("NetworkProfile:: set NII %s", NII);

	setCFGParam(config::CONFIG_ACQUIRER_NII, NII);
}

void NetworkProfile::SetNII(int val)
{
	std::ostringstream stm;
	stm << std::setfill('0') << std::setw(3) << val;
	SetNII(stm.str().c_str());
}

std::string NetworkProfile::GetNII()
{
	return getCFGParam(config::CONFIG_ACQUIRER_NII);
}

bool NetworkProfile::setCFGNetworkParam(const char *key, const char *media, const char *val)
{
	std::string strKey = getNetworkParamKey(key, media);
	return setCFGParam(strKey.c_str(), val);
}

std::string NetworkProfile::getCFGNetworkParam(const char *key, const char *media)
{
	std::string strKey = getNetworkParamKey(key, media);
	return getCFGParam(strKey.c_str());
}

std::string NetworkProfile::getNetworkParamKey(const char *keyParam, const char *media, int profileNumber)
{
	std::string path, node = keyParam;
	while(int pos = node.find(".") != std::string::npos) node = node.substr(pos+1); // Get the Node Name

	std::string connectionMedia(media);
	if(connectionMedia.empty())
		connectionMedia = mCurrentMedia;

	std::stringstream ss;

	std::string key = keyParam;
	if(key.find("COMMS.CON.")!=std::string::npos)
	{
		std::string ConnectionProfilePath =	getCFGParam(config::CONFIG_ACQUIRER_CONNECT_PROFILE_PATH);

		ss << ConnectionProfilePath << connectionMedia << "/" << profileNumber << "/" << node;

		path = ss.str();
		//path = ConnectionProfilePath+connectionMedia+"/"+to_string(profileNumber)+"/"+node;
	}
	else if(key.find("COMMS.NET.")!=std::string::npos)
	{
		std::string NetworkProfilePath = getCFGParam(config::CONFIG_ACQUIRER_NETWORK_PROFILE_PATH);
		ss << NetworkProfilePath << connectionMedia << "/" << node;
		path = ss.str();
	}

	return path;
}

void NetworkProfile::SetHostURL(const char *URL, const char *szMedia)
{
	std::string strMedia;
	if(szMedia)
		strMedia = szMedia;
	else
		strMedia = mCurrentMedia;

	setCFGNetworkParam(config::COMMS_HOST_PROFILE_IP_URL, strMedia.c_str(), URL);
}

std::string NetworkProfile::GetHostURL(const char *szMedia)
{
	return getCFGNetworkParam(config::COMMS_HOST_PROFILE_IP_URL, szMedia);
}

//////////////////////////////////////////////////////////////////////////
//static ip members

void NetworkProfile::SetTerminalIP(const char *IP, const char *szMedia)
{
	setCFGNetworkParam(config::COMMS_STATIC_IP_TERMINAL_IP, szMedia, IP);
}

std::string NetworkProfile::GetTerminalIP(const char *szMedia)
{
	return getCFGNetworkParam(config::COMMS_STATIC_IP_TERMINAL_IP, szMedia);
}

void NetworkProfile::SetGatewayIP(const char *IP, const char *szMedia)
{
	setCFGNetworkParam(config::COMMS_STATIC_IP_GATEWAY_ADDRESS, szMedia, IP);
}

std::string NetworkProfile::GetGatewayIP(const char *szMedia)
{
	return getCFGNetworkParam(config::COMMS_STATIC_IP_GATEWAY_ADDRESS, szMedia);
}

void NetworkProfile::SetSubmnetMask(const char *IP, const char *szMedia)
{
	setCFGNetworkParam(config::COMMS_STATIC_IP_SUBNET_MASK, szMedia, IP);
}

std::string NetworkProfile::GetSubmnetMask(const char *szMedia)
{
	return getCFGNetworkParam(config::COMMS_STATIC_IP_SUBNET_MASK, szMedia);
}

void NetworkProfile::SetPrimaryDNS(const char *IP, const char *szMedia)
{
	setCFGNetworkParam(config::COMMS_STATIC_IP_DNS_PRIMARY_ADDRESS, szMedia, IP);
}

std::string NetworkProfile::GetPrimaryDNS(const char *szMedia)
{
	return getCFGNetworkParam(config::COMMS_STATIC_IP_DNS_PRIMARY_ADDRESS, szMedia);
}

void NetworkProfile::SetSecondaryDNS(const char *IP, const char *szMedia)
{
	setCFGNetworkParam(config::COMMS_STATIC_IP_DNS_SECONDARY_ADDRESS, szMedia, IP);
}

std::string NetworkProfile::GetSecondaryDNS(const char *szMedia)
{
	return getCFGNetworkParam(config::COMMS_STATIC_IP_DNS_SECONDARY_ADDRESS, szMedia);
}

//////////////////////////////////////////////////////////////////////////
void NetworkProfile::SetHostPort(const char *Port)
{
	setCFGNetworkParam(config::COMMS_HOST_PROFILE_PORT, mCurrentMedia.c_str(), Port);
}

void NetworkProfile::SetHostPort(int Port)
{
	std::ostringstream stm;
	stm << Port;
	SetHostPort(stm.str().c_str());
}

std::string NetworkProfile::GetHostPort()
{
	return getCFGNetworkParam(config::COMMS_HOST_PROFILE_PORT, mCurrentMedia.c_str());
}

void NetworkProfile::SetSSLEnabled(const char *SSLParam)
{
	std::string SSL = "/SSL";

	std::string mediaType = mCurrentMedia, oldMedia = mediaType;

	std::string::size_type i = mCurrentMedia.find(SSL);

	std::string sslEnabled = SSLParam;

	// Update media
	if((sslEnabled == "1") && ((i == std::string::npos)))
	{
		mediaType = mediaType + SSL;
		SetCurrentMedia(mediaType.c_str());
	}
	else if((sslEnabled != "1") && (i != std::string::npos))
	{
		mediaType.erase(i, SSL.length());
		SetCurrentMedia(mediaType.c_str());
	}

	setCFGParam(config::CONFIG_ACQUIRER_SSL_ENABLED, SSL.c_str());

	std::string hostIP;
	hostIP = GetHostURL(oldMedia.c_str());

	SetHostURL(hostIP.c_str(), mediaType.c_str());
}

void NetworkProfile::SetSSLEnabled(bool SSL)
{
	SetSSLEnabled(SSL ? "1" : "0");
}

std::string NetworkProfile::GetSSLEnabled()
{
	return getCFGParam(config::CONFIG_ACQUIRER_SSL_ENABLED);
}

void NetworkProfile::SetDHCPEnabled(const char *DHCP)
{
	setCFGNetworkParam(config::COMMS_ETHERNET_DHCP_ENABLED, MEDIA_ETHERNET, DHCP);
}

std::string NetworkProfile::GetDHCPEnabled()
{
	return getCFGNetworkParam(config::COMMS_ETHERNET_DHCP_ENABLED, MEDIA_ETHERNET);
}

//////////////////////////////////////////////////////////////////////////
void NetworkProfile::SetPhoneNumber(const char *Num)
{
	setCFGNetworkParam(config::COMMS_GPRS_PHONE_NUMBER, MEDIA_GPRS, Num);
}

std::string NetworkProfile::GetPhoneNumber()
{
	return getCFGNetworkParam(config::COMMS_GPRS_PHONE_NUMBER, MEDIA_GPRS);
}

void NetworkProfile::SetAPN(const char *APN)
{
	setCFGNetworkParam(config::COMMS_GPRS_PROFILE_APN, MEDIA_GPRS, APN);
}

std::string NetworkProfile::GetAPN()
{
	return getCFGNetworkParam(config::COMMS_GPRS_PROFILE_APN, MEDIA_GPRS);
}

void NetworkProfile::SetUserName(const char *UserName)
{
	setCFGNetworkParam(config::COMMS_GPRS_PROFILE_USER_NAME, MEDIA_GPRS, UserName);
}

std::string NetworkProfile::GetUserName()
{
	return getCFGNetworkParam(config::COMMS_GPRS_PROFILE_USER_NAME, MEDIA_GPRS);
}

void NetworkProfile::SetPassword(const char *Pwd)
{
	setCFGNetworkParam(config::COMMS_GPRS_PROFILE_PASSWORD, MEDIA_GPRS, Pwd);
}

std::string NetworkProfile::GetConnectionString()
{
	if(use_xml_profile_)
	{
		return "CONN_PROFILE.XML";
	}

	if(mCurrentMedia.empty())
		mCurrentMedia = GetCurrentMedia();

	std::stringstream ss;
	std::string ConnectionProfilePath =	getCFGParam(config::CONFIG_ACQUIRER_CONNECT_PROFILE_PATH);

	ss << "infosvc@" << DB_FILE_NAME_COMMS << "@" << ConnectionProfilePath << mCurrentMedia;

	std::string strCS = ss.str();
	return strCS;
}

bool NetworkProfile::ApplyCurrentProfile()
{
	std::string current_media = GetCurrentMedia();

	DBGF_TRACE("current_media [%s]", current_media.c_str());
	if(current_media == MEDIA_WIFI)
	{
		use_xml_profile_ = true;
	}
	
	std::string strConnectionString = GetConnectionString();
	AppComponents::getInstance()->getCIBAcquirer()->SetConnectionString(strConnectionString);

	return true;
}

std::string NetworkProfile::GetDeviceName() 
{ 
	std::string modelName;
	vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_MODEL_NAME, modelName);
	return modelName;
}

void NetworkProfile::SetExternalProfileName(const char *profile_name)
{
	external_profile_name_ = profile_name;

	SaveConnProfileXML();
}

bool NetworkProfile::CheckConnection()
{
	com_ErrorCodes err = COM_ERR_NONE;
	int result = com_AttachNetwork(external_profile_name_.c_str(), &err);
	DBGF_TRACE("AttachNet %d, %d", result, (int)err);
	if(result == 0)
	{
		result = com_DetachNetwork(external_profile_name_.c_str(), &err);
		DBGF_TRACE("DetachNet %d, %d", result, (int)err);
		return true;
	}

	return false;
}

bool NetworkProfile::SaveConnProfileXML()
{
	if(external_profile_name_.empty())
	{
		DBGF_TRACE("Network profile is not set");
		return false;
	}
	
	std::ofstream ofile("CONN_PROFILE.XML");
	if(!ofile.is_open())
	{
		DBGF_TRACE("Failed to open CONN_PROFILE %d", errno);
		return false;
	}

	ofile << "<CONNECTION_PROFILE>\n<CONNECTION>\n";
	ofile << "<TYPE>TCP</TYPE>\n";
	ofile << "<NETWORK>" << external_profile_name_ << "</NETWORK>\n";

	std::string addr = GetHostURL(mCurrentMedia.c_str());
	ofile << "<ADDRESS>" << addr << "</ADDRESS>\n";

	std::string port = GetHostPort();
	ofile << "<PORT>" << port << "</PORT>\n";
	ofile << "<TIMEOUT>" << 1000 << "</TIMEOUT>\n";
	ofile << "</CONNECTION>\n</CONNECTION_PROFILE>";

	ofile.close();

	return true;
}
