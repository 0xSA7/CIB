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

class IMessagePacker
{
	public:

		//Pack the message data
		virtual DL_ERR Pack(DL_MSG_PARAM& msgParam, DL_UINT8 *oPackBuf,DL_UINT16 *oPackedSize) = 0;

		//UnPack the message
		virtual DL_ERR UnPack(const DL_MSG_PARAM& msgParam, const DL_UINT8 *packBuf, const DL_UINT16 packedSize) = 0;

};

#endif /* IMESSAGEPACKER_H_ */
