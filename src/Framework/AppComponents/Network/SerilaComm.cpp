/*
 * SerilaComm.cpp
 *
 *  Created on: 2 Mar 2020
 *      Author: Eid
 */


#include <string.h>
#include <stdio.h>
#include <log/liblog.h>
#include "SerialComm.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework/AppComponents/MessagePacker/controlchars.h"

namespace netutils
{


SerilaComm* SerilaComm::obj;


SerilaComm* SerilaComm::GetInstance()
{
	if (obj == NULL)
	{
		obj = new SerilaComm;
	}

	return obj;
}

SerilaComm::SerilaComm():mCom1handle(0)
{

}

SerilaComm::~SerilaComm()
{

}


int SerilaComm::Connect()
{
	enum com_ErrorCodes com_errno;
	int liComHandle = -1;


	mCom1handle = com_Connect("./flash/net_serialCom1.xml", NULL, NULL, 90000, &com_errno);
	if(com_errno == COM_ERR_NONE)
	{
		liComHandle = com_ConnectGetFD(mCom1handle, NULL);
		LOGF_TRACE("Com1 handle: %d", liComHandle);

		BaseEvents* pEvents = BaseEvents::getInstance();
		pEvents->setCom1Handle((long)liComHandle);
	}


	return com_errno;
}


int SerilaComm::Send(char* SendBuffer,int SendSize,int isEncrypted)
{
	if(mCom1handle == NULL)
		return -1;

	if(isEncrypted == 1)
			EncryptDecryptXOR(SendBuffer,SendSize);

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
int SerilaComm::Receive(char* RecvBuffer,int RecvSize,int isEncrypted)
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

	if(isEncrypted == 1)
			EncryptDecryptXOR(RecvBuffer,retval);

	return retval;
}

int SerilaComm::Close()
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

	return 0;
}
bool SerilaComm::isConnected()
{

    return 1;
}

void  SerilaComm::EncryptDecryptXOR(char * buff , int bSize)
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


short SerilaComm::TrySendNAKResponse()
{
	short retval;
	char tbuff = NAK;

	retval = this->Send(&tbuff,1,0);

	return retval;
}

short SerilaComm::TrySendACKResponse()
{
	short retval;
	char tbuff = ACK;

	retval = this->Send(&tbuff,1,0);

	return retval;
}

short SerilaComm::SendOKResponse(char* res, int length)
{
	 //char a_buff[100];
	 //memset(a_buff,0,sizeof(a_buff));

	 //a_buff[0] = STX;
	 //a_buff[1] = 0;
	 //sprintf(a_buff,"%c%dOK,,,,,,,,,SUCCESS.,%c",STX,0,ETX);

//
//	 //	Resp Code
//	 strcat(a_buff, "OK");
//	 strcat(a_buff, ",");
//
//	 //	TID
//	 strcat(a_buff, ",");
//
//	 //	Txn Src
//	 strcat(a_buff, ",");
//
//	 //	Card Data
//	 strcat(a_buff, ",");
//
//	 //	Card Holder Name
//	 strcat(a_buff, ",");
//
//	 //	Card Type Name
//	 strcat(a_buff, ",");
//
//	 // MID
//	 strcat(a_buff, ",");
//
//	 //	Auth Code
//	 strcat(a_buff, ",");
//
//	 //	Card Holder Verified
//	 strcat(a_buff, ",");
//
//	 //	Text Msg
//	 strcat(a_buff, "SUCCESS.");
//	 strcat(a_buff, ",");
//
//	 //	ReceiptNo
//	 strcat(a_buff, "");
//
//	 char tmpBuf
//	 sprintf(tmpBuf, "%c", CC_ETX);
//	 strcat(a_buff, tmpBuf);

	 int retval = this->Send(res,length,0);

	 return retval;
}

short SerilaComm::SendReqIDResponse()
{
	 char a_buff[100];
	 memset(a_buff,0,sizeof(a_buff));

	 a_buff[0] = STX;
	 a_buff[1] = 0;

	 sprintf(a_buff,"%c%dVeriFone,MISR%c",STX,0,ETX);


	 int retval = this->Send(a_buff,strlen(a_buff),0);

	 return retval;
}
short SerilaComm::SendErrorResponse()
 {

	 char a_buff[100];
	 memset(a_buff,0,sizeof(a_buff));

	 a_buff[0] = STX;
	 a_buff[1] = 0;
	 sprintf(a_buff,"%c%d-1,,,,,,,,,POS Terminal Error.,%c",STX,0,ETX);

	 int retval = this->Send(a_buff,strlen(a_buff),0);

	 return retval;


//	 switch(CahierErrorID)
//	{
//		case 1:	//	card no
//			{
//				strcat(a_buff, "Invalid Card Number");
//				strcat(a_buff, ",");
//				break;
//			}
//		case 2:	//	expdate
//			{
//				strcat(a_buff, "Expiary Date Error");
//				strcat(a_buff, ",");
//				break;
//			}
//		default:
//			 //	Text Msg
//			strcat(a_buff, "POS Terminal Error.");
//			strcat(a_buff, ",");
//	 }

 }

}
