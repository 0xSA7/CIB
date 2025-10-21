/*
 * JSONMessagePacker.h
 *
 *  Created on: Jul 1, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_JSONMESSAGEPACKER_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_JSONMESSAGEPACKER_H_


#include <iostream>
#include <stdint.h>
#include "Portal_Fields.h"
#include "QR_Fields.h"
#include "RM_Fields.h"
#include "MPGS_Fields.h"
#include "IPN_Fields.h"
#include "IMessagePacker.h"
#include "Framework\Core\Shared\GenericDataContainer.h"


////////////////////
#include <sysinfo/sysinfo.h>

#include <com/libcom.h>
#include <html/gui.h>

///////////////////
#define k_JSON_SUCCESS					0x00000000
#define	k_JSON_ERR_PACK					0x00080001
#define	k_JSON_ERR_UNPACK				0x00080002
#define	k_JSON_ERR_MANDATORY_FIELD		0x00080003
#define	k_JSON_ERR_GETFIELD_STR			0x00080004
#define	k_JSON_ERR_SETFIELD_STR			0x00080005
#define	k_JSON_ERR_GETFIELD_BIN			0x00080006
#define	k_JSON_ERR_SETFIELD_BIN			0x00080007
//#define	k_JSON_ERR_PROCESS_BITMAP		0x00080008
#define	k_JSON_ERR_NULLPOINTER_ARG		0x00080009
#define	k_JSON_ERR_NOT_IMPLEMENTED		0x0008000A
#define	k_JSON_ERR_INVALID				0x0008000B
#define	k_JSON_ERR_OTHER				0x0008000C

namespace _MessagePacker {

// JSON message packer implementation
class JSONMessagePacker: public IMIGSMessagePacker
{

public:
	class IAcquirerMessageData
	{
	public:
		virtual void SetFieldValue (  uint16_t fieldNum, std::string fieldValue, uint16_t fieldLength ) = 0;
		virtual void GetFieldValue (  uint16_t fieldNum, std::string& fieldValue, uint16_t& fieldLength ) =0;
	} ;

	// Initializes the instance
	// returns: none
	JSONMessagePacker(std::string* aFields_def=NULL);

	// de-allocating memory as req
	// returns: none
	virtual ~JSONMessagePacker ();
    //--EMAD--050321--
	DL_ERR PackGeo(/*[in]*/DL_JSON_MSG_PARAM& msgParam, /*[out]*/std::string& oPackBuf, /*[out]*/uint16_t *oPackedSize);
	void SetAcquirerMessageData(IAcquirerMessageData* _ptrAcqMsgData);

	//Pack the message data
	DL_ERR Pack(/*[in]*/DL_JSON_MSG_PARAM& msgParam, /*[out]*/std::string& oPackBuf, /*[out]*/uint16_t *oPackedSize);
	DL_ERR PackIPN(/*[in]*/DL_IPN_MSG_PARAM& msgParam, /*[out]*/std::string& oPackBuf, /*[out]*/uint16_t *oPackedSize);

	//unPack the message
	DL_ERR UnPack(/*[in]*/const DL_JSON_MSG_PARAM& msgParam, /*[in]*/const uint8_t *packBuf, /*[in]*/const uint16_t packedSize);
	DL_ERR UnPackIPN(/*[in]*/const DL_IPN_MSG_PARAM& msgParam, /*[in]*/const uint8_t *packBuf, /*[in]*/const uint16_t packedSize);
	DL_ERR DumpQRLog(std::map<std::string, std::string> &aData ,std::string& aMsgName);
private:
	IAcquirerMessageData* m_ptrAcqMsgData;
	std::string* m_Fields_def;
	// check the field is mandatory
	bool IsFieldMandatory(const DL_JSON_MSG_PARAM& msgParam, const uint16_t nFieldNum);
};

class Portal_JSONMessagePacker: public JSONMessagePacker
{

public:
	// Initializes the instance
	// returns: none
	Portal_JSONMessagePacker():JSONMessagePacker(PORTAL_FIELDS_STR){};
};
class QR_JSONMessagePacker: public JSONMessagePacker
{

public:
	// Initializes the instance
	// returns: none
	QR_JSONMessagePacker():JSONMessagePacker(QR_FIELDS_STR){};
};

class RM_JSONMessagePacker: public JSONMessagePacker
{

public:
	// Initializes the instance
	// returns: none
	RM_JSONMessagePacker():JSONMessagePacker(RM_FIELDS_STR){};
};

class MPGS_JSONMessagePacker: public JSONMessagePacker
{

public:
	// Initializes the instance
	// returns: none
	MPGS_JSONMessagePacker():JSONMessagePacker(MPGS_FIELDS_STR){};
};

class IPNMessagePacker: public JSONMessagePacker
{

public:
	// Initializes the instance
	// returns: none
	IPNMessagePacker():JSONMessagePacker(IPN_FIELDS_STR){};
};
} /* namespace _MessagePacker */


#endif /* SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_JSONMESSAGEPACKER_H_ */
