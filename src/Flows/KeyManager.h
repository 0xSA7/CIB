

#ifndef KEYMANAGER_H
#define KEYMANAGER_H
#include "BaseFlow.h"
#include <string.h>
#include <errno.h>

#include <html/gui.h>	// ADK DirectGUI
#include <log/liblog.h> // ADK logging
#include <com/libcom.h> // ADK Communication

   #include <arpa/inet.h>
   #include <linux/input.h>
namespace RefPayApp {

#define FILENAMESIZE 40

struct IntData
{
  int inInt;
  char stIntName[20];
  char netProfileFile[FILENAMESIZE];
  char tcpProfileFile[FILENAMESIZE];
  char sslProfileFile[FILENAMESIZE];
};
/*
 *
 */
class KeyManagerFlow : public BaseFlow {
public:
	KeyManagerFlow();
	int inSetInterface(IntData *pIntData);
	int inReadData(struct com_ConnectHandle *handle,char* recvData,int *length);
	int inCOMFatalError(com_ErrorCodes com_errno);

    virtual ~KeyManagerFlow();

    virtual FlowReturn execute();

private:
    char gstStringRd[100+1];
    char gstStringTx[100+1];
	bool confirmTxn();
	int ReceivedLen;
};

} /* namespace RefPayApp */
#endif /* KEYMANAGERFLOW_H */
