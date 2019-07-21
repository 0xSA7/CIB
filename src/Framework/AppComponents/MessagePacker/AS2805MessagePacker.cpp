//  AS2805MessagePacker.cpp
//  VrX
//
//  Created by Iyappan Arunachalam on 4/23/14.
//
//

#include "iso8583/dl_iso8583.h"
#include "iso8583/defs/dl_AS2805_defs_2003.h"

#include <iostream>
#include <sstream>
#include <stdlib.h>
#include <log/liblog.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "AS2805MessagePacker.h"
#include "AS2805_FieldHandler.h"
#include "AS2805_ErrorCode.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\Core\Shared\AppException.h"


namespace _MessagePacker
{
	
	/* initialise ISO message */
	AS2805MessagePacker::AS2805MessagePacker() 
	{
		m_ptrAcqMsgData = NULL;
	}
    
    AS2805MessagePacker::~AS2805MessagePacker()
    {
        // No-op
    }

	DL_ERR AS2805MessagePacker::Pack(/*[in]*/DL_MSG_PARAM& msgParam, /*[out]*/DL_UINT8 *oPackBuf, /*[out]*/DL_UINT16 *oPackedSize)
	{
	    DBGF_TRACE("Pack entry");
	    // for purchase msgParam is
	    // {1200, "7234068120C59601", _fields1200, (sizeof(_fields1200)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
		DL_ERR     err     = kDL_ERR_NONE;
		DL_UINT8           packBuf[1024];
		DL_UINT16          packedSize;
		
		/* initialise ISO message */
		DL_ISO8583_MSG_FIELD_DEF* _fields = msgParam.fieldArr;
		ISO8583_MSG        isoMsg( AS2805_DEFS_2003_GetHandler(_fields));

		//set the message type field first
		std::stringstream strMsgType;
		strMsgType << msgParam.msgId;
		DBGF_TRACE("pack message: %s", strMsgType.str().c_str());
		DBGF_TRACE("isoMsg.SetField_Str...");
		err = isoMsg.SetField_Str(0, strMsgType.str().c_str()); // message type
		if(err != kDL_ERR_NONE)
		{
            DBGF_TRACE("AS2805MessagePacker::Pack MTI SetField_Str failed %d", err);
            ERROR_RETURN(k_AS2805_ERR_SETFIELD_STR);
		}
				
		/* Set the field values from bitmaps */
		DL_UINT16 dl_fieldBegin = 1;
		ISO8583_MSG* _ptrISOMsg = &isoMsg;
		DBGF_TRACE("ProcessBitmap...");
		err = ProcessBitmap(msgParam, dl_fieldBegin, _ptrISOMsg);
		if (err != kDL_ERR_NONE )
		{
            DBGF_TRACE("AS2805MessagePacker::Pack Process bitmap failed %d", err);
            ERROR_RETURN(k_AS2805_ERR_PROCESS_BITMAP);
		}
						
		DBGF_TRACE("packBuf size %d", sizeof(packBuf));
		memset(packBuf, 0x00, sizeof(packBuf));
		/* pack ISO message */
		err = isoMsg.Pack(packBuf, sizeof(packBuf), &packedSize);
		if (err != kDL_ERR_NONE )
		{
			DBGF_TRACE("AS2805MessagePacker::Pack failed %d", err);
			ERROR_RETURN(k_AS2805_ERR_PACK);
		}
		
		DL_MEM_memcpy(oPackBuf,packBuf,packedSize);
		*oPackedSize = packedSize;
		DBGF_TRACE("AS2805MessagePacker::Pack succeeded %d", err);

		DBG_HEXDUMP_RAW_TRACE(oPackBuf, sizeof(oPackBuf));
		DBGF_TRACE("Pack done");
		return k_AS2805_SUCCESS;
	}
	
	//unpack ISO8583 message
	DL_ERR AS2805MessagePacker::UnPack(/*[in]*/const DL_MSG_PARAM& msgParam, /*[in]*/const DL_UINT8 *packBuf, /*[in]*/const DL_UINT16 packedSize)
	{
		DL_ERR     err       = kDL_ERR_NONE;
		
		if( !(packBuf) || !(packedSize) )
		{
			DBGF_TRACE("AS2805MessagePacker::UnPack NULL pointer argument / zero packedSize");
			ERROR_RETURN(k_AS2805_ERR_NULLPOINTER_ARG);
		}

		
		/* initialise ISO message */
		DL_ISO8583_MSG_FIELD_DEF* _fields = msgParam.fieldArr;
		ISO8583_MSG        isoMsg( AS2805_DEFS_2003_GetHandler(_fields));

		/* unpack ISO message */
		err = isoMsg.Unpack(packBuf, packedSize);
		if(err != kDL_ERR_NONE)
		{
			DBGF_TRACE("AS2805MessagePacker::UnPack failed %d", err);
			ERROR_RETURN(k_AS2805_ERR_UNPACK);
		}

		DL_UINT8 msgId[5];
		DL_MEM_memset(msgId, 0, sizeof(msgId));
		DL_UINT8* _ptrMsgId = msgId;

		err = isoMsg.GetField_Str(0, &_ptrMsgId);
		if(err != kDL_ERR_NONE)
		{
			DBGF_TRACE("AS2805MessagePacker::UnPack MTI GetField_Str failed %d", err);
			ERROR_RETURN(k_AS2805_ERR_GETFIELD_STR);
		}
		
		DL_UINT16 dl_MsgId = strtoul( (const char*)_ptrMsgId, NULL, 10 );
		
		std::string strFieldValue((const char*)(_ptrMsgId));
		/* set the message type field */
		m_ptrAcqMsgData->SetFieldValue(dl_MsgId, 0, strFieldValue, strFieldValue.length()); //message type length is 4

		DL_UINT8 fieldValue[1024];
		DL_UINT8* ptrFieldValue = fieldValue;
		DL_UINT16 fieldValueLen = 0;

		for(int fieldNum = 1; fieldNum <= kDL_ISO8583_MAX_FIELD_IDX; fieldNum++)
		{
			if( isoMsg.HaveField(fieldNum) )
			{
				/* init fieldValue array */
				DL_MEM_memset(fieldValue, 0, sizeof(fieldValue));
				err = isoMsg.GetField_Bin(fieldNum, &ptrFieldValue, &fieldValueLen);
				if(err != kDL_ERR_NONE)
				{
					DBGF_TRACE("AS2805MessagePacker::UnPack GetField_Bin( %d ) failed %d", fieldNum);
					ERROR_RETURN(k_AS2805_ERR_GETFIELD_BIN);
				}
	
				if( ptrFieldValue != NULL && fieldValueLen != 0 )
				{
					std::string strFieldValue(reinterpret_cast<const char*>(ptrFieldValue), fieldValueLen);
					/* set ISO message fields */
					m_ptrAcqMsgData->SetFieldValue(dl_MsgId, fieldNum, strFieldValue, strFieldValue.length()) ; 
				}
			}
		}

		DBGF_TRACE("AS2805MessagePacker::UnPack succeeded %d", err);
		return k_AS2805_SUCCESS;
	}

	void AS2805MessagePacker::SetAcquirerMessageData(IAcquirerMessageData* _ptrAcqMsgData)
	{
		m_ptrAcqMsgData = _ptrAcqMsgData;
	}


	// private methods:

	DL_ERR AS2805MessagePacker::ProcessBitmap(DL_MSG_PARAM msgParam, DL_UINT16 dl_fieldBegin, ISO8583_MSG* _ptrISOMsg)
	{
		DL_ERR     err       = kDL_ERR_NONE;
		
		bool bPrimaryBitmap = false;
		bool bSecondaryBitmap = false;

		bPrimaryBitmap = ( dl_fieldBegin == 1 ) ? true : false;
		DBGF_TRACE("bPrimaryBitmap %d", bPrimaryBitmap);
		std::string strSecondaryBitmap("");
		/* Foo */
		/* get the binary bitmap */ 
		std::string strBitmapBin = utility::hex_to_binary( msgParam.bitmap ); // bitmap - "8230000100C00010";//"0xA";
		DBGF_TRACE("strBitmapBin %s=>%s", msgParam.bitmap.c_str(), strBitmapBin.c_str());
		
		//get the field value from bitmap (1 to 64)
		std::size_t nField = 0; //std::string::npos;
		while ( (nField = strBitmapBin.find_first_of("1",nField)) != std::string::npos )
		{
			/* get ISO message fields */
			std::string strFieldValue;
			DL_UINT16 dl_fieldLength = 0;
			DL_UINT16 dl_fieldPos = dl_fieldBegin + nField;

			bool mandatory = IsFieldMandatory( msgParam, dl_fieldPos );
			DBGF_TRACE("AS2805MessagePacker::ProcessBitmap processing field [%d] m %d", dl_fieldPos, mandatory);

			m_ptrAcqMsgData->GetFieldValue(msgParam.msgId, dl_fieldPos, strFieldValue, dl_fieldLength);
			if( IsFieldMandatory( msgParam, dl_fieldPos ) && ( (strFieldValue.length() == 0) || (dl_fieldLength == 0) ) )
			{
                DBGF_TRACE("AS2805MessagePacker::IsFieldMandatory failed [%d]", dl_fieldPos);
                DBGF_TRACE("msgParam.msgId %d", msgParam.msgId);
                DBGF_TRACE("value %s", strFieldValue.c_str());
                DBGF_TRACE("len %d", dl_fieldLength);
                ERROR_RETURN(k_AS2805_ERR_MANDATORY_FIELD);
			}

			if( ( bPrimaryBitmap ) && ( nField == 0 ) )  //bitmap extended field is 1, ( having bit '1' )
			{
			    DBGF_TRACE("( bPrimaryBitmap ) && ( nField == 0 )...");
				strSecondaryBitmap = strFieldValue; // if DE1 is set ('1'), get the secondary bitmap
				DBGF_TRACE("strSecondaryBitmap %s", strSecondaryBitmap.c_str());
				bSecondaryBitmap = true;
				nField += 1; // increment the position
				continue;
			}

			if( (strFieldValue.length() != 0) || (dl_fieldLength != 0) ) // check the fieldValue is not empty
			{
				/* set ISO message fields */
			    DBGF_TRACE("hex for field %d", dl_fieldPos);
			    utility::util::printHexLog((DL_UINT8 *)strFieldValue.c_str(), strFieldValue.length());
			    err = _ptrISOMsg->SetField_Bin( dl_fieldPos, (const DL_UINT8 *)strFieldValue.c_str(), dl_fieldLength );
				if(err != kDL_ERR_NONE)
				{
                    DBGF_TRACE("AS2805MessagePacker::ProcessBitmap SetField_Bin failed [%d][%d]", dl_fieldPos, err);
                    ERROR_RETURN(k_AS2805_ERR_SETFIELD_BIN);
				}
			}

			
			nField += 1; // increment the position
		}

		DBGF_TRACE("bSecondaryBitmap %d", bSecondaryBitmap);
		if ( bSecondaryBitmap )
		{
			DL_UINT16 dl_fieldBegin = 65;
			msgParam.bitmap = strSecondaryBitmap;
			DBGF_TRACE("process bitmap for secondary...");
			err = ProcessBitmap(msgParam, dl_fieldBegin, _ptrISOMsg);
		}

		return err;
	}

	bool AS2805MessagePacker::IsFieldMandatory(const DL_MSG_PARAM& msgParam, const DL_UINT16 nFieldNum)
	{
		bool bMandatory = false;

		DL_ISO8583_MSG_FIELD_DEF* _fields = msgParam.fieldArr;
		int nElem = msgParam.len;

		for(int i = 0; i < nElem; i++) //
		{
			if( _fields[i].fieldNo == nFieldNum )
				return _fields[i].mandatory;
		}

		return bMandatory;
	}
	
}
