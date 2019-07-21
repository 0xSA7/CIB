//  MessagePacker.h
//  VrX
//
//  Created by Iyappan Arunachalam on 4/9/14.
//
//

#ifndef MessagePacker_
#define MessagePacker_

#include <iostream>
#include <stdint.h>
#include <iso8583/dl_iso8583.h>
#include <iso8583/defs/dl_iso8583_defs_2003.h>

#include "IMessagePacker.h"
#include "Framework\Core\Shared\GenericDataContainer.h"

namespace _MessagePacker
{

	// ISO8583 message packer implementation
	class ISO8583MessagePacker: public IMessagePacker
	{

	public:
		class IAcquirerMessageData
		{
		public:
			virtual void SetFieldValue ( DL_UINT16  msgId, DL_UINT16 fieldNum, std::string fieldValue, DL_UINT16 fieldLength ) = 0;
			virtual void GetFieldValue ( DL_UINT16  msgId, DL_UINT16 fieldNum, std::string& fieldValue, DL_UINT16& fieldLength ) =0;
		} ;

		// Initializes the instance
	// returns: none
		ISO8583MessagePacker();
		
	// de-allocating memory as req
	// returns: none
		virtual ~ISO8583MessagePacker ();

		void SetAcquirerMessageData(IAcquirerMessageData* _ptrAcqMsgData);

		//Pack the message data
		DL_ERR Pack(/*[in]*/DL_MSG_PARAM& msgParam, /*[out]*/DL_UINT8 *oPackBuf, /*[out]*/DL_UINT16 *oPackedSize);

		//unPack the message
		DL_ERR UnPack(/*[in]*/const DL_MSG_PARAM& msgParam, /*[in]*/const DL_UINT8 *packBuf, /*[in]*/const DL_UINT16 packedSize);

		DL_ERR DL_ISO8583_MSG_Unpack (/*[in]*/const DL_MSG_PARAM& msgParam, /*[in]*/const DL_UINT8 *packBuf, /*[in]*/const DL_UINT16 packedSize);

	private:
		//ISO8583_MSG m_isoMsg;
		IAcquirerMessageData* m_ptrAcqMsgData;
		
		//set the field values from bitmap
		DL_ERR ProcessBitmap(DL_MSG_PARAM msgParam, DL_UINT16 dl_fieldBegin, ISO8583_MSG* _ptrISOMsg);

		// check the field is mandatory
		bool IsFieldMandatory(const DL_MSG_PARAM& msgParam, const DL_UINT16 nFieldNum);
	};
}

#endif /* defined(MessagePacker_) */


