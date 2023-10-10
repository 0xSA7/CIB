/*
 * SerialComm.cpp
 *
 *  Created on: 2 Mar 2020
 *      Author: Eid
 */


#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <log/liblog.h>
#include "SerialComm.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework/AppComponents/MessagePacker/controlchars.h"
#include "Framework/Core/Utilities/util.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework/AppComponents/Config/keys_config.h"

#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
const char* const SERIAL_NETWORK = "./flash/net_serialCom1.xml";
const char* const SERIAL_NETWORK_2 = "./flash/net_serialCom2.xml";

namespace netutils
{

SerialComm* SerialComm::obj;


SerialComm* SerialComm::GetInstance()
{
	if (obj == NULL)
	{
		obj = new SerialComm;
	}
	return obj;
}

SerialComm::SerialComm():mCom1handle(0)
{

}

SerialComm::~SerialComm()
{

}


int SerialComm::Connect()
{
	enum com_ErrorCodes com_errno;
	int liComHandle = -1;

	if(mCom1handle != NULL)
	{
		com_ConnectClose(mCom1handle, &com_errno);
	}


	std::string isEncrypted = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncrypted);
	if(isEncrypted == "2"){
		mCom1handle = com_Connect(SERIAL_NETWORK_2, NULL, NULL, 90000, &com_errno);
	}else{
		mCom1handle = com_Connect(SERIAL_NETWORK, NULL, NULL, 90000, &com_errno);
	}


	if(com_errno == COM_ERR_NONE)
	{
		liComHandle = com_ConnectGetFD(mCom1handle, NULL);
		LOGF_TRACE("Com1 handle: %d", liComHandle);
		if(liComHandle != -1)
		{
			BaseEvents* pEvents = BaseEvents::getInstance();
			pEvents->setCom1Handle((long)liComHandle);
		}
	}


	return com_errno;
}


int SerialComm::Send(char* SendBuffer,int SendSize)
{
	if(mCom1handle == NULL)
		return -1;

	std::string isEncrypted = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncrypted);


//--EMAD--070722-- increase buffer size
	char tmp[20000];
	memset(tmp,0,sizeof(tmp));
	memcpy(tmp,SendBuffer,SendSize);
	LOGF_TRACE("SerialComm::Send: [%d] [%s]", SendSize, tmp);

	if(isEncrypted == "1")
	{
		EncryptDecryptXOR(SendBuffer, SendSize);
		LOGF_TRACE("SerialComm::Send: [%d] [%s]", SendSize, SendBuffer);
	}
	enum com_ErrorCodes errorCode;

	DBGF_TRACE("com_Send... handle %x", mCom1handle);
	int retval = com_Send(mCom1handle,  SendBuffer, SendSize , &errorCode);
	DBGF_TRACE("com_Send returned %d %d", retval, errorCode);
	if(retval < 0)
	{
		DBGF_ERROR("Send Error: %d ErrorCode:%d\n", retval,errorCode);
		return -1;
	}


	return retval;
}
int SerialComm::Receive(char* RecvBuffer,int RecvSize)
{

	if(mCom1handle == NULL)
			return -1;

	enum com_ErrorCodes errorCode;

	DBGF_TRACE("com_Receive... handle %x", mCom1handle);
	int retval = com_Receive(mCom1handle, RecvBuffer, RecvSize-1, &errorCode);
	DBGF_TRACE("com_Receive returned %d %d", retval, errorCode);

	if ((errorCode != COM_ERR_NONE)||(retval ==0))
	{
		DBGF_ERROR("Receiving data failed. retval %d err %d", retval, errorCode);
		return -1;
	}

	std::string isEncrypted = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncrypted);

	LOGF_TRACE("SerialComm::Receive: [%d] [%s]", retval, RecvBuffer);

	if(isEncrypted == "1")
		EncryptDecryptXOR(RecvBuffer,retval);



	return retval;
}

int SerialComm::Close()
{
	com_ErrorCodes errorCode = COM_ERR_NONE;
	if(mCom1handle != NULL)
	{
		if (com_ConnectClose(mCom1handle, &errorCode) != 0)
		{
			DBGF_TRACE("com_Connect Error: %d", errorCode);
			return -1;
		}
	}

	mCom1handle = NULL;

	return errorCode;
}

bool SerialComm::isConnected()
{
   if(!mCom1handle)
	   return false;

	enum com_ErrorCodes com_errno;
	int fd = -1;

	fd = com_ConnectGetFD(mCom1handle, &com_errno);
	if(fd == -1 || com_errno!= COM_ERR_NONE)
		return false;

	int ret = fcntl(fd, F_GETFL);

	return (ret != -1);
}

void  SerialComm::EncryptDecryptXOR(char * buff , int bSize)
 {
		int BLOCK_SIZE = 3;
		char* key = "Yamany" ;
		for(int i = 0, y = 0; i <= bSize; )
		{
			for(int o = 0; o <= BLOCK_SIZE; o++) {
			if(buff[i] != 0)
			{
				buff[i] ^= key[y]; }
				i++;
			}
			y++;
			if(key[y] == 0)
			{
				y = 0;
			}
		}

 }


short SerialComm::TrySendNAKResponse()
{
	short retval;
	char tbuff = NAK;

	retval = this->Send(&tbuff,1);

	return retval;
}

short SerialComm::TrySendACKResponse()
{
	short retval;
	char tbuff = ACK;

	retval = this->Send(&tbuff,1);

	return retval;
}

short SerialComm::SendOKResponse(char* res, int length)
{

	 int retval = this->Send(res,length);

	 return retval;
}

short SerialComm::SendOKResponse()
{
	 char a_buff[100];
	 memset(a_buff,0,sizeof(a_buff));

	 sprintf(a_buff,"%c%dOK,,,,,,,,,SUCCESS.,%c",STX,0,ETX);


	 int retval = this->Send(a_buff,strlen(a_buff));

	 return retval;
}
short SerialComm::SendReqIDResponse()
{
	 char a_buff[100];
	 memset(a_buff,0,sizeof(a_buff));

	 a_buff[0] = STX;
	 a_buff[1] = 0;

	 sprintf(a_buff,"%c%dVeriFone,CIB%c",STX,0,ETX);

	 int retval = this->Send(a_buff,strlen(a_buff));

	 return retval;
}
short SerialComm::SendErrorResponse()
 {
	 char a_buff[100];
	 memset(a_buff,0,sizeof(a_buff));

	 a_buff[0] = STX;
	 a_buff[1] = 0;
	 sprintf(a_buff,"%c%d-1,,,,,,,,,POS Terminal Error.,%c",STX,0,ETX);

	 int retval = this->Send(a_buff,strlen(a_buff));

	 return retval;

 }

short SerialComm::SendMessage(std::string msg,bool isSettlement){
//--EMAD--070722-- increase buffer size
	char message[20000];
	memset(message,0,sizeof(message));
	if(isSettlement){
		sprintf(message,"%c,Settlement,%s,%c",STX,msg.c_str(),ETX);
	}else{
		sprintf(message,"%c,Message,%s,%c",STX,msg.c_str(),ETX);
	}


	int retval = this->Send(message,strlen(message));


	return retval;
}




///////////////////////////////////////////////
std::string SerialComm::ReceiveCarrefour()
{

	if(mCom1handle == NULL)
			return "";

	enum com_ErrorCodes errorCode;

	DBGF_TRACE("com_Receive... handle %x", mCom1handle);


	/*char RecvBuffer[1024];
	memset(RecvBuffer, 0, sizeof(RecvBuffer));

	int retval = com_Receive(mCom1handle, RecvBuffer, sizeof(RecvBuffer), &errorCode);
	DBGF_TRACE("com_Receive returned %d %d", retval, errorCode);

	if ((errorCode != COM_ERR_NONE)||(retval ==0))
	{
		DBGF_ERROR("[Receiving data failed. retval %d err %d]", retval, errorCode);
		return "";
	}

	utility::util::RemoveEscChars((unsigned char*)RecvBuffer,&retval);

	std::string message = utility::util::getHexMessage((unsigned char*)RecvBuffer,retval);
	DBGF_TRACE("CarrefourLog [SerialComm::Receive: [%d][%s]]", (message.size()/2),message.c_str());
	return message;*/
	
	char fullMessage[1024];
	memset(fullMessage, 0, sizeof(fullMessage));
	int len =0;
	char RecvBuffer[1024];
	int retval =0;
	while(true){
		DBGF_TRACE("CarrefourLog com_Receive");
		platform::PlatformDependencyOwner::getStub().sleep(1000);
		memset(RecvBuffer, 0, sizeof(RecvBuffer));
		retval = com_Receive(mCom1handle, RecvBuffer, sizeof(RecvBuffer), &errorCode);
		DBGF_TRACE("CarrefourLog com_Receive returned %d %d", retval, errorCode);

		if(retval>0){
			strncat(fullMessage,RecvBuffer,retval);
			len+=retval;
		}else{
			if(len >1 && fullMessage[len-1] !=0x03){
				DBGF_TRACE("CarrefourLog still waiting for 03");
				continue;
			}
			break;
		}
	}


	//platform::PlatformDependencyOwner::getStub().sleep(1000);
	//len = com_Receive(mCom1handle, fullMessage, sizeof(fullMessage), &errorCode);
	DBGF_TRACE("CarrefourLog com_Receive returnedd %d %d", len, errorCode);

	if(len ==0){
	if ((errorCode != COM_ERR_NONE)||(retval ==0))
		{
			DBGF_ERROR("CarrefourLog [Receiving data failed. retval %d err %d]", retval, errorCode);
			return "";
		}
	}

	utility::util::RemoveEscChars((unsigned char*)fullMessage,&len);

	std::string message = utility::util::getHexMessage((unsigned char*)fullMessage,len);
	DBGF_TRACE("CarrefourLog [SerialComm::Receive: [%d][%s]]", (message.size()/2),message.c_str());
	return message;
}

int SerialComm::SendCarrefour(std::string message)
{
	if(mCom1handle == NULL)
		return -1;

	unsigned char response[1024];
	memset(response, 0, sizeof(response));


	DBGF_TRACE("CarrefourLog [SerialComm::Send: [%d][%s]]", (message.size()/2),message.c_str());
	int len = utility::util::getResponseMessage(message, response);


	LOGF_TRACE("CarrefourLog::Send: [%d] [%s]", len, response);
	utility::util::AddEscChars(response, &len);
	//LOGF_TRACE("CarrefourLog::Send After EscChars: [%d] [%s]", len, response);


	enum com_ErrorCodes errorCode;

	DBGF_TRACE("com_Send... handle %x", mCom1handle);
	int retval = com_Send(mCom1handle,  response, len , &errorCode);
	DBGF_TRACE("com_Send returned %d %d", retval, errorCode);
	if(retval < 0)
	{
		DBGF_ERROR("Send Error: %d ErrorCode:%d\n", retval,errorCode);
		return -1;
	}


	return retval;
}

int SerialComm::SendResponseCarrefour(std::string message)
{
	if(mCom1handle == NULL)
		return -1;

	unsigned char response[1024];
	memset(response, 0, sizeof(response));


	DBGF_TRACE("CarrefourLog [SerialComm::Send: [%d][%s]]", (message.size()/2),message.c_str());
	int len = utility::util::getResponseMessage(message, response);


	LOGF_TRACE("CarrefourLog::Send: [%d] [%s]", len, response);
	utility::util::AddEscChars(response, &len);
	//LOGF_TRACE("CarrefourLog::Send After EscChars: [%d] [%s]", len, response);


	enum com_ErrorCodes errorCode;

	DBGF_TRACE("com_Send... handle %x", mCom1handle);
	int retval = com_Send(mCom1handle,  response, len , &errorCode);
	DBGF_TRACE("com_Send returned %d %d", retval, errorCode);
	if(retval < 0)
	{
		DBGF_ERROR("Send Error: %d ErrorCode:%d\n", retval,errorCode);
		return -1;
	}


	DBGF_TRACE("CarrefourLog Wait For ACK");
	std::string recACK = ReceiveCarrefour();
	if(recACK == "05" || recACK == "06"){
		DBGF_TRACE("CarrefourLog Recived ACK");
		setACK(recACK);
	}

	DBGF_TRACE("CarrefourLog Finished Send Response");
	return retval;
}

std::string SerialComm::ReceiveResponseCarrefour()
{

	if(mCom1handle == NULL)
			return "";

	enum com_ErrorCodes errorCode;

	DBGF_TRACE("com_Receive... handle %x", mCom1handle);

	char fullMessage[1024];
	memset(fullMessage, 0, sizeof(fullMessage));
	int len =0;
	char RecvBuffer[1024];
	int retval =0;
	while(true){
		DBGF_TRACE("CarrefourLog com_Receive");
		memset(RecvBuffer, 0, sizeof(RecvBuffer));
		retval = com_Receive(mCom1handle, RecvBuffer, sizeof(RecvBuffer), &errorCode);
		DBGF_TRACE("CarrefourLog com_Receive returned %d %d", retval, errorCode);

		if(retval>0){
			strncat(fullMessage,RecvBuffer,retval);
			len+=retval;
		}else{
			if(len ==1){
				if(fullMessage[len-1]==0x05 || fullMessage[len-1]==0x06){
					DBGF_TRACE("CarrefourLog Receive ACK exit");
					break;
				}
			}else if(len >2){
				if(fullMessage[len-1]==0x03 && fullMessage[len-2]!=0x07 ){
					DBGF_TRACE("CarrefourLog Receive ETX exit");
					break;
				}
			}
		}
	}


	//platform::PlatformDependencyOwner::getStub().sleep(1000);
	//len = com_Receive(mCom1handle, fullMessage, sizeof(fullMessage), &errorCode);
	DBGF_TRACE("CarrefourLog com_Receive returnedd %d %d", len, errorCode);

	if(len ==0){
	if ((errorCode != COM_ERR_NONE)||(retval ==0))
		{
			DBGF_ERROR("CarrefourLog [Receiving data failed. retval %d err %d]", retval, errorCode);
			return "";
		}
	}


	std::string orgMessage = utility::util::getHexMessage((unsigned char*)fullMessage,len);
	DBGF_TRACE("CarrefourLog [orgMessage::Receive: [%d][%s]]", (orgMessage.size()/2),orgMessage.c_str());
//	std::ofstream wf("./flash/file.txt",std::ios::out | std::ios::binary);
//	wf.write (RecvBuffer, retval);
//	wf.close();
	//generic::AlertMessageViewController::displayNotification("", std::string(RecvBuffer));

	utility::util::RemoveEscChars((unsigned char*)fullMessage,&len);
//	std::ofstream wf2("./flash/file2.txt",std::ios::out | std::ios::binary);
//	wf2.write (RecvBuffer, retval);
//	wf2.close();
	std::string message = utility::util::getHexMessage((unsigned char*)fullMessage,len);
//    std::ofstream wf3("./flash/file3.txt");
//    if(wf3.is_open()){
//    	wf3 << message;
//    	wf3.close();
//    }
	DBGF_TRACE("CarrefourLog [SerialComm::Receive: [%d][%s]]", (message.size()/2),message.c_str());
	if(message.size()>=2){
		if(message.substr(0, 2) == "06" || message.substr(0, 2) =="05"){
				setACK( message.substr(0, 2));
		}
	}

	if(message.size() >2)
		SendCarrefour(getACK());
	return message;
}


int SerialComm::SendACK(){
	return SendCarrefour(getACK());
}
void SerialComm::setACK(std::string ack){
	_ack = ack;
}

std::string SerialComm::getACK(){

	DBGF_TRACE("CarrefourLog Current ACK is %s:", _ack.c_str());

	if(_ack == "06")
		return "05";
	else
		return "06";
}

}
