/*
 * IMessagePacker.h
 *
 *  Created on: 23/06/2014
 *      Author: LionelB1
 */

#ifndef IMESSAGEPACKER_H_
#define IMESSAGEPACKER_H_

#include <iso8583/dl_iso8583_common.h>
#include "IAcquirerMessageData.h"
#include "stdint.h"
namespace transaction
{
	class GenericDataContainer ;
}


/**
* @brief struct for msg param
*
*/
struct DL_MSG_PARAM_S
{
	DL_UINT16 msgId;
	std::string bitmap;
	DL_ISO8583_MSG_FIELD_DEF* fieldArr;
	DL_UINT16 len;
};



typedef struct DL_MSG_PARAM_S DL_MSG_PARAM;


struct DL_MIGS_MSG_FIELD_DEF_S
{
	uint16_t              			 fieldNo;
	bool  	   						 mandatory;        /* Field is mandatory*/
};
typedef struct DL_MIGS_MSG_FIELD_DEF_S DL_MIGS_MSG_FIELD_DEF;

struct DL_MIGS_MSG_PARAM_S
{
	DL_MIGS_MSG_FIELD_DEF* fieldArr;
	uint16_t len;
};
typedef struct DL_MIGS_MSG_PARAM_S DL_MIGS_MSG_PARAM;


typedef struct DL_MIGS_MSG_FIELD_DEF_S DL_JSON_MSG_FIELD_DEF;
typedef struct DL_MIGS_MSG_PARAM_S DL_JSON_MSG_PARAM;

typedef struct DL_MIGS_MSG_FIELD_DEF_S DL_IPN_MSG_FIELD_DEF;
typedef struct DL_MIGS_MSG_PARAM_S DL_IPN_MSG_PARAM;

class IMessagePacker
{
	public:
         virtual ~IMessagePacker(){};
		//Pack the message data
		virtual DL_ERR Pack(DL_MSG_PARAM& msgParam, DL_UINT8 *oPackBuf,DL_UINT16 *oPackedSize) = 0;

		//UnPack the message
		virtual DL_ERR UnPack(const DL_MSG_PARAM& msgParam, const DL_UINT8 *packBuf, const DL_UINT16 packedSize) = 0;

};
class IMIGSMessagePacker
{
	public:
        virtual ~IMIGSMessagePacker(){};
		//Pack the message data
		virtual DL_ERR Pack(DL_MIGS_MSG_PARAM& msgParam, uint8_t *oPackBuf,uint16_t *oPackedSize){return kDL_ERR_NONE;};

		virtual DL_ERR Pack(DL_MIGS_MSG_PARAM& msgParam, std::string& oPackBuf,uint16_t *oPackedSize){return kDL_ERR_NONE;};

		//UnPack the message
		virtual DL_ERR UnPack(const DL_MIGS_MSG_PARAM& msgParam, const uint8_t *packBuf, const uint16_t packedSize) = 0;

};
#endif /* IMESSAGEPACKER_H_ */
