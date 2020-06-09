//  Protocol.h
//  VrX
//
//  Created by Sandeep Kakkar on 5/12/14.
//
//
#ifndef _PROTOCOL_H_
#define _PROTOCOL_H_


#include <string>
#include "Framework\Core\Shared\AppException.h"
#include <com/libcom.h>
#include "ProtocolError.h"
#include "Framework\Core\Shared\GenericDataContainer.h"


#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif


using namespace std;

namespace _protocol
{

#define TAG_PRT_SSL_ENABLED 					"\x10\x01"

/**
 * @brief This class abstracts out connection setup and message exchange with host.
 */
class Protocol
{
  public:
    static Protocol* GetInstance();
	static void  DestroyProtocol();
	
    /**
	* @brief Host Connect
	*
	* @param[in] AcquirerID   Acquirer id to select host for connection
	*/
    int HostInit(void);
    int HostConnect(std::string /*[in]*/ConnectionProfile);
    int HostConnectAsync(std::string /*[in]*/ConnectionProfile);
    int HostConnectWait();
    virtual int HostDisconnect(std::string /*[in]*/AcquirerID);

    /**
	* @brief Post message
	*
	* @param[in,out] Message   Buffer with host request message data
	*/
    virtual int PostMessage(char */*[in]*/InMessage, int InMessageLen, char */*[out]*/OutMessage, int &OutMessageLen, int Timeout);

    void GetSSLStatus(bool &value);
    void SetSSLStatus(bool value);
    int MapLibComError(com_ErrorCodes);
    /* static getters/setters for recording statistics */
public:
    static std::string GetHostResponseTime();
    static std::string GetHostConnectTime();
    static void SetHostResponseTime(std::string& strHhostResponseTime);

    int GetSocketID();
    int GetIP();

private:
    std::string prvConnectionProfil;
    static Protocol* ptrProtocolInstance;
    struct com_ConnectHandle* Handle ;
    int SocketID;
    transaction::GenericDataContainer *m_ProtocolDataContainer;
    Protocol()
    {
        Handle = NULL;
        SocketID = -1;
        m_ProtocolDataContainer = new transaction::GenericDataContainer;
    }
    Protocol(Protocol const &Obj){};
    void InitProtocolComErrorMap();

    Protocol * operator=(Protocol const &Obj){return ptrProtocolInstance;};

    // de-allocating memory as req
    // returns: none 
    ~Protocol()
    {
        com_ErrorCodes errorCode = COM_ERR_NONE;
        if(Handle != NULL)
        {
            //Muni_R1 - Needs Error Handling
            com_ConnectClose(Handle, &errorCode);
            Handle = NULL;
        }
        if(m_ProtocolDataContainer)
        {
            delete m_ProtocolDataContainer;
            m_ProtocolDataContainer = NULL;
        }
/*        if(ptrProtocolInstance)
        {
            delete ptrProtocolInstance;
            ptrProtocolInstance = NULL;
        }*/
    }

    /* statistics data */
private:
    static std::string m_sHostResponseTime;
    static std::string m_sHostConnectTime;
    map<int,int> ProtocolComErrorMap;


};



} /* namespace protocol */

#endif /* _PROTOCOL_H_ */
