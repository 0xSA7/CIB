/*
 * SerialComm.h
 *
 *  Created on: 2 Mar 2020
 *      Author: Eid
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_NETWORK_SERIALCOMM_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_NETWORK_SERIALCOMM_H_

#include <com/libcom.h>

namespace netutils
{


class SerilaComm
{
private:
	SerilaComm();
public:
	static SerilaComm* GetInstance();

	int Connect();
	int Receive(char* RecvBuffer,int RecvSize,int isEncrypted);
	int Send(char* SendBuffer,int SendSize,int isEncrypted);
	int Close();
	bool isConnected();
	short TrySendNAKResponse();
	short TrySendACKResponse();
	short SendOKResponse(char* res, int length);
	short SendErrorResponse();
	short SendReqIDResponse();
protected:
    ~SerilaComm();
private:
    void  EncryptDecryptXOR(char * buff , int bSize);
	static SerilaComm* obj;
	com_ConnectHandle *mCom1handle;
};

}//namespace


#endif /* SRC_FRAMEWORK_APPCOMPONENTS_NETWORK_SERIALCOMM_H_ */
