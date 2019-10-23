//  ISO8583MessagePacker.cpp
//  VrX
//
//  Created by Iyappan Arunachalam on 4/23/14.
//
//

#include "iso8583/dl_iso8583.h"
#include "iso8583/defs/dl_iso8583_defs_2003.h"

#include <iostream>
#include <sstream>

#include <iomanip>
#include <stdlib.h>
#include <log/liblog.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "ISO8583MessagePacker.h"
#include "iso8583_FieldHandler.h"
#include "iso8583_ErrorCode.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\Core\Shared\AppException.h"

extern int vdUTL_AscToHex (unsigned char *outp, unsigned char *inp, int iLength);

namespace _MessagePacker
{

	/* initialise ISO message */
	ISO8583MessagePacker::ISO8583MessagePacker() 
	{
		m_ptrAcqMsgData = NULL;
	}
    
    ISO8583MessagePacker::~ISO8583MessagePacker()
    {
        // No-op
    }

	DL_ERR ISO8583MessagePacker::Pack(/*[in]*/DL_MSG_PARAM& msgParam, /*[out]*/DL_UINT8 *oPackBuf, /*[out]*/DL_UINT16 *oPackedSize)
	{
		DL_ERR     err       = kDL_ERR_NONE;
		DL_UINT8           packBuf[1024];
		DL_UINT16          packedSize;
		
		/* initialise ISO message */
		DL_ISO8583_MSG_FIELD_DEF* _fields = msgParam.fieldArr;
		ISO8583_MSG        isoMsg( ISO8583_DEFS_2003_GetHandler(_fields));

		//set the message type field first
		std::stringstream strMsgType;
		strMsgType <<std::setw(4)<<std::setfill('0')<<std::right<< msgParam.msgId;
		DBGF_TRACE("ISO8583MessagePacker::Pack MTI SetField_Str %s", strMsgType.str().c_str());
		err = isoMsg.SetField_Str(0, strMsgType.str().c_str()); // message type
		if(err != kDL_ERR_NONE)
		{
			DBGF_TRACE("ISO8583MessagePacker::Pack MTI SetField_Str failed %d", err);
			ERROR_RETURN(k_ISO8583_ERR_SETFIELD_STR);
		}
				
		/* Set the field values from bitmaps */
		DL_UINT16 dl_fieldBegin = 1;
		ISO8583_MSG* _ptrISOMsg = &isoMsg;

		DBGF_TRACE("ISO8583MessagePacker::Pack before ProcessBitmap");
		err = ProcessBitmap(msgParam, dl_fieldBegin, _ptrISOMsg);
		if (err != kDL_ERR_NONE )
		{
			DBGF_TRACE("ISO8583MessagePacker::Pack Process bitmap failed %d", err);
			ERROR_RETURN(k_ISO8583_ERR_PROCESS_BITMAP);
		}
		
		DBGF_TRACE("packBuf size %d", sizeof(packBuf));
		/* pack ISO message */
		err = isoMsg.Pack(packBuf,sizeof(packBuf), &packedSize);
		if (err != kDL_ERR_NONE )
		{
			DBGF_TRACE("ISO8583MessagePacker::Pack failed %d", err);
			ERROR_RETURN(k_ISO8583_ERR_PACK);
		}
		
		DL_MEM_memcpy(oPackBuf,packBuf,packedSize);
		*oPackedSize = packedSize;
		DBGF_TRACE("ISO8583MessagePacker::Pack succeeded %d", err);
		return k_ISO8583_SUCCESS;
	}

	//unpack ISO8583 message
	DL_ERR ISO8583MessagePacker::UnPack(/*[in]*/const DL_MSG_PARAM& msgParam, /*[in]*/const DL_UINT8 *packBuf, /*[in]*/const DL_UINT16 packedSize)
	{
		DL_ERR     err       = kDL_ERR_NONE;
		
		if( !(packBuf) || !(packedSize) )
		{
			DBGF_TRACE("ISO8583MessagePacker::UnPack NULL pointer argument / zero packedSize");
			ERROR_RETURN(k_ISO8583_ERR_NULLPOINTER_ARG);
		}

		bool isDCC = false;
		if(packBuf[0] == 0x09 && packBuf[1] == 0x14)
			isDCC = true;
		/* initialise ISO message */
		DL_ISO8583_MSG_FIELD_DEF* _fields = msgParam.fieldArr;
		ISO8583_MSG        isoMsg( ISO8583_DEFS_2003_GetHandler(_fields,isDCC));




		
		//===============Testing============//
		///
//		unsigned char packBuf_cpy[512];
//		memset(packBuf_cpy,0,sizeof(packBuf_cpy));
//		memcpy(packBuf_cpy,packBuf,packedSize);
//
//		unsigned char packBuf_ASC[512];
//		memset(packBuf_ASC,0,sizeof(packBuf_ASC));
//
//
//
//		strcpy((char*)packBuf_ASC,"0210303801000E80020000000000000000200000000111510903130000383037323039303030303031303035343738303032323933303030380029910AE20F669DD5F762C20012710F860D842400000836A2AED00D3C93BE");
//
//		int len = vdUTL_AscToHex(packBuf_cpy,packBuf_ASC,strlen((char*)packBuf_ASC));
//
//				///
		//==================================//

		/* unpack ISO message */
		err = isoMsg.Unpack(packBuf, packedSize);
		if(err != kDL_ERR_NONE)
		{
			DBGF_TRACE("ISO8583MessagePacker::UnPack failed %d", err);
			ERROR_RETURN(k_ISO8583_ERR_UNPACK);
		}

		//isoMsg.Dump();

		DL_UINT8 msgId[5];
		DL_MEM_memset(msgId, 0, sizeof(msgId));
		DL_UINT8* _ptrMsgId = msgId;

		err = isoMsg.GetField_Str(0, &_ptrMsgId);
		if(err != kDL_ERR_NONE)
		{
			DBGF_TRACE("ISO8583MessagePacker::UnPack MTI GetField_Str failed %d", err);
			ERROR_RETURN(k_ISO8583_ERR_GETFIELD_STR);
		}

		std::string strFieldValue((const char*)(_ptrMsgId));
		DL_UINT16 dl_MsgId = strtoul((const char*)(_ptrMsgId), NULL, 10);
		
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
					DBGF_TRACE("ISO8583MessagePacker::UnPack GetField_Bin( %d ) failed %d", fieldNum);
					ERROR_RETURN(k_ISO8583_ERR_GETFIELD_BIN);
				}
				
				if( ptrFieldValue != NULL && fieldValueLen != 0 )
				{			
					std::string strFieldValue(reinterpret_cast<const char*>(ptrFieldValue), fieldValueLen);
					/* set ISO message fields */
					m_ptrAcqMsgData->SetFieldValue(dl_MsgId, fieldNum, strFieldValue, strFieldValue.length()) ; 
				}
			}
		}

		DBGF_TRACE("ISO8583MessagePacker::UnPack succeeded %d", err);
		return k_ISO8583_SUCCESS;
	}

	DL_ERR ISO8583MessagePacker::DL_ISO8583_MSG_Unpack(/*[in]*/const DL_MSG_PARAM& msgParam, /*[in]*/const DL_UINT8 *packBuf, /*[in]*/const DL_UINT16 packedSize)
	{
		DL_ERR     err       = kDL_ERR_NONE;

		if( !(packBuf) || !(packedSize) )
		{
			DBGF_TRACE("ISO8583MessagePacker::UnPack NULL pointer argument / zero packedSize");
			ERROR_RETURN(k_ISO8583_ERR_NULLPOINTER_ARG);
		}

		/* initialise ISO message */
		DL_ISO8583_MSG_FIELD_DEF* _fields = msgParam.fieldArr;
		ISO8583_MSG        isoMsg( ISO8583_DEFS_2003_GetHandler(_fields));


	}
	void ISO8583MessagePacker::SetAcquirerMessageData(IAcquirerMessageData* _ptrAcqMsgData)
	{
		m_ptrAcqMsgData = _ptrAcqMsgData;
	}
	
	// private methods:

	DL_ERR ISO8583MessagePacker::ProcessBitmap(DL_MSG_PARAM msgParam, DL_UINT16 dl_fieldBegin, ISO8583_MSG* _ptrISOMsg)
	{
		DL_ERR     err       = kDL_ERR_NONE;
		
		bool bPrimaryBitmap = false;
		bool bSecondaryBitmap = false;

		bPrimaryBitmap = ( dl_fieldBegin == 1 ) ? true : false;
		std::string strSecondaryBitmap("");
		
		/* get the binary bitmap */ 
		 DBGF_TRACE("ISO8583MessagePacker::ProcessBitmap before  get the binary bitmap");
		std::string strBitmapBin = utility::hex_to_binary( msgParam.bitmap ); // bitmap - "8230000100C00010";//"0xA";

		 DBGF_TRACE("ISO8583MessagePacker::ProcessBitmap strBitmapBin [%s]", strBitmapBin.c_str());
		//get the field value from bitmap (1 to 64)
		std::size_t nField = 0; //std::string::npos;
		while ( (nField = strBitmapBin.find_first_of("1",nField)) != std::string::npos )
		{
			/* get ISO message fields */
			std::string strFieldValue;
			DL_UINT16 dl_fieldLength = 0;
			DL_UINT16 dl_fieldPos = dl_fieldBegin + nField;
			m_ptrAcqMsgData->GetFieldValue(msgParam.msgId, dl_fieldPos, strFieldValue, dl_fieldLength);
			if( IsFieldMandatory( msgParam, dl_fieldPos ) && ( (strFieldValue.length() == 0) || (dl_fieldLength == 0) ) )
			{
				 DBGF_TRACE("ISO8583MessagePacker::IsFieldMandatory failed [%d]", dl_fieldPos);
				 ERROR_RETURN(k_ISO8583_ERR_MANDATORY_FIELD);
			}

			if( ( bPrimaryBitmap ) && ( nField == 0 ) )  //bitmap extended field is 1, ( having bit '1' )
			{
				strSecondaryBitmap = strFieldValue; // if DE1 is set ('1'), get the secondary bitmap
				bSecondaryBitmap = true;
				nField += 1; // increment the position
				continue;
			}

			/* Foo */
			if( (strFieldValue.length() != 0) || (dl_fieldLength != 0) ) // check the fieldValue is not empty
			{
				/* set ISO message fields */
				utility::util::printHexLog((DL_UINT8 *)strFieldValue.c_str(), strFieldValue.length());
				err = _ptrISOMsg->SetField_Bin( dl_fieldPos, (const DL_UINT8 *)strFieldValue.c_str(), dl_fieldLength );
				if(err != kDL_ERR_NONE)
				{
					DBGF_TRACE("ISO8583MessagePacker::ProcessBitmap SetField_Bin failed [%d][%d]", dl_fieldPos, err);
					ERROR_RETURN(k_ISO8583_ERR_SETFIELD_BIN);
				}
			}

			
			nField += 1; // increment the position
		}

		if ( bSecondaryBitmap )
		{
			DL_UINT16 dl_fieldBegin = 65;
			msgParam.bitmap = strSecondaryBitmap;
			err = ProcessBitmap(msgParam, dl_fieldBegin, _ptrISOMsg);
		}

		return err;
	}

	bool ISO8583MessagePacker::IsFieldMandatory(const DL_MSG_PARAM& msgParam, const DL_UINT16 nFieldNum)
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
