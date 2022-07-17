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

	mCom1handle = com_Connect(SERIAL_NETWORK, NULL, NULL, 90000, &com_errno);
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
}
