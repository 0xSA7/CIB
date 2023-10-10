/*
 * SerialComm.h
 *
 *  Created on: 2 Mar 2020
 *      Author: Eid
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_NETWORK_SERIALCOMM_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_NETWORK_SERIALCOMM_H_

#include <com/libcom.h>
#include<string>
namespace netutils
{


class SerialComm
{
private:
	SerialComm();
	std::string _ack;
public:
	static SerialComm* GetInstance();

	int Connect();
	int Receive(char* RecvBuffer,int RecvSize);
	int Send(char* SendBuffer,int SendSize);
	int Close();
	bool isConnected();
	short TrySendNAKResponse();
	short TrySendACKResponse();
	short SendOKResponse(char* res, int length);
	short SendOKResponse();
	short SendErrorResponse();
	short SendReqIDResponse();
	short SendMessage(std::string message,bool isSettlement = false);

	//Carrefour

	std::string ReceiveCarrefour();
	std::string ReceiveResponseCarrefour();
	int SendResponseCarrefour(std::string message);
	int SendCarrefour(std::string message);
	int SendACK();
	std::string getACK();
	void setACK(std::string ack);
	/////////////////
protected:
    ~SerialComm();
private:
    void  EncryptDecryptXOR(char * buff , int bSize);
	static SerialComm* obj;
	com_ConnectHandle *mCom1handle;
};

}//namespace


#endif /* SRC_FRAMEWORK_APPCOMPONENTS_NETWORK_SERIALCOMM_H_ */
