
#include "KeyManager.h"
#include <log/liblog.h>
#include <sysinfo/sysinfo.h>
#include <com/libcom.h>
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"

#include "Framework\AppComponents\Config\ConfigINI\ConfigINI.h"
#include<sstream>

#include "Framework/Core/Shared/PrepareDUKPTkey.h"
namespace RefPayApp {

//Connection status
#define CONNECTED 1
#define CONNECTING 0
#define NOT_CONNECTED -1
#define MAX_STRING_SIZE 100
static int waitForData(com_ConnectHandle *handle, int writeable, unsigned int timeout)
{
	enum com_ConnectionType type = com_GetConnectionType(handle, NULL);
	fd_set select_set;
	struct timeval select_timeout;
	int socket;

	if(type == COM_CONNECTION_TYPE_SSL)
	{
		socket = com_ConnectGetSslFD(handle, NULL);
	}
	else
	{
		socket = com_ConnectGetFD(handle, NULL);
	}
	select_timeout.tv_sec = timeout/1000;
	select_timeout.tv_usec = (timeout % 1000) * 1000;
	FD_ZERO(&select_set);
	FD_SET(socket, &select_set);
	if(!writeable)
		return select(socket+1, &select_set, NULL, NULL, &select_timeout);
	else
		return select(socket+1, NULL, &select_set, NULL, &select_timeout);
}

int KeyManagerFlow::inReadData(struct com_ConnectHandle *handle,char* recvData,int* length)
{
	ssize_t ret;
	enum com_ErrorCodes com_errno;
	char buffer[100];
	unsigned int i, j;
	memset(buffer,0,sizeof(buffer));
	j=strlen(gstStringRd);


	while(1)
	{
		//showSuccessMessage("Wait for Data");
		if(waitForData(handle, 0, 20000) <= 0)
		{
			//If no data, get out.
			return -1;
		};

		ret = com_Receive(handle, buffer, sizeof(buffer), &com_errno);
		if(ret == 0)
		{
			LOGF_TRACE("Connection has closed");
			return -1;
		}

		if(ret == -1)
		{
			LOGF_TRACE("Problem reading data: %d, %s", com_errno, com_GetErrorString(com_errno));
			return -1;
		}
		/*Print received data*/
		if(j==48)
			return -2;
		if(ret>0)
		{
			*length=(size_t)ret;
			//memcpy(recvData,buffer,32);
			for(i=0;i<(size_t)ret;i++)
			{
				if(j==48)
					return -2;
				LOGF_TRACE("%hhd ", buffer[i]);
				if(j>=MAX_STRING_SIZE)
				{
					j=0;
					memset(gstStringRd, 0x00, MAX_STRING_SIZE+1);
				}
				gstStringRd[j]=buffer[i];
			//	uiDisplay(1, uiPrint("<b><i>Rx: </i></b><br><span style='color:red'>%s",gstStringRd));
				recvData[j]=buffer[i];
				j++;
			}
			//return ret;
		}
	}
	return 0;
}

int KeyManagerFlow::inCOMFatalError(com_ErrorCodes com_errno)
{
	//uiDisplay(uiPrint("Fatal error! - com_Init failed with com_errno [%d], %s", com_errno, com_GetErrorString(com_errno))); //sleep(2);
	LOGF_TRACE("com_Init failed with com_errno [%d], %s", com_errno, com_GetErrorString(com_errno));
	LOGF_ALERT("Exit program!");
	//LOGAPI_DEINIT();
	return -1;
}
//Callback function to inform the status of the connection process.
void connection_callback (enum com_ConnectionEvent event, enum com_ConnectionType type, const void *data, void *priv, enum com_ErrorCodes com_errno)
{
	(void) event;
	(void) priv;

	int inStatus;

	switch(event)
	{
		case COM_EVENT_CONNECTION_ESTABLISHED:
			LOGF_TRACE("Connection established!");
			inStatus = CONNECTED;
			break;
		case COM_EVENT_CONNECTION_NEXT:
			LOGF_TRACE("Trying new connection");
			inStatus = CONNECTING;
			break;
		case COM_EVENT_CONNECTION_FAILED:
			LOGF_TRACE("Connection failed %d: %s", com_errno, com_GetErrorString(com_errno));
			inStatus = NOT_CONNECTED;
			break;
		case COM_EVENT_PROFILE_FAILED:
			LOGF_TRACE("Entire profile failed %d: %s", com_errno, com_GetErrorString(com_errno));
			inStatus = NOT_CONNECTED;
			break;
		default:
			LOGF_TRACE("COM EVENT %d - errno %d, %s", event, com_errno, com_GetErrorString(com_errno));
			inStatus = NOT_CONNECTED;
			break;

	}

	if(priv != NULL)
	{
		//If priv parameter is not NULL, it means that the cb function was called from
		//com_ConnectAsync, so priv is updated with the status of the connection
		*((int *)priv)=inStatus;
	}
}
int KeyManagerFlow::inSetInterface(IntData *pIntData)
{


  const char *stPath = "./flash";


  switch (pIntData->inInt)
  {
    case COM_SERIAL_1:
      LOGF_TRACE("Interface: Serial - COM1");
      strcpy(pIntData->stIntName, "COM1");
      strcpy(pIntData->netProfileFile, "");
      sprintf(pIntData->tcpProfileFile, "%s/raw_serialC1.xml", stPath);
      strcpy(pIntData->sslProfileFile, "");
      break;
    case COM_LAN_1:
        LOGF_TRACE("Interface: Ethernet - LAN1");
        strcpy(pIntData->stIntName, "COM1");
        strcpy(pIntData->netProfileFile, "");
        sprintf(pIntData->tcpProfileFile, "%s/COM_PROFILE.xml", stPath);
        strcpy(pIntData->sslProfileFile, "");
    	break;
    default:
      LOGF_TRACE("Interface: NOT DEFINED");
      strcpy(pIntData->stIntName, "NOT DEFINED");
      strcpy(pIntData->netProfileFile, "");
      strcpy(pIntData->tcpProfileFile, "");
      strcpy(pIntData->sslProfileFile, "");
      return -1;
  }
  return 0;
}


KeyManagerFlow::KeyManagerFlow()  : BaseFlow() {
	params.type = common::KEY_MANAGER;
	params.name = "Key Manager";
}

KeyManagerFlow::~KeyManagerFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn KeyManagerFlow::execute() {
	showProgress();

	char recvBuffer[100];
	com_ErrorCodes com_errno;

	int retVal =-1,features = -2;
	retVal = com_GetDevicePropertyInt(COM_PROP_SUPPORTED_FEATURES_1 ,&features,&com_errno);
	if(retVal <0 ){
		DBGF_TRACE("Failed to get Terminal Features");
		return FLOW_RET_OK;
	}
	if( features & COM_FEATURE1_SERIAL_1 ){
		DBGF_TRACE("Terminal does support COM1");

		com_ConnectHandle *handle;
		IntData stIntData;
		stIntData.inInt=COM_LAN_1;//COM_SERIAL_1;
		inSetInterface(&stIntData);

		//generic::AlertMessageViewController::displayNotification("COM1 PATH", stIntData.tcpProfileFile);

		int rc = 0;
//		while(com_Init(&com_errno)) //Initialize ADKCOM
//		{
//			if(com_errno==6) //comdaemon not active yet. Retry after a few seconds
//			{
//				if(rc <= 4)
//				{
//					rc++;
//					//sleep(10);
//					//generic::AlertMessageViewController::displayError("COM1","com_Init failed with com_errno " + std::to_string(com_errno) +" , " +com_GetErrorString(com_errno));
//					//LOGF_TRACE("com_Init failed with com_errno [%d], %s", com_errno, com_GetErrorString(com_errno));
//				}
//				else
//				{
//					//Could not initialize comdaemon. Finish the program
//					generic::AlertMessageViewController::displayError("COM Init","com_Init failed with com_errno " + std::to_string(com_errno) +" , " +com_GetErrorString(com_errno));
//					inCOMFatalError(com_errno);
//					return FLOW_RET_OK;
//				}
//			}
//			else if(com_errno==3){
//				//LOGF_TRACE("com_Init Allready init com_errno [%d], %s", com_errno, com_GetErrorString(com_errno));
//				//generic::AlertMessageViewController::displayNotification("COM1", "COM1 Already init");
//				break;
//			}
//			else
//			{
//				//An error occurred. Finish the program
//				//return (inCOMFatalError(com_errno));
//				inCOMFatalError(com_errno);
//				generic::AlertMessageViewController::displayError("COM Init Failed","com_Init failed with com_errno " + std::to_string(com_errno) +" , " +com_GetErrorString(com_errno));
//				return FLOW_RET_OK;
//			}
//		}
		//showSuccessMessage("init Done");
		int inConnStatus=CONNECTING;
		bool isAsync = false;

		if(!isAsync)
			handle = com_Connect(stIntData.tcpProfileFile, connection_callback, NULL, 90000, &com_errno);
		else{
			handle = com_ConnectAsync(stIntData.tcpProfileFile, connection_callback, &inConnStatus, &com_errno);

			com_WaitStatus waitstatus=com_ConnectWait(handle, 3 * 60000, &com_errno) ;
		}
		if(!handle)
		{
			//uiDisplay(uiPrint("Cannot connect - %s", com_GetErrorString(com_errno))); //sleep(2);
			generic::AlertMessageViewController::displayError("COM Connect ","com_Connect failed with com_errno " + std::to_string(com_errno) +" , " +com_GetErrorString(com_errno));
			//LOGF_TRACE("com_Connect failed with com_errno [%d], %s", com_errno, com_GetErrorString(com_errno));
			return FLOW_RET_OK;
		}
		else
		{
			//showSuccessMessage("Connected");
			bool fFinish=0;

			if(isAsync) //If async connection, we need to validate when the connection is done.
			{
				while(inConnStatus == CONNECTING)
				{
					LOGF_TRACE("Still waiting to connect...");
				}

				if (inConnStatus == NOT_CONNECTED)
				{
					//uiDisplay(uiPrint("Cannot connect - %s", com_GetErrorString(com_errno))); //sleep(2);
					LOGF_TRACE("com_Connect failed with com_errno [%d], %s", com_errno, com_GetErrorString(com_errno));
					return FLOW_RET_OK;
				}
			}
			memset(recvBuffer,0,sizeof(recvBuffer));
			{
				memset(gstStringRd, 0x00, MAX_STRING_SIZE+1);
				memset(gstStringTx, 0x00, MAX_STRING_SIZE+1);
				//uiDisplay(0, uiPrint("<b><i>Tx: </i></b><br><span style='color:blue'>"));
				//uiDisplay(1, uiPrint("<b><i>Rx: </i></b><br><span style='color:red'>"));
				//html_value["Tx"]="";

				LOGF_TRACE("Connection opened - handler %d", (int) handle);

				//This demo reads and writes data alternatively, until cancel key is pressed or "quit" is received as part of the data.
				while(!fFinish)
				{
					if(inReadData(handle,recvBuffer,&ReceivedLen)<0)
						fFinish=1;
				}
			}
			if(com_ConnectClose(handle, &com_errno) == 0)
			{
				LOGF_TRACE("Connection closed - handler %d", (int) handle);
			}
			else
			{
				//uiDisplay(uiPrint("Error closing connection - %s", com_GetErrorString(com_errno))); //sleep(2);
				LOGF_TRACE("com_ConnectClose failed with com_errno [%d], %s", com_errno, com_GetErrorString(com_errno));
			}
		}
		if(strlen(recvBuffer)>0){
			DBGF_TRACE("buufer %s" ,recvBuffer);

			DBGF_TRACE("Strlen %d bufferlen %d" ,strlen(recvBuffer),ReceivedLen);

			bool ret = false;
			//ret = AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_KEYS_CONFIG_ZONE_KEY), std::string(recvBuffer));//use KEYS_CONFIG //AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_ACQUIRER_ZONE_KEY), std::string(recvBuffer));

			ConfigINI lZfile("ZK.ini",true);
			ret =lZfile.set("ZK", std::string(recvBuffer));
			if(ret)
			{
				showSuccessMessage("Key Injected Successfully");
				PrepareDUKPTkey prepare(ReceivedLen);
				ret=prepare.execute();
				if(ret==SUCCESS)
				showSuccessMessage("DUKPUT Set Successfully");
				else
					showError("Failed To Set DUKPUT");

			}
			else
				showError("Failed to Inject Key");
		}
		else
			showError("No Data");

	}else {
		generic::AlertMessageViewController::displayError("COM1","Terminal Doesn't Support COM1");
		DBGF_TRACE("Terminal doesn't support COM1");
		return FLOW_RET_OK;
	}

	return FLOW_RET_OK;
}

} /* namespace RefPayApp */
