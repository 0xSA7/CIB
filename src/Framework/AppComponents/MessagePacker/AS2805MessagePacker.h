/*
 * AS2805MessagePacker.h
 *
 *  Created on: 04/07/2014
 *      Author: LionelB1
 */

#ifndef AS2805MESSAGEPACKER_H_
#define AS2805MESSAGEPACKER_H_

//  MessagePacker.h
//  VrX
//
//  Created by Iyappan Arunachalam on 4/9/14.
//
//

#include <iostream>
#include <stdint.h>
#include <iso8583/dl_iso8583.h>
#include <iso8583/defs/dl_iso8583_defs_2003.h>

#include "Framework\Core\Shared\GenericDataContainer.h"
#include "IMessagePacker.h"


namespace _MessagePacker
{
	// AS2805 message packer implementation
	class AS2805MessagePacker: public IMessagePacker
	{

	public:
		class IAcquirerMessageData
		{
		public:
			virtual void SetFieldValue ( DL_UINT16  msgId, DL_UINT16 fieldNum, std::string fieldValue, DL_UINT16 fieldLength ) = 0;
			virtual void GetFieldValue ( DL_UINT16  msgId, DL_UINT16 fieldNum, std::string& fieldValue, DL_UINT16& fieldLength ) =0;
		} ;

		AS2805MessagePacker();

	// de-allocating memory as req
	// returns: none
		virtual ~AS2805MessagePacker ();

		void SetAcquirerMessageData(IAcquirerMessageData* _ptrAcqMsgData);

		//Pack the message data
		DL_ERR Pack(/*[in]*/DL_MSG_PARAM& msgParam, /*[out]*/DL_UINT8 *oPackBuf, /*[out]*/DL_UINT16 *oPackedSize);

		//unPack the message
		DL_ERR UnPack(/*[in]*/const DL_MSG_PARAM& msgParam, /*[in]*/const DL_UINT8 *packBuf, /*[in]*/const DL_UINT16 packedSize);

	private:
		//ISO8583_MSG m_isoMsg;
		IAcquirerMessageData* m_ptrAcqMsgData;

		//set the field values from bitmap
		DL_ERR ProcessBitmap(DL_MSG_PARAM msgParam, DL_UINT16 dl_fieldBegin, ISO8583_MSG* _ptrISOMsg);

		// check the field is mandatory
		bool IsFieldMandatory(const DL_MSG_PARAM& msgParam, const DL_UINT16 nFieldNum);

	};
}

#endif /* AS2805MESSAGEPACKER_H_ */
