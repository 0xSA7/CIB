/*
 * JSONMessagePacker.cpp
 *
 *  Created on: Jul 1, 2018
 *      Author: Hisham Zaher
 */


#include "JSONMessagePacker.h"
#include <iostream>
#include <sstream>

#include <iomanip>
#include <stdlib.h>
#include <log/liblog.h>
#include <ipc/jsobject.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\Core\Shared\AppException.h"

#include "Framework\Core\Shared\FileIO.h"
#include <ipc/jsobject.h>
#include "Framework\AppComponents\Config\ConfigINI\ConfigINI.h"
#include <com/libcom.h>
#include "version.h"

#include "svc.h"
namespace _MessagePacker {

JSONMessagePacker::JSONMessagePacker(std::string* aFields_def) {

	m_Fields_def=aFields_def;
	m_ptrAcqMsgData = NULL;

}

JSONMessagePacker::~JSONMessagePacker() {

	// No-op
}

void JSONMessagePacker::SetAcquirerMessageData(
		IAcquirerMessageData* _ptrAcqMsgData) {
	m_ptrAcqMsgData = _ptrAcqMsgData;
}

//Pack the message data
DL_ERR JSONMessagePacker::Pack(/*[in]*/DL_JSON_MSG_PARAM& msgParam, /*[out]*/
		std::string& oPackBuf, /*[out]*/uint16_t *oPackedSize) {

	DBGF_TRACE("JSONMessagePacker::Pack start");
	//std::string lPackedMsg;

	vfiipc::JSObject lJsonMsgBody;
	DL_JSON_MSG_FIELD_DEF* lJSON_FIELD = NULL;
	for (int npos = 0; npos < msgParam.len; npos++) {
		lJSON_FIELD = &(msgParam.fieldArr[npos]);
		/* get ISO message fields */
		std::string strFieldValue;
		uint16_t lFieldLength;
		m_ptrAcqMsgData->GetFieldValue(lJSON_FIELD->fieldNo, strFieldValue,
				lFieldLength);
		if (IsFieldMandatory(msgParam, npos)
				&& (strFieldValue.length() == 0)) {
			DBGF_TRACE("JSONMessagePacker::IsFieldMandatory failed [%d]",
					lJSON_FIELD->fieldNo);
			ERROR_RETURN(k_JSON_ERR_MANDATORY_FIELD);
		}

		if (strFieldValue.length() != 0) // check the fieldValue is not empty
		{
			//lJsonMsgBody(m_Fields_def[lJSON_FIELD->fieldNo])=strFieldValue;

			if(strFieldValue[0] !='{' && strFieldValue[0] !='[' )
				lJsonMsgBody(m_Fields_def[lJSON_FIELD->fieldNo])=strFieldValue;
			
			else{
				vfiipc::JSObject obj;
				bool isSuccess = false;
				isSuccess = obj.load(strFieldValue);
				if(isSuccess)
					DBGF_TRACE("Load success");
				else
					DBGF_TRACE("load faied");

				lJsonMsgBody(m_Fields_def[lJSON_FIELD->fieldNo])=obj;
			}
		}
	}
	lJsonMsgBody.dump(oPackBuf);
	//DL_MEM_memcpy(oPackBuf, lPackedMsg.c_str(), lPackedMsg.length());

	*oPackedSize = oPackBuf.length();
	DBGF_TRACE("JSONMessagePacker::Pack succeeded size:%d",
			oPackBuf.length());
	return k_JSON_SUCCESS;
}

//unPack the message
DL_ERR JSONMessagePacker::UnPack(/*[in]*/const DL_MIGS_MSG_PARAM& msgParam, /*[in]*/
		const uint8_t *unpackBuf, /*[in]*/const uint16_t unpackedSize) {

	DBGF_TRACE("JSONMessagePacker::UnPack start");
	std::string lUnPackedMsg((char*) unpackBuf);
	vfiipc::JSObject lJsonMsgBody;
	if(!lJsonMsgBody.load(lUnPackedMsg))
		ERROR_RETURN(k_JSON_ERR_UNPACK);
	std::string lField;


	for (int npos = 0; npos < msgParam.len; npos++) {
		DL_JSON_MSG_FIELD_DEF* lJSON_FIELD = &(msgParam.fieldArr[npos]);
		std::string strFieldValue;
		strFieldValue.clear();
		if (IsFieldMandatory(msgParam, npos)
				&& (!lJsonMsgBody.exists(m_Fields_def[lJSON_FIELD->fieldNo])))
		{
			DBGF_TRACE("JSONMessagePacker::IsFieldMandatory failed [%s]",
					m_Fields_def[lJSON_FIELD->fieldNo].c_str());
			ERROR_RETURN(k_JSON_ERR_MANDATORY_FIELD);
		}

		if(!lJsonMsgBody.exists(m_Fields_def[lJSON_FIELD->fieldNo]))
			continue;
		strFieldValue = lJsonMsgBody(m_Fields_def[lJSON_FIELD->fieldNo]).getString();

		if (strFieldValue.length() != 0)  // check the fieldValue is not empty
				{
			m_ptrAcqMsgData->SetFieldValue(lJSON_FIELD->fieldNo, strFieldValue,
					strFieldValue.length());

		}
	}

	DBGF_TRACE("JSONMessagePacker::UnPack succeeded size:%d",
			lUnPackedMsg.length());
	return k_JSON_SUCCESS;
}

//Pack the message data
DL_ERR JSONMessagePacker::PackIPN(/*[in]*/DL_IPN_MSG_PARAM& msgParam, /*[out]*/
		std::string& oPackBuf, /*[out]*/uint16_t *oPackedSize) {

	DBGF_TRACE("IPNMessagePacker::Pack start");
	//std::string lPackedMsg;

	vfiipc::JSObject lIPNMsgBody;
	DL_IPN_MSG_FIELD_DEF* lIPN_FIELD = NULL;
	for (int npos = 0; npos < msgParam.len; npos++) {
		lIPN_FIELD = &(msgParam.fieldArr[npos]);
		/* get ISO message fields */
		std::string strFieldValue;
		uint16_t lFieldLength;
		m_ptrAcqMsgData->GetFieldValue(lIPN_FIELD->fieldNo, strFieldValue,
				lFieldLength);
		if (IsFieldMandatory(msgParam, npos)
				&& (strFieldValue.length() == 0)) {
			DBGF_TRACE("IPNMessagePacker::IsFieldMandatory failed [%d]",
					lIPN_FIELD->fieldNo);
			ERROR_RETURN(k_JSON_ERR_MANDATORY_FIELD);
		}

		if (strFieldValue.length() != 0) // check the fieldValue is not empty
		{
			//lIPNMsgBody(m_Fields_def[lIPN_FIELD->fieldNo])=strFieldValue;

			if(strFieldValue[0] !='{' && strFieldValue[0] !='[' )
				lIPNMsgBody(m_Fields_def[lIPN_FIELD->fieldNo])=strFieldValue;

			else{
				vfiipc::JSObject obj;
				bool isSuccess = false;
				isSuccess = obj.load(strFieldValue);
				if(isSuccess)
					DBGF_TRACE("Load success");
				else
					DBGF_TRACE("load faied");

				lIPNMsgBody(m_Fields_def[lIPN_FIELD->fieldNo])=obj;
			}
		}
	}
	lIPNMsgBody.dump(oPackBuf);
	//DL_MEM_memcpy(oPackBuf, lPackedMsg.c_str(), lPackedMsg.length());

	*oPackedSize = oPackBuf.length();
	DBGF_TRACE("IPNMessagePacker::Pack succeeded size:%d",
			oPackBuf.length());
	return k_JSON_SUCCESS;
}

//unPack the message
DL_ERR JSONMessagePacker::UnPackIPN(/*[in]*/const DL_IPN_MSG_PARAM& msgParam, /*[in]*/
		const uint8_t *unpackBuf, /*[in]*/const uint16_t unpackedSize) {

	DBGF_TRACE("IPNMessagePacker::UnPack start");
	std::string lUnPackedMsg((char*) unpackBuf);
	vfiipc::JSObject lIPNMsgBody;
	if(!lIPNMsgBody.load(lUnPackedMsg))
		ERROR_RETURN(k_JSON_ERR_UNPACK);
	std::string lField;


	for (int npos = 0; npos < msgParam.len; npos++) {
		DL_IPN_MSG_FIELD_DEF* lIPN_FIELD = &(msgParam.fieldArr[npos]);
		std::string strFieldValue;
		strFieldValue.clear();
		if (IsFieldMandatory(msgParam, npos)
				&& (!lIPNMsgBody.exists(m_Fields_def[lIPN_FIELD->fieldNo])))
		{
			DBGF_TRACE("IPNMessagePacker::IsFieldMandatory failed [%d]",
					lIPN_FIELD->fieldNo);
			ERROR_RETURN(k_JSON_ERR_MANDATORY_FIELD);
		}

		if(!lIPNMsgBody.exists(m_Fields_def[lIPN_FIELD->fieldNo]))
			continue;
		strFieldValue = lIPNMsgBody(m_Fields_def[lIPN_FIELD->fieldNo]).getString();

		if (strFieldValue.length() != 0)  // check the fieldValue is not empty
				{
			m_ptrAcqMsgData->SetFieldValue(lIPN_FIELD->fieldNo, strFieldValue,
					strFieldValue.length());

		}
	}

	DBGF_TRACE("IPNMessagePacker::UnPack succeeded size:%d",
			lUnPackedMsg.length());
	return k_JSON_SUCCESS;
}

// check the field is mandatory
bool JSONMessagePacker::IsFieldMandatory(const DL_MIGS_MSG_PARAM& msgParam,
		const uint16_t nFieldNum) {
	return msgParam.fieldArr[nFieldNum].mandatory;
}

DL_ERR JSONMessagePacker::DumpQRLog(std::map<std::string, std::string> &aData ,std::string &aMsgName){
	 {
				  	char lfield[20];

					std::ifstream infile;
					std::ofstream outfile;
					infile.open ("./flash/ISO_logs.txt",std::ofstream::in);
					if( infile.rdstate()& std::iostream::failbit)
					{
					  DBGF_TRACE("dumpISOLog : failed to open infile ./flash/ISO_logs.txt");

					}
					std::stringstream ss;
					ss<<(infile.rdbuf());
					infile.close();
				    std::string jsNewISOLog1;
				    outfile.open ("./flash/ISO_logs.txt",std::ofstream::out);
					if( outfile.rdstate()& std::iostream::failbit)
					{
					  DBGF_TRACE("dumpISOLog : failed to open file ");

					}
				   jsNewISOLog1+=std::string("\"msg\":[")+std::string("{\"field\":\"")+std::string("Msg")+std::string("\",\"value\":\"")+aMsgName +std::string("\"},");


			  		for (std::map<std::string, std::string>::iterator it=aData.begin();it!=aData.end();it++)
			  		{
			  			jsNewISOLog1+="{\"field\":\""+it->first+"\",\"value\":\""+it->second+"\"},";

			  		}

			  		if((jsNewISOLog1.length()>1)&&(jsNewISOLog1[jsNewISOLog1.length()-1]==','))
			  		{
			  			jsNewISOLog1[jsNewISOLog1.length()-1]=']';
			  		}
			  		else
			  		{
			  			jsNewISOLog1+="]";
			  		}

			  		ss.seekp(ss.tellp()-std::stringstream::pos_type(1));
					ss<<",{"<<jsNewISOLog1<<"}"<<"]";
					outfile<<ss.str();
			  //outfile<<"[{"<<jsNewISOLog1<<"}"<<"]";
			  outfile.flush();
			  outfile.close();
			  }
	    //	  BinFile::Copy("./flash/ISO_logs.js", "./www/modules/ISO_logs.js");

}
}  //namespace _MessagePacker

