//////////////////////////////////////////////////////////////////////////

#include "NetworkProfile.h"
#include <log/liblog.h>
#include <sysinfo/sysinfo.h>
#include <com/libcom.h>
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "keys.h"
#include "keys_comms.h"
#include "Framework\Core\PlatformSpecific\System.h"
#include <sstream>
#include <iomanip>
#include <fstream>
#include <errno.h>
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include <string.h>
#include "Framework\Presentation\UI\UIDefines.h"
#include <algorithm>
#include "Framework\Presentation\UI\Translation.h"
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

std::string NetworkProfile::GetCurrentMediaDynamic(common::ActiveMediaModes Mode)
{
	switch(Mode){
	case common::ActiveMediaModes::AUTH:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA);
	case common::ActiveMediaModes::DCC:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_DCC);
	case common::ActiveMediaModes::TMS:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_TMS);
	case common::ActiveMediaModes::TMSAPP:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_TMSAPP);
	case common::ActiveMediaModes::UPG:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_UPG);
	case common::ActiveMediaModes::RM:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_RM);
	case common::ActiveMediaModes::MPGS:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_MPGS);
	case common::ActiveMediaModes::IPN:
		return getCFGParam(config::CONFIG_IPN_ACTIVE_MEDIA);
	default:
		return getCFGParam(config::CONFIG_ACQUIRER_ACTIVE_MEDIA);
	}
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

	//setCFGParam(config::CONFIG_ACQUIRER_SSL_ENABLED, SSL.c_str());

	std::string hostIP;
	hostIP = GetHostURL(oldMedia.c_str());

	SetHostURL(hostIP.c_str(), mediaType.c_str());
}

void NetworkProfile::SetSSLEnabled(bool SSL)
{
	SetSSLEnabled(SSL ? "1" : "0");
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

void NetworkProfile::GetSIMSerial(int currentSIM)
{
	char SIMSerial[30];
	memset(SIMSerial,0,sizeof(SIMSerial));
	com_ErrorCodes com_errno;
	int res = -2,result = -2;
	res = com_GetDevicePropertyString(COM_PROP_GSM_SIM_ID ,SIMSerial,sizeof(SIMSerial),& com_errno);
	if(res < 0){
		DBGF_TRACE("Failed to Get SIM Serial, %d, %d", res,com_errno);
		strcpy(SIMSerial,"UNDEFINED");
	}else{
		DBGF_TRACE("SIM Serial is %s", SIMSerial);
	}

	if(currentSIM == 1)
		setCFGParam(config::CONFIG_HOST_MERCHANT_CONFIG_SIM1_SERIAL,SIMSerial);
	if(currentSIM == 2)
		setCFGParam(config::CONFIG_HOST_MERCHANT_CONFIG_SIM2_SERIAL, SIMSerial);
	//return std::string(SIMSerial);
}

std::string NetworkProfile::GetCurrentSIM()
{
	char mOperator[15];
	memset(mOperator,0,sizeof(mOperator));
	com_ErrorCodes com_errno;
	int res = -2,result = -2;
	res = com_GetDevicePropertyString(COM_PROP_GSM_HOME_OPERATOR,mOperator,sizeof(mOperator),& com_errno);
	if(res < 0){
		DBGF_TRACE("Failed to Get Operator Name, %d, %d", res,com_errno);
		DBGF_TRACE("Setting Default Operator Vodafone");
		memset(mOperator,0,sizeof(mOperator));
		strcpy(mOperator,"UNDEFINED");
	}else{
		//DBGF_TRACE("Operator is %s", mOperator);

	}

	int selectedSIM =-1;

	selectedSIM= COM_SIM_SLOT_CURRENT;
	result = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&selectedSIM,&com_errno);
	//DBGF_TRACE("Current SIM %d, %d",selectedSIM,com_errno);

	std::string s="";
	s.append(std::to_string(selectedSIM)).append(" ").append(mOperator);



	GetSIMSerial(selectedSIM);

	return s;
}

std::string NetworkProfile::GetSIMSignal()
{
	com_ErrorCodes com_errno;
	int result = -2;
	int signal = 0;
	result = com_GetDevicePropertyInt(COM_PROP_GSM_SIGNAL_PERCENTAGE ,&signal,&com_errno);
//	DBGF_TRACE("SIM SIgnal %d, %d",signal,com_errno);

	std::string s="";
	s.append(std::to_string(signal)).append(" %");
	return s;
}
int NetworkProfile::GetIntSIMSignal()
{
	com_ErrorCodes com_errno;
	int result = -2;
	int signal = 0;
	result = com_GetDevicePropertyInt(COM_PROP_GSM_SIGNAL_PERCENTAGE ,&signal,&com_errno);
//	DBGF_TRACE("SIM SIgnal %d, %d",signal,com_errno);

	//std::string s="";
	//s.append(std::to_string(signal)).append(" %");
	return signal;
}

bool NetworkProfile::Ping()
{/*
	generic::StatusVC statusMsg;
	statusMsg.setStyle(generic::WAIT_STYLE);
	statusMsg.setTitle("Ping");
	statusMsg.setHeader("Please Wait..");
	statusMsg.setMessage("PINGING");
	statusMsg.executeAsMessage();


	std::string PingIP = "",SecondPingIP = "";

	PingIP = getCFGParam(config::CONFIG_HOST_MERCHANT_CONFIG_PINGIP);
	SecondPingIP = getCFGParam(config::CONFIG_HOST_MERCHANT_CONFIG_SECONDPINGIP);


	DBGF_TRACE("PingIP %s",PingIP.c_str());
	DBGF_TRACE("SecondPingIP %s",SecondPingIP.c_str());

	int result = -2;
	com_PingInfo PingErrorresult;
	com_ErrorCodes com_errno;
	std::string mCurrentMedia = GetCurrentMedia();
	com_Interfaces interface;
	if(mCurrentMedia.find("GPRS") != std::string::npos){
		interface = COM_INTERFACE_GPRS0;
		DBGF_TRACE("iNTERFACE is GPRS");
	}else{
		interface = COM_INTERFACE_ETH0;
		DBGF_TRACE("iNTERFACE is ETH");
	}
	result = com_Ping(PingIP.c_str(),interface,4,5,&PingErrorresult,&com_errno);

	if(result == 0){
		generic::AlertMessageViewController::displayNotification("Ping", "Ping Success");
		return true;
	}else{
		DBGF_TRACE("Ping1 Failed, %d, %d", result,com_errno);
		result = com_Ping(SecondPingIP.c_str(),interface,4,5,&PingErrorresult,&com_errno);
		if(result == 0){
			generic::AlertMessageViewController::displayNotification("Ping", "Ping Success");
			return true;
		}
	}
	DBGF_TRACE("Ping2 Failed, %d, %d", result,com_errno);
	generic::AlertMessageViewController::displayError("Ping", "Ping Failed");
	*/
	return false;
}
std::string NetworkProfile::GetConnectionString(common::ActiveMediaModes Mode)
{
	if(use_xml_profile_)
	{
		return "CONN_PROFILE.XML";
	}

	//if(mCurrentMedia.empty())
	//if(dcc == 1){
		mCurrentMedia = GetCurrentMediaDynamic(Mode);
	/*}else{
		mCurrentMedia = GetCurrentMedia();
	}*/


	std::stringstream ss;
	std::string ConnectionProfilePath =	getCFGParam(config::CONFIG_ACQUIRER_CONNECT_PROFILE_PATH);

	if(mCurrentMedia.find("GPRS") != std::string::npos){
		std::string theRest = "";
		theRest = mCurrentMedia.substr(4);// /SSL
		int res = -1;
		char mOperator[15];
		memset(mOperator,0,sizeof(mOperator));
		com_ErrorCodes com_errno;

		res = com_GetDevicePropertyString(COM_PROP_GSM_HOME_OPERATOR,mOperator,sizeof(mOperator),& com_errno);
		if(res < 0){
			DBGF_TRACE("Failed to Get Operator Name, %d, %d", res,com_errno);
			DBGF_TRACE("Setting Operator Undefined");
			memset(mOperator,0,sizeof(mOperator));
			strcpy(mOperator,"VODAFONE");
		}else{
			DBGF_TRACE("Operator is %s", mOperator);
		}
		mCurrentMedia = "GPRS/";
		mCurrentMedia.append(mOperator).append(theRest);
		utility::toUpper(mCurrentMedia);
	}



	ss << "infosvc@" << AppComponents::getInstance()->getConfig()->getDB_File_Name_Comm() << "@" << ConnectionProfilePath << mCurrentMedia;

	std::string strCS = ss.str();
	DBGF_TRACE("conectionString is %s", strCS.c_str());
	return strCS;
}
std::string NetworkProfile::getNetwork(){

	std::string NetworkProfilePath =getCFGParam(config::CONFIG_ACQUIRER_NETWORK_PROFILE_PATH);

	int res = -1;
	char mOperator[15];
	memset(mOperator,0,sizeof(mOperator));
	com_ErrorCodes com_errno;

	res = com_GetDevicePropertyString(COM_PROP_GSM_HOME_OPERATOR,mOperator,sizeof(mOperator),& com_errno);
	if(res < 0){
		DBGF_TRACE("Failed to Get Operator Name, %d, %d", res,com_errno);
		DBGF_TRACE("Setting Operator Undefined");
		memset(mOperator,0,sizeof(mOperator));
		strcpy(mOperator,"VODAFONE");
	}else{
		DBGF_TRACE("Operator is %s", mOperator);
	}

	std::string sOperator(mOperator);
	std::transform(sOperator.begin(),sOperator.end(),sOperator.begin(),::toupper);
	NetworkProfilePath.append("GPRS/").append(sOperator);
	return NetworkProfilePath;
}
std::string NetworkProfile::ApplyCurrentProfile()
{
	std::string current_media = GetCurrentMedia();

	DBGF_TRACE("current_media [%s]", current_media.c_str());
	if(current_media == MEDIA_WIFI)
	{
		use_xml_profile_ = true;
	}
	
	std::string strConnectionString = GetConnectionString(common::ActiveMediaModes::AUTH);
	AppComponents::getInstance()->getCIBAcquirer()->SetConnectionString(strConnectionString);

	return strConnectionString;
}
std::string NetworkProfile::ApplyProfile(common::ActiveMediaModes Mode)
{
	std::string current_media = GetCurrentMediaDynamic(Mode);

	DBGF_TRACE("current_media [%s]", current_media.c_str());
	if(current_media == MEDIA_WIFI)
	{
		use_xml_profile_ = true;
	}

	std::string strConnectionString = GetConnectionString(Mode);
	AppComponents::getInstance()->getCIBAcquirer()->SetConnectionString(strConnectionString);

	return strConnectionString;
}

void NetworkProfile::comRestart(){

	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
					tr(UI_STR_PLEASE_WAIT),
					"Restarting Network...");

	std::string network = getNetwork();
	std::stringstream ss;
	ss << "infosvc@" << AppComponents::getInstance()->getConfig()->getDB_File_Name_Comm() << "@" << network;

	std::string strCS = ss.str();
	DBGF_TRACE("Network %s", strCS.c_str());

	if(AppComponents::getInstance()->getConfig()->set(strCS+"/timeout", "120000")){
		DBGF_TRACE("set timeout Success..");
	}else{
		DBGF_TRACE("set timeout Failed..");
	}

	/*std::string conPath = ApplyProfile(common::ActiveMediaModes::AUTH);

	int index = 0;
	index = conPath.find("com/");
	if (index != std::string::npos) {
		std::string c = conPath.substr(index);
		conPath =c ;
	}
	DBGF_TRACE("ConnProfile %s", conPath.c_str());
	if(AppComponents::getInstance()->getConfig()->set(conPath+"/0/bind", "1")){
		DBGF_TRACE("set bind Success..");
	}else{
		DBGF_TRACE("set bind Failed..");
	}*/
	com_ErrorCodes err = COM_ERR_NONE;
	int result = com_NetworkRestart(strCS.c_str(), &err);
	DBGF_TRACE("com_NetworkRestart %d, %d", result, (int)err);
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

std::string NetworkProfile::gitProfileProp(std::string profile,common::ProfileProps prop){
	std::string value ="";
	int index = 0;
	index = profile.find("com/");
	if (index != std::string::npos) {
		std::string c = profile.substr(index);
		profile =c ;
	}

	switch (prop){
	case common::ProfileProps::PRIMARY_IP:
		AppComponents::getInstance()->getConfig()->get(profile+"/0/address", value);
		break;
	case common::ProfileProps::PRIMARY_PORT:
		AppComponents::getInstance()->getConfig()->get(profile+"/0/port", value);
		break;
	case common::ProfileProps::SECONDRY_IP:
		AppComponents::getInstance()->getConfig()->get(profile+"/1/address", value);
		break;
	case common::ProfileProps::SECONDRY_PORT:
		AppComponents::getInstance()->getConfig()->get(profile+"/1/port", value);
		break;
	case common::ProfileProps::NETWORK:
		AppComponents::getInstance()->getConfig()->get(profile+"/0/network", value);
		break;
	default:
		break;
	}
	return value;
}

bool NetworkProfile::SwitchSIM(std::string profile,int currentSIM){
	int targetSIMStatus=0;
	int currentSIMStatus=0;
	com_ErrorCodes L_attachError;
	com_ErrorCodes com_errno;
	int retVal,features,res = -2,targetSIM;

	retVal = com_GetDevicePropertyInt(COM_PROP_SUPPORTED_FEATURES_1 ,&features,&com_errno);
	if(retVal <0 ){
		DBGF_TRACE("Failed to get Terminal Features");
		return false;
	}

	if(!( features & COM_FEATURE1_DUAL_SIM)){return false;}

	if(currentSIM == COM_SIM_SLOT_CURRENT){
		retVal = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&currentSIM,&com_errno);
		DBGF_TRACE("Current SIM %d, %d",currentSIM,com_errno);
		if(retVal <0)
			return false;
	}

	targetSIM=(currentSIM==COM_SIM_SLOT_2)?COM_SIM_SLOT_1:COM_SIM_SLOT_2;

	generic::StatusVC::displayWaitingStatus("SWITCHING",
	tr(UI_STR_PLEASE_WAIT),
	"Switching from SIM "+utility::inttostr(currentSIM)+" to SIM "+utility::inttostr(targetSIM));


	int lCounter=0;
	do{
		if(COM_GPRS_SIM_BUSY==currentSIMStatus)
		{
			if((lCounter*500)>40000){
				return false;
			}
			lCounter++;
			platform::PlatformDependencyOwner::getStub().sleep(500);
		}
		retVal =com_GetDevicePropertyInt(COM_PROP_GSM_GET_SIM_STATUS ,&currentSIMStatus,&com_errno);
		DBGF_TRACE("Current SIM %d status %d=>  %d, res %d",currentSIM,currentSIMStatus,com_errno,retVal);

		if(retVal <0)
				return false;

	}while(COM_GPRS_SIM_BUSY==currentSIMStatus);

	com_DetachNetwork(gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&L_attachError);
	retVal  = com_SetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,targetSIM,&com_errno);
	DBGF_TRACE("Switch from SIM %d to %d=>  %d, res %d",currentSIM,targetSIM,com_errno,retVal);
	if(retVal <0){
		com_AttachNetwork(gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&L_attachError);
		return false;
	}

	lCounter=0;
	do{
		if(COM_GPRS_SIM_BUSY==targetSIMStatus)
		{
			if((lCounter*500)>40000){
							return false;
						}
			lCounter++;
			platform::PlatformDependencyOwner::getStub().sleep(500);
		}
		retVal  = com_GetDevicePropertyInt(COM_PROP_GSM_GET_SIM_STATUS ,&targetSIMStatus,&com_errno);
		DBGF_TRACE("Target SIM %d status %d=>  %d, res %d",targetSIM,targetSIMStatus,com_errno,retVal);
		if(retVal <0){

			com_AttachNetwork(gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&L_attachError);//??
				return false;
		}
	}while(COM_GPRS_SIM_BUSY==targetSIMStatus);


	if((COM_GPRS_SIM_NOT_PRESENT==targetSIMStatus)&&(COM_GPRS_SIM_NOT_PRESENT!=currentSIMStatus))		{
		//target sim not present switch back to original sim
		com_SetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,currentSIM,&com_errno);

		com_AttachNetwork(gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&L_attachError);//??
		return false;
	}
	return true;
}
int NetworkProfile::WaitForSIMState(int aTimeOut){
	int lCounter=0;
	int retVal;
	int currentSIMStatus=COM_GPRS_SIM_BUSY;
	int sleepTime=500;
	int selectedSIM;
	com_ErrorCodes com_errno;
	selectedSIM= COM_SIM_SLOT_CURRENT;

//	retVal = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&selectedSIM,&com_errno);
//	DBGF_TRACE("Current SIM %d, %d (s)",selectedSIM,com_errno,com_GetErrorString(com_errno));

	do{
		if(COM_GPRS_SIM_BUSY==currentSIMStatus)
		{
			if((lCounter*sleepTime)>(aTimeOut*1000)){
				return currentSIMStatus;
			}
			lCounter++;
		}

		platform::PlatformDependencyOwner::getStub().sleep(sleepTime);
		retVal =com_GetDevicePropertyInt(COM_PROP_GSM_GET_SIM_STATUS ,&currentSIMStatus,&com_errno);
		DBGF_TRACE("Current SIM %d status %d=>  %d (%s) , res %d",selectedSIM,currentSIMStatus,com_errno,com_GetErrorString(com_errno),retVal);

//		if(retVal <0)
//				return currentSIMStatus;

	}while((COM_GPRS_SIM_BUSY==currentSIMStatus)||(com_ErrorCodes::COM_ERR_TRY_AGAIN==com_errno));


	if(	COM_GPRS_SIM_READY!=currentSIMStatus){
		std::string lErrStr;
		switch(currentSIMStatus){
		case COM_GPRS_SIM_NEEDS_PIN://   = 1, /* PIN is needed, SIM is not ready */
			lErrStr="SIM need PIN";
			break;
		case 	COM_GPRS_SIM_NEEDS_PUK://   = 2, /* PUK is needed, SIM is locked */
			lErrStr="SIM need PUK";
			break;
		case 	COM_GPRS_SIM_BUSY: //       = 3, /* Currently the status cannot be obtained, try again later */
			lErrStr="SIM is busy";
			break;
		case 	COM_GPRS_SIM_NOT_PRESENT:// = 4, /* There is currently no SIM present */
			lErrStr="SIM not present";
			break;
		//case 	COM_GPRS_SIM_FAILURE://     = 5, /* SIM Failure */
			//lErrStr="SIM failure";
			//break;
		//case 	COM_GPRS_SIM_WRONG://       = 6  /* SIM wrong */
			//lErrStr="SIM wrong";
			//break;
		default:
			lErrStr="unknown SIM error";
			break;
		}
		generic::AlertMessageViewController::displayError("Communication Failure",lErrStr);

	}
	return currentSIMStatus;
}
