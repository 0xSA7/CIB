#include <stdio.h>

#include <log/liblog.h>
#ifdef _VRXEVO
#include <eoslog.h>
#include <svc_net.h>
#include "inf/infodb.h"
#else
#ifdef _VOS
#include "Framework\Core\Utilities\Socket.h"
#endif
#endif

#include <html/gui.h>
//#include <vats/atslib.h>
#include "Protocol.h"
#include <time.h>
#include <sstream>
#include "Framework\Core\Utilities\util.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\SystemUtils.h"
#include <fstream>
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework/AppComponents/Acquirer/CIBAcquirer/Acquirer.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
using namespace std;


#define ATSEVENT_CUSTOM_MESSAGE_VALIDATE	0x1020

namespace _protocol
{

Protocol* Protocol::ptrProtocolInstance = NULL;
std::string Protocol::m_sHostResponseTime = "";
std::string Protocol::m_sHostConnectTime = "";


Protocol* Protocol::GetInstance()
{
	if (!ptrProtocolInstance)		// Only allow one instance of class to be generated.
		ptrProtocolInstance = new Protocol;
	
	return ptrProtocolInstance;
}

void Protocol::DestroyProtocol()
{
	if (ptrProtocolInstance)
		delete ptrProtocolInstance;
	
	ptrProtocolInstance = NULL;
}

int Protocol::HostInit(void)
{
	com_ErrorCodes errorCode = COM_ERR_NONE; 
	
	if(com_Init(&errorCode) != 0)
	{
		if((errorCode != COM_ERR_ALREADY_INIT))
		{
			DBGF_TRACE("com_Init Error: %d", errorCode);
			ERROR_RETURN(HOST_COMM_INITIALIZATION_ERROR); //This is temp till ADK-COM returns the unique 4 byte error codes
		}
	}
	InitProtocolComErrorMap();      //Initialising Protocol COM error Mapping
	return SUCCESS;
}

// To be Removed only for testing
void test25concb(enum com_ConnectionEvent event, enum com_ConnectionType type, const void *data, void *priv, enum com_ErrorCodes com_errno){
	(void) priv;
	(void) data;
	char pass[]="SEEgypt@2699";
	DBGF_TRACE( "%s Got event! %d, %d, %d\n", __func__, event, type, com_errno);
	switch(event)
	{
	case COM_EVENT_SSL_CONFIRM_POLICY_OVERRIDE:
//		 com_SetPassword() with pwtype set to COM_PASSWORD_SSL_POLICY_ACCEPT and password "POLICY_ACCEPTED_INSECURE_NONPCICOMPLIANT_DANGEROUS"
		com_errno=COM_ERR_NONE;
				if(0!= com_SetPassword 	( COM_PASSWORD_SSL_POLICY_ACCEPT,
						data,
						"POLICY_ACCEPTED_INSECURE_NONPCICOMPLIANT_DANGEROUS",
						&com_errno
					))
				{

					DBGF_TRACE( "%s COM_EVENT_SSL_CONFIRM_POLICY_OVERRIDE:: com_SetPassword Failed! %d, %d, %d\n", __func__, event, type, com_errno);
				}
				else
					DBGF_TRACE( "%s COM_EVENT_SSL_CONFIRM_POLICY_OVERRIDE:: com_SetPassword success! %d, %d, %d\n", __func__, event, type, com_errno);
		break;
	case COM_EVENT_SSL_PKEY_PASSWORD_REQUIRED:
		com_errno=COM_ERR_NONE;
		if(0!= com_SetPassword 	( COM_PASSWORD_SSL_PKEY,
				data,
				pass,
				&com_errno
			))
		{

			DBGF_TRACE( "%s COM_EVENT_SSL_PKEY_PASSWORD_REQUIRED:: com_SetPassword Failed! %d, %d, %d\n", __func__, event, type, com_errno);
		}
		else
			DBGF_TRACE( "%s COM_EVENT_SSL_PKEY_PASSWORD_REQUIRED:: com_SetPassword success! %d, %d, %d\n", __func__, event, type, com_errno);
		break;
	case COM_EVENT_CONNECTION_ESTABLISHED :
	{
		int port =0;
		com_errno=COM_ERR_NONE;
		com_GetProfilePropertyInt(data,type,COM_PROFILE_PROP_INT_PORT,&port,&com_errno);

		DBGF_TRACE( "%s COM_EVENT_CONNECTION_ESTABLISHED :: data %s", __func__, data);

		DBGF_TRACE( "%s COM_EVENT_CONNECTION_ESTABLISHED :: port %d, %d, %d,%d\n", __func__, port, event, type, com_errno);

		char* ip = NULL;
		char **ipPtr = &ip;
		com_errno=COM_ERR_NONE;
		com_GetProfilePropertyString(data,type,COM_PROFILE_PROP_STRING_IPADDRESS,(const char**)ipPtr,&com_errno);
		DBGF_TRACE( "%s COM_EVENT_CONNECTION_ESTABLISHED :: ip %s, %d, %d,%d\n", __func__, *ipPtr, event, type, com_errno);

		std::string ipPort(*ipPtr);

		Acquirer* acquirer =(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
		acquirer->setConnectedIP(ipPort);
		acquirer->setConnectedPort(std::to_string(port));

		ipPort.append(":").append(std::to_string(port));
		generic::StatusVC::displayWaitingStatus("Connecting",tr(UI_STR_PLEASE_WAIT),ipPort);
		break;
	}
	/*case COM_EVENT_CONNECTION_NEXT :
	{

		DBGF_TRACE( "%s COM_EVENT_CONNECTION_NEXT :: data %s", __func__, data);

		int port =0;
		com_errno=COM_ERR_NONE;
		com_GetProfilePropertyInt(data,type,COM_PROFILE_PROP_INT_PORT,&port,&com_errno);


		DBGF_TRACE( "%s COM_EVENT_CONNECTION_NEXT :: port %d, %d, %d,%d\n", __func__, port, event, type, com_errno);

		char* ip = NULL;
		char **ipPtr = &ip;
		com_errno=COM_ERR_NONE;
		com_GetProfilePropertyString(data,type,COM_PROFILE_PROP_STRING_IPADDRESS,(const char**)ipPtr,&com_errno);
		DBGF_TRACE( "%s COM_EVENT_CONNECTION_NEXT :: ip %s, %d, %d,%d\n", __func__, *ipPtr, event, type, com_errno);

		std::string ipPort(*ipPtr);
		ipPort.append(":").append(std::to_string(port));
		generic::StatusVC::displayWaitingStatus("Connecting",tr(UI_STR_PLEASE_WAIT),ipPort);
	}
		break;*/
	default:
		break;
	}

}
int Protocol::HostConnectAsync(std::string /*[in]*/ConnectionProfile)
{
    com_ErrorCodes errorCode = COM_ERR_NONE;

    DBGF_TRACE("HostConnectAsync");

    if (Handle != NULL)
    {
        DBGF_TRACE("com_ConnectClose...");
        if (com_ConnectClose(Handle, &errorCode) != 0)
        {
            DBGF_TRACE("com_ConnectClose Error: %d", errorCode);
            ERROR_RETURN(HOST_COMM_DISCONNECT_ERROR);
        }
        DBGF_TRACE("com_ConnectClose done");
        Handle = NULL;
    }

    uint64_t HostConnectStartTime_t = utility::SystemUtils::GetUTCInMillisecs();

    DBGF_TRACE("com_ConnectAsync...");
    Handle = com_ConnectAsync(ConnectionProfile.c_str(), test25concb, NULL, &errorCode);
    DBGF_TRACE("com_ConnectAsync ret handle %x err %d", Handle, errorCode);
    if (Handle == NULL)
    {
        DBGF_TRACE("com_Connect Error: [%d]", errorCode);
        ERROR_RETURN(HOST_COMM_CONNECT_ERROR);
    }

    uint64_t HostConnectEndTime_t = utility::SystemUtils::GetUTCInMillisecs();
    uint64_t seconds = HostConnectEndTime_t - HostConnectStartTime_t;
    m_sHostConnectTime = utility::ulltostr(seconds);

    DBGF_TRACE("HostConnectAsync done, time : %s",m_sHostConnectTime.c_str());

    prvConnectionProfil = ConnectionProfile;

    return SUCCESS;

}

int Protocol::HostConnectWait()
{
    com_ErrorCodes errorCode = COM_ERR_NONE;
    bool SSL = false;
    GetSSLStatus(SSL);

    DBGF_TRACE("HostConnectWait");

    uint64_t HostConnectStartTime_t = utility::SystemUtils::GetUTCInMillisecs();

    DBGF_TRACE("com_ConnectWait... handle %d", Handle);
    /*com_WaitStatus waitstatus=com_ConnectWait(Handle,60000, &errorCode) ;
    if (waitstatus!= COM_CONNECTION_STATUS_CONNECT)
    {
        DBGF_TRACE("com_Connect Wait Error: [%d]", errorCode);
        ERROR_RETURN(HOST_COMM_CONNECT_ERROR);
    }*/

    com_WaitStatus waitstatus=COM_CONNECTION_STATUS_TIMEOUT;
	do{
		waitstatus=COM_CONNECTION_STATUS_TIMEOUT;
		errorCode = COM_ERR_NONE;
		waitstatus= com_ConnectWait(Handle, /*3 * 60000*/1000, &errorCode) ;
		 DBGF_TRACE("com_ConnectWait... handle %d waitstatus:%d err:%s", Handle,waitstatus,com_GetErrorString(errorCode));
	}while(waitstatus==COM_CONNECTION_STATUS_TIMEOUT);

	if (waitstatus!= COM_CONNECTION_STATUS_CONNECT)
	{
		DBGF_TRACE("com_Connect Wait Error: [%d %s]", errorCode,com_GetErrorString(errorCode));

		//generic::StatusVC::displayAlertStatus("Connection failed",com_GetErrorString(errorCode),generic::IconType::CROSS_ICON);
		generic::AlertMessageViewController::displayError("Connection failed", com_GetErrorString(errorCode));
		ERROR_RETURN(HOST_COMM_CONNECT_ERROR);
	}
    if (SSL)
    {
        DBGF_TRACE("com_ConnectGetSslFD...");
        SocketID = com_ConnectGetSslFD(Handle, &errorCode);
        DBGF_TRACE("com_ConnectGetSslFD ret SocketID %d err %d", SocketID, errorCode);
    }
    else
    {
        DBGF_TRACE("com_ConnectGetFD...");
        SocketID = com_ConnectGetFD(Handle, &errorCode);
        DBGF_TRACE("com_ConnectGetFD ret SocketID %d err %d", SocketID, errorCode);
    }

    if ((SocketID) <= 0)
    {
        DBGF_TRACE("com_Connect Error: %d", errorCode);
        ERROR_RETURN(HOST_COMM_SOCKET_ERROR);
    }

    uint64_t HostConnectEndTime_t = utility::SystemUtils::GetUTCInMillisecs();
    uint64_t seconds = HostConnectEndTime_t - HostConnectStartTime_t;
    m_sHostConnectTime = utility::ulltostr(seconds);

    DBGF_TRACE("HostConnectWait done, time : %s", m_sHostConnectTime.c_str());

    return SUCCESS;

}

int Protocol::HostConnect(std::string /*[in]*/ConnectionProfile)
{

    com_ErrorCodes errorCode = COM_ERR_NONE;

    bool SSL = false;
    GetSSLStatus(SSL);

    DBGF_TRACE("HostConnect...");

    if (Handle != NULL)
    {
        DBGF_TRACE("com_ConnectClose...");
        if (com_ConnectClose(Handle, &errorCode) != 0)
        {
            DBGF_ERROR("com_ConnectClose Error: %d", errorCode);
            ERROR_RETURN(HOST_COMM_DISCONNECT_ERROR);
        }
        Handle = NULL;
    }

    uint64_t HostConnectStartTime_t = utility::SystemUtils::GetUTCInMillisecs();

    DBGF_TRACE("com_Connect... profile %s", ConnectionProfile.c_str());
    Handle = com_Connect(ConnectionProfile.c_str(), test25concb, NULL, 3 * 60000, &errorCode);
    DBGF_TRACE("com_Connect ret handle %x err %d", Handle, errorCode);
    if (Handle == NULL)
    {
        DBGF_ERROR("com_Connect Error: [%d] handle %x", errorCode, Handle);
        ERROR_RETURN(MapLibComError(errorCode));
    }



    if (SSL)
    {
        DBGF_TRACE("com_ConnectGetSslFD...");
        SocketID = com_ConnectGetSslFD(Handle, &errorCode);
        DBGF_TRACE("com_ConnectGetSslFD ret SocketID %d err %d", SocketID, errorCode);
    }
    else
    {
        DBGF_TRACE("com_ConnectGetFD...");
        SocketID = com_ConnectGetFD(Handle, &errorCode);
        DBGF_TRACE("com_ConnectGetFD ret SocketID %d err %d", SocketID, errorCode);
    }

    if ((SocketID) <= 0)
    {
        DBGF_ERROR("com_Connect Error: %d", errorCode);
        ERROR_RETURN(HOST_COMM_SOCKET_ERROR);
    }

    uint64_t HostConnectEndTime_t = utility::SystemUtils::GetUTCInMillisecs();
    uint64_t seconds = HostConnectEndTime_t - HostConnectStartTime_t;
    m_sHostConnectTime = utility::ulltostr(seconds);

    DBGF_TRACE("HostConnect done");
    return SUCCESS;
}

int Protocol::HostDisconnect(std::string /*[in]*/AcquirerID)
{
	com_ErrorCodes errorCode = COM_ERR_NONE;
	//Muni_R1 - Needs Error Handling
	if(Handle != NULL)
	{
		if (com_ConnectClose(Handle, &errorCode) != 0)
		{
			DBGF_TRACE("com_Connect Error: %d", errorCode);
			ERROR_RETURN(HOST_COMM_DISCONNECT_ERROR);
		}
	}
	Handle = NULL;
	return SUCCESS;
}

int Protocol::PostMessage(char */*[in]*/InMessage, int InMessageLen, char */*[out]*/OutMessage, int &OutMessageLen, int Timeout)
{
	int retval, SendSize = 0;
	fd_set readSet;
	fd_set errorSet;
	struct timeval timeout;
	com_ErrorCodes errorCode = COM_ERR_NONE;
	char SendBuffer[1024] = {0}, RecvBuffer [1024] = {0};

	SendBuffer[0] = InMessageLen / 0x100;
	SendBuffer[1] = InMessageLen % 0x100;
	SendSize += 2;

	memcpy(SendBuffer+2, InMessage, InMessageLen);
	SendSize += InMessageLen;

	ofstream myfile;
	  myfile.open ("req.txt",ios::out | ios::binary);
	  myfile.write ((char*)SendBuffer, SendSize);
	  myfile.close();

	if(Handle != NULL)
	{
		uint64_t HostSendTime_t = utility::SystemUtils::GetUTCInMillisecs();
	
		DBGF_TRACE("Sending %s  - %d \n", SendBuffer, SendSize);
		utility::util::printHexLog((unsigned char*)SendBuffer,SendSize);
		DBGF_TRACE("com_Send... handle %x", Handle);
		retval = com_Send(Handle,  SendBuffer, SendSize , &errorCode);
		DBGF_TRACE("com_Send returned %d %d", retval, errorCode);
		if(retval < 0)
		{
		    DBGF_ERROR("Send Error: %d ErrorCode:%d\n", retval,errorCode);
			ERROR_RETURN(HOST_COMM_SEND_ERROR);
		}

#ifdef _VATS
	    if(AtsIsActive())
	    {
	        if (SendSize > 0)
	    	    if (ATSERROR_OK != AtsSendEvent(ATSEVENT_CUSTOM_MESSAGE_VALIDATE, SendSize, SendBuffer))
	    			LOGF_ERROR("AtsSendEvent() Failure !!!");
	    }
#endif

		timeout.tv_sec = Timeout;
		timeout.tv_usec = 0;
		FD_ZERO(&readSet);
		FD_ZERO(&errorSet);
		FD_SET(SocketID, &readSet);
		FD_SET(SocketID, &errorSet);

		DBGF_TRACE("select... SocketID %d timeout %d", SocketID, timeout.tv_sec);
        int fdCount = select(SocketID+1, &readSet, NULL, &errorSet, &timeout);
        DBGF_TRACE("select returned %d", fdCount);
        int readFdSet = FD_ISSET(SocketID, &readSet);
        DBGF_TRACE("FD_ISSET read_fd returned %d", readFdSet);
        int errorFdSet = FD_ISSET(SocketID, &errorSet);
        DBGF_TRACE("FD_ISSET error_fd returned %d", errorFdSet);

        if ( (fdCount <= 0) || (readFdSet == 0) || (errorFdSet != 0))
        {
            DBGF_ERROR("Getting socket ready failed. select returned %d. readFd %d errorFd %d", fdCount, readFdSet, errorFdSet);
            ERROR_RETURN(HOST_COMM_RECV_ERROR);
        }

        DBGF_TRACE("com_Receive... handle %x", Handle);
        retval = com_Receive(Handle, RecvBuffer, sizeof(RecvBuffer)-1, &errorCode);
        DBGF_TRACE("com_Receive returned %d %d", retval, errorCode);

        if ((errorCode != COM_ERR_NONE)||(retval ==0))
        {
            DBGF_ERROR("Receiving data failed. retval %d err %d", retval, errorCode);
            ERROR_RETURN(HOST_COMM_RECV_ERROR);
        }

		utility::util::printHexLog((unsigned char*)RecvBuffer,retval);
		RecvBuffer[sizeof(RecvBuffer)-1]='\0';
		memcpy(OutMessage, RecvBuffer+2, retval - 2); 
		OutMessageLen = retval - 2;

		uint64_t HostRecvTime_t = utility::SystemUtils::GetUTCInMillisecs();
		uint64_t seconds = HostRecvTime_t - HostSendTime_t;
		std::string strHostResponseTime = utility::ulltostr(seconds);

		SetHostResponseTime(strHostResponseTime); //this value is used in TransactionManager::Execute to record statistics -  for now.
	}
	else
	{
	    DBGF_ERROR("com_Connect Error");
		ERROR_RETURN(HOST_COMM_CONNECT_ERROR);
	}
	return SUCCESS;
}

/* static function for recording statistics */
std::string Protocol::GetHostConnectTime()
{
    return m_sHostConnectTime;
}

/* static getters / setters for recording statistics */
std::string Protocol::GetHostResponseTime()
{
	return m_sHostResponseTime;
}

void Protocol::SetHostResponseTime(std::string& strHostResponseTime)
{
	m_sHostResponseTime = strHostResponseTime;
}

void Protocol::GetSSLStatus(bool &value)
{
	m_ProtocolDataContainer->GetDataBool(TAG_PRT_SSL_ENABLED, value);
}

void Protocol::SetSSLStatus(bool value)
{
    m_ProtocolDataContainer->SetDataBool(TAG_PRT_SSL_ENABLED, value);
}

int Protocol::MapLibComError(com_ErrorCodes comErrorCode)
{
	DBGF_TRACE("Received com Error code %d ",(int)comErrorCode);
	int ProtocolErrorCode=HOST_COMM_CONNECT_ERROR;
	//To Do: [Sunil] Uncomment for ErrorCode after ADK-Com Fix ADKCOM-278
//	if(ProtocolComErrorMap.find(comErrorCode) != ProtocolComErrorMap.end())
//	{
//		ProtocolErrorCode=ProtocolComErrorMap[comErrorCode];
//	}

	DBGF_TRACE("Returning Protocol  Error code %d ",ProtocolErrorCode);
	return ProtocolErrorCode;

}

void Protocol::InitProtocolComErrorMap()
{

	ProtocolComErrorMap[COM_ERR_INVALID_PARAM]= HOST_COMM_INVALID_PARAM_ERROR ;
	ProtocolComErrorMap[COM_ERR_ALREADY_EST]= HOST_COMM_ALREADY_EST_ERROR ;
	ProtocolComErrorMap[COM_ERR_NO_INIT]= HOST_COMM_NO_INIT_ERROR ;
	ProtocolComErrorMap[COM_ERR_CON_CORRUPT]= HOST_COMM_CON_CORRUPT_ERROR ;
	ProtocolComErrorMap[COM_ERR_CON_INVALID]= HOST_COMM_CON_INVALID_ERROR ;
	ProtocolComErrorMap[COM_ERR_CON_USED]= HOST_COMM_CON_USED_ERROR ;
	ProtocolComErrorMap[COM_ERR_CON_INVALIDHOST]= HOST_COMM_CON_INVALIDHOST_ERROR ;
	ProtocolComErrorMap[COM_ERR_CON_TIMEOUT]= HOST_COMM_CON_TIMEOUT_ERROR ;
	ProtocolComErrorMap[COM_ERR_NET_SIM_VERIFY]= HOST_COMM_NET_SIM_VERIFY_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_NOSIM]= HOST_COMM_NOSIM_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_GSM_PWR]= HOST_COMM_GSM_PWR_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_PIN_PUK_VERIFY]= HOST_COMM_PIN_PUK_VERIFY_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_IN_USE]= HOST_COMM_IN_USE_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_DETACHED]= HOST_COMM_DETACHED_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_NO_CARRIER]= HOST_COMM_NO_CARRIER_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_NO_DIAL_TONE]= HOST_COMM_NO_DIAL_TONE_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_NO_ANSWER]= HOST_COMM_NO_ANSWER_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_SDLC_FAIL]= HOST_COMM_SDLC_FAIL_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_LINE_IN_USE]= HOST_COMM_LINE_IN_USE_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_BUSY]= HOST_COMM_REMOTE_BUSY_ERROR ;
	ProtocolComErrorMap[COM_ERR_DEV_NO_CABLE]= HOST_COMM_NO_CABLE_ERROR ;
}

int Protocol::GetSocketID(){
	return SocketID;
}

}/* namespace acquirer */

