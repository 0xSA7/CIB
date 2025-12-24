//  CIBAcquirerMessageData.cpp
//  VrX
//
//  Created by Iyappan Arunachalam on 4/16/14.
//
//

#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <cstdio>
#include <string>
#include <cstring>
#include <set>
#include <map>
#include <vector>
#include <sstream> 
#include <string>
#include <iomanip>

#ifdef _VRXEVO
#include <ceif.h>
#include <eoslog.h>
#include <svc_net.h>
#endif

#include "Framework/Core/Utilities/String_utils.h"

#include "Framework/Core/Shared/Common.h"
#include "Framework/Core/Shared/AppException.h"
#include "Framework/Core/Shared/Amount.h"

#include "tlv-lite/ConstData.h"
#include "tlv-lite/TagLenVal.hpp"
#include <tlv-lite/Pool.hpp>

#include <sec/libseccmd.h>
#include "openssl/hmac.h"
#include "CIBAcquirerMessageData.h"
#include "version.h"
#include "Framework\Core\Utilities\bcd_utils.h"
//#include "Framework/Core/Utilities/util.h"
//#include "Transaction/AcquirerTags.h"
//#include "Transaction/TransactionTags.h"
//#include "Transaction/MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\TransactionInfo.h"
//#include "Journal/Bendigo/BendigoJournal.h"
//#include "Journal/Bendigo/BendigoJournalError.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework/AppComponents/Journal/VFIHostTotals.h"
#include "Framework/AppComponents/Journal/VFIJournal.h"

#include "Framework\AppComponents\Config\IConfigProvider.h"//--HSHM--190418--
#include "Framework\AppComponents\AppComponents.h"//--HSHM--190418--
#include "Framework\AppComponents\Config\keys_config.h"//--HSHM--190418--
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"//--HSHM--190418--
#include "Framework\Core\Utilities\util.h"
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
#include "Framework/AppComponents/Acquirer/IPN_Tags.h"

using namespace std;
using namespace com_verifone_TLVLite;
using namespace common;
using namespace journal;
using namespace utility;


// TODO Justin

extern void printHexLog(unsigned char *data, const short dataLen);
int AcquirerMessageDataConfigParams::FetchAcquirerMessageDataConfigParams() {

	config::IConfigProvider* configProvider =
			AppComponents::getInstance()->getConfig();
	if (!configProvider) {
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(NULL);
	}

	std::string strConfigParam;
	int iConfigParam = 0;
	long lConfigParam = 0L;
	strConfigParam.clear();

	if ((configProvider->get(
			config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL,
			strConfigParam) == true) && (strConfigParam != "NA")) {
		this->businessDayTerminal = strConfigParam; //CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL = "0000"
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_ACQUIRER_NII, strConfigParam)
			== true) && (strConfigParam != "NA")) {
		this->nii = strConfigParam; // CONFIG_ACQUIRER_NII = "524" - "Network International Identifier"
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_TERMINAL_CURRENCY_CODE,
			strConfigParam) == true) && (strConfigParam != "NA")) {
		this->currencyCode = strConfigParam; // CONFIG_TERMINAL_CURRENCY_CODE = "36" // Looks like Australia currency.
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_TERMINAL_UMT_OFFSET_ACTION,
			iConfigParam) == true)) {
		this->umtOffsetAction = iConfigParam; // CONFIG_TERMINAL_UMT_OFFSET_ACTION = "0"
	}

	if ((configProvider->get(config::CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES,
			iConfigParam) == true)) {
		this->umtOffsetInMinutes = iConfigParam; // CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES = "0"
	}

	return SUCCESS;
}
CIBAcquirerMessageData::CIBAcquirerMessageData(
		const AcquirerMessageDataConfigParams& configParams) {
	this->m_Type = common::UNDEFINED;
	this->m_journalReference = NULL;
	this->m_dataContainer = NULL;
	this->m_messageParams = NULL;
	this->m_configParams = configParams;
}

CIBAcquirerMessageData::~CIBAcquirerMessageData() {
	// No-op
}

void CIBAcquirerMessageData::setTransactionDataContainer(
		transaction::GenericDataContainer* /*[in]*/TxnDataContainer) {
	m_dataContainer = TxnDataContainer;
}

transaction::GenericDataContainer* CIBAcquirerMessageData::getTransactionDataContainer(
		void) {
	return m_dataContainer;
}

void CIBAcquirerMessageData::setJournalReference(
		journal::IJournal *journalReference) {
	m_journalReference = journalReference;
}

void CIBAcquirerMessageData::setMessageParams(MessageParams* /*[in]*/MsgDef) {
	m_messageParams = MsgDef;
}

// get the value of a Field
void CIBAcquirerMessageData::GetFieldValue(DL_UINT16 /*[in]*/msgId,
		DL_UINT16 /*[in]*/fieldNum, /*[out]*/std::string& fieldValue, /*[out]*/
		DL_UINT16 & fieldLength) {
	RequestData[MSG_ID_TAG] = intToString(msgId, 4);

	m_dataContainer->SetDataInt(TAG_ACQ_M_MSG_ID, msgId);

//	DBGF_TRACE("GetFieldValue %d", fieldNum);
	switch (fieldNum) {
	case 1:
		GetField1Value(msgId, fieldValue, fieldLength);
		break;

	case 2:
		GetField2Value(msgId, fieldValue, fieldLength);
		break;

	case 3:
		GetField3Value(msgId, fieldValue, fieldLength);
		break;

	case 4:
		GetField4Value(msgId, fieldValue, fieldLength);
		break;
	case 5:
		GetField5Value(msgId, fieldValue, fieldLength);
		break;
	case 7:
		GetField7Value(msgId, fieldValue, fieldLength);
		break;

	case 11:
		GetField11Value(msgId, fieldValue, fieldLength);
		break;

	case 12:
		GetField12Value(msgId, fieldValue, fieldLength);
		break;
	case 13:
		GetField13Value(msgId, fieldValue, fieldLength);
		break;

	case 14:
		GetField14Value(msgId, fieldValue, fieldLength);
		break;

	case 18:
		GetField18Value(msgId, fieldValue, fieldLength);
		break;

	case 19:
		GetField19Value(msgId, fieldValue, fieldLength);
		break;

	case 22:
		GetField22Value(msgId, fieldValue, fieldLength);
		break;

	case 23:
		GetField23Value(msgId, fieldValue, fieldLength);
		break;

	case 24:
		GetField24Value(msgId, fieldValue, fieldLength);
		break;

	case 25:
		GetField25Value(msgId, fieldValue, fieldLength);
		break;

	case 30:
		GetField30Value(msgId, fieldValue, fieldLength);
		break;

	case 32:
		GetField32Value(msgId, fieldValue, fieldLength);
		break;

	case 35:
		GetField35Value(msgId, fieldValue, fieldLength);
		break;

	case 37:
		GetField37Value(msgId, fieldValue, fieldLength);
		break;

	case 38:
		GetField38Value(msgId, fieldValue, fieldLength);
		break;

	case 39:
		GetField39Value(msgId, fieldValue, fieldLength);
		break;

	case 41:
		GetField41Value(msgId, fieldValue, fieldLength);
		break;

	case 42:
		GetField42Value(msgId, fieldValue, fieldLength);
		break;

	case 48:
		GetField48Value(msgId, fieldValue, fieldLength);
		break;

	case 49:
		GetField49Value(msgId, fieldValue, fieldLength);
		break;

	case 50:
		GetField50Value(msgId, fieldValue, fieldLength);
		break;

	case 52:
		GetField52Value(msgId, fieldValue, fieldLength);
		break;

	case 54:
		GetField54Value(msgId, fieldValue, fieldLength);
		break;

	case 55:
		GetField55Value(msgId, fieldValue, fieldLength);
		break;

	case 56:
		GetField56Value(msgId, fieldValue, fieldLength);
		break;

	case 60:
		GetField60Value(msgId, fieldValue, fieldLength);
		break;

	case 62:
		GetField62Value(msgId, fieldValue, fieldLength);
		break;
	case 63:
		GetField63Value(msgId, fieldValue, fieldLength);
		break;
	case 64:
		GetField64Value(msgId, fieldValue, fieldLength);
		break;

	}

	DBGF_TRACE("GetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());
}

// set the value of a Field
void CIBAcquirerMessageData::SetFieldValue(DL_UINT16 /*[in]*/msgId,
		DL_UINT16 /*[in]*/fieldNum, std::string /*[in]*/fieldValue, /*[in]*/
		DL_UINT16 fieldLength) {
	ResponseData[MSG_ID_TAG] = intToString(msgId, 4);
	DBGF_TRACE("SetFieldValue %d", fieldNum);
	switch (fieldNum) {

	case 3:
		SetField3Value(msgId, fieldValue, fieldLength);
		break;

	case 4:
		SetField4Value(msgId, fieldValue, fieldLength);
		break;
	case 5:
		SetField5Value(msgId, fieldValue, fieldLength);
		break;
	case 7:
		SetField7Value(msgId, fieldValue, fieldLength);
		break;

	case 11:
		SetField11Value(msgId, fieldValue, fieldLength);
		break;

	case 12:
		SetField12Value(msgId, fieldValue, fieldLength);
		break;

	case 13:
		SetField13Value(msgId, fieldValue, fieldLength);
		break;

	case 14:
		SetField14Value(msgId, fieldValue, fieldLength);
		break;
	case 18:
		SetField18Value(msgId, fieldValue, fieldLength);
		break;

	case 19:
		SetField19Value(msgId, fieldValue, fieldLength);
		break;
	case 24:
		SetField24Value(msgId, fieldValue, fieldLength);
		break;
	case 32:
		SetField32Value(msgId, fieldValue, fieldLength);
		break;

	case 37:
		SetField37Value(msgId, fieldValue, fieldLength);
		break;

	case 38:
		SetField38Value(msgId, fieldValue, fieldLength);
		break;

	case 39:
		SetField39Value(msgId, fieldValue, fieldLength);
		break;

	case 41:
		SetField41Value(msgId, fieldValue, fieldLength);
		break;

	case 42:
		SetField42Value(msgId, fieldValue, fieldLength);
		break;

	case 44:
		SetField44Value(msgId, fieldValue, fieldLength);
		break;
	case 46:
		SetField46Value(msgId, fieldValue, fieldLength);
		break;

	case 50:
		SetField50Value(msgId, fieldValue, fieldLength);
		break;

	case 55:
		SetField55Value(msgId, fieldValue, fieldLength);
		break;
	case 56:
		SetField56Value(msgId, fieldValue, fieldLength);
		break;
	case 57:
		SetField57Value(msgId, fieldValue, fieldLength);
		break;
	case 58:
		SetField58Value(msgId, fieldValue, fieldLength);
		break;
	case 59:
		SetField59Value(msgId, fieldValue, fieldLength);
		break;
	case 60:
		SetField60Value(msgId, fieldValue, fieldLength);
		break;
	case 62:
		SetField62Value(msgId, fieldValue, fieldLength);
		break;
	case 64:
		SetField64Value(msgId, fieldValue, fieldLength);
		break;

	case 68:
		SetField68Value(msgId, fieldValue, fieldLength);
		break;

	case 70:
		SetField70Value(msgId, fieldValue, fieldLength);
		break;

	case 71:
		SetField71Value(msgId, fieldValue, fieldLength);
		break;

	case 72:
		SetField72Value(msgId, fieldValue, fieldLength);
		break;

	case 97:
		SetField97Value(msgId, fieldValue, fieldLength);
		break;

	case 101:
		SetField101Value(msgId, fieldValue, fieldLength);
		break;

	case 128:
		SetField128Value(msgId, fieldValue, fieldLength);
		break;
	}
}

int CIBAcquirerMessageData::GetProcessingCode(std::string &SProcCode) {
	int txnType = 0;
	unsigned char accountSelected = 0;

	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	//--Abdelazim--170825--defTrx=INSTALLMENT
	std::string defTrx = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX, defTrx);

	common::Amount cashAmt;
	m_dataContainer->GetDataAmount(TAG_TXN_CASHBACK_AMT, cashAmt);

	m_dataContainer->GetDataChar(TAG_TXN_ACCOUNT_TYPE, accountSelected);

	if (txnType == common::VOID) {
		m_dataContainer->GetDataInt(TAG_TXN_PARENT_TXN_TYPE, txnType);
		DBGF_TRACE("Parent Txn Type [%d]", txnType);
	}

	int index = 0;
	while (PROC_CODE[index].TxnType != TRANSACTION_END) {
		if ((txnType == PROC_CODE[index].TxnType)) {
			SProcCode = PROC_CODE[index].ProcCode;

//			if((unsigned long long)cashAmt > 0)
//				SProcCode.replace(0,2,"09");

			int Pos = SProcCode.find('x');

			switch (accountSelected) {
			case CREDIT:
				SProcCode.replace(Pos, 2, "30");
				break;
			case CHEQUE:
				SProcCode.replace(Pos, 2, "20");
				break;
			case SAVINGS:
				SProcCode.replace(Pos, 2, "10");
				break;
			default:
				SProcCode.replace(Pos, 2, "00");
				break;
			}
//--aelshal
			m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);

			if (txnType == common::PRE_AUTH) {
				SProcCode.replace(Pos, 2, "30");
				return SUCCESS;
			} else if (txnType == common::INSTALLMENT) {
				SProcCode.replace(Pos, 2, "20");
				return SUCCESS;
			} else if (txnType == common::VOID) {
				m_dataContainer->GetDataInt(TAG_TXN_PARENT_TXN_TYPE, txnType);

				if (common::PURCHASE == txnType) {
					SProcCode[1] = '2';
				} else if (txnType == common::INSTALLMENT) {
					//SProcCode.replace(Pos,2,"22");
					SProcCode[1] = '2';
					SProcCode[2] = '2';
				} else {
					SProcCode[1] = '2';
				}
			}

			int msgId;
			m_dataContainer->GetDataInt(TAG_ACQ_M_MSG_ID, msgId);
			if( (defTrx == "1")&& (common::REFUND==txnType))
			{
				SProcCode[2] = '2';
			}

			return SUCCESS;
		}
		index++;
	}
	ERROR_RETURN(ACQ_PROC_CODE_NOT_SUPPORTED_ERROR);
}

void CIBAcquirerMessageData::GetField1Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = m_messageParams->SecondaryBitmap;
	fieldLength = m_messageParams->SecondaryBitmap.length();
	RequestData[FIELD_1_TAG] = fieldValue;
}

void CIBAcquirerMessageData::GetField2Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;

	int txnType = common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	if (txnType == common::DCC) {
		std::string pan = "";
		m_dataContainer->GetDataString(TAG_CARD_PAN, pan);
		fieldValue = pan.substr(0, 11);
		fieldLength = fieldValue.length();
		RequestData[FIELD_2_TAG] = fieldValue;
	} else {
		int cardEntryMode = 0;

		m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

		int type = common::UNDEFINED;

		m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, type);
		if ((cardEntryMode == card::ICard::MANUAL && type == common::PURCHASE)
				|| (type != common::PURCHASE)) {
			m_dataContainer->GetDataString(TAG_CARD_PAN, fieldValue);
			fieldLength = fieldValue.length();
			RequestData[FIELD_2_TAG] = fieldValue;
		} else if (msgId == 320 || msgId == 220) {
			m_dataContainer->GetDataString(TAG_CARD_PAN, fieldValue);
			fieldLength = fieldValue.length();
			RequestData[FIELD_2_TAG] = fieldValue;
		}

	}
}

int CIBAcquirerMessageData::GetField3Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int Result;
	fieldValue.clear();
	fieldLength = 0;

	if ((Result = GetProcessingCode(fieldValue)) != SUCCESS)
		ERROR_RETURN(Result);

	fieldLength = fieldValue.length();
	RequestData[FIELD_3_TAG] = fieldValue;

//	DBGF_TRACE("fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

	return SUCCESS;
}

void CIBAcquirerMessageData::GetField4Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int txnType = common::UNDEFINED;
	stringstream strm;
	fieldValue = "";
	fieldLength = 0;
	common::Amount txnAmt;
	// DBGF_TRACE("elshal");

	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	int isDCC = 0;
	m_dataContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
	if (isDCC == 1) {
		m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_DCC_AMT, txnAmt);
	} else {
		m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
	}

	/*	std::string issuerName="";
	 m_dataContainer->GetDataString(TAG_CARD_ISSUER_NAME, issuerName);
	 if(issuerName == "AMEX"){
	 unsigned long long lamt =0;
	 txnAmt.GetValue(lamt);
	 lamt *=10;
	 txnAmt.SetValue(std::to_string(lamt));
	 }*/

	if ((!txnAmt.GetValue().empty()) && (txnType != common::CANCELLATION))
		strm << setfill('0') << setw(12) << std::right << txnAmt.GetValue();
	else
		strm << setfill('0') << setw(12) << std::right << 0;

	fieldValue = strm.str().c_str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_4_TAG] = fieldValue;

	//DBGF_TRACE("elshal fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	//DBGF_TRACE("elshal amount %d  amountValue : %s", fieldLength, txnAmt.GetValue());
}

void CIBAcquirerMessageData::GetField5Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {

	int isDCC = 0;
	m_dataContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
	if (isDCC == 1) {
		fieldValue = "";
		fieldLength = 0;

		int txnType = common::UNDEFINED;
		stringstream strm;
		common::Amount txnAmt;

		m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
		m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
		if ((!txnAmt.GetValue().empty()) && (txnType != common::CANCELLATION))
			strm << setfill('0') << setw(12) << std::right << txnAmt.GetValue();
		else
			strm << setfill('0') << setw(12) << std::right << 0;

		fieldValue = strm.str().c_str();
		fieldLength = fieldValue.length();
		RequestData[FIELD_5_TAG] = fieldValue;

	}

	//DBGF_TRACE("elshal fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	//DBGF_TRACE("elshal amount %d  amountValue : %s", fieldLength, txnAmt.GetValue());
}

void CIBAcquirerMessageData::GetField7Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	char buffer[10 + 1] = { 0 };
	struct tm UMTDateAndTime = { 0 };

	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	assert(dateTime != NULL);

	dateTime->tm_mon += 1;
	dateTime->tm_year += 1900;

	DBGF_TRACE("Month:%d Day:%d Hour:%d Min:%d Sec:%d", dateTime->tm_mon,
			dateTime->tm_mday, dateTime->tm_hour, dateTime->tm_min,
			dateTime->tm_sec);

	ConvertToUMTDate(*dateTime, UMTDateAndTime);
	// UMT date and time
	sprintf(buffer, "%02d%02d%02d%02d%02d", UMTDateAndTime.tm_mon,
			UMTDateAndTime.tm_mday, UMTDateAndTime.tm_hour,
			UMTDateAndTime.tm_min, UMTDateAndTime.tm_sec);

	fieldValue.clear();
	fieldValue.append(buffer);
	fieldLength = fieldValue.length();
	RequestData[FIELD_7_TAG] = fieldValue;

	m_dataContainer->SetDateTime(TAG_ACQ_TX_DATE_TIME, UMTDateAndTime); // transmission date and time

//	DBGF_TRACE("GetField7Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void CIBAcquirerMessageData::GetField11Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	long stan = 0;
	stringstream strm;
	if (m_dataContainer->GetDataLong(TAG_ACQ_M_STAN, stan)
			== transaction::TAG_FOUND)
		strm << setfill('0') << setw(6) << std::right << stan;

	fieldValue.clear();
	fieldValue = strm.str().c_str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_11_TAG] = fieldValue;

//	DBGF_TRACE("GetField11Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField12Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {

	int isVoid = 0;
	m_dataContainer->GetDataInt(TAG_TXN_IS_VOID, isVoid); // Local transaction date and time
	if (isVoid == 1) {
		m_dataContainer->GetDataString(TAG_TXN_FIELD_12, fieldValue); // Local transaction date and time
	} else {
		std::ostringstream stream;
		fieldValue.clear();

		DBGF_TRACE("GetField12Value");
		struct tm txndateTime = { 0 };

		DBGF_TRACE("Initial txndateTime yyyy-mm-dd %d-%d-%d hh:MM:ss %d:%d:%d",
				txndateTime.tm_year, txndateTime.tm_mon, txndateTime.tm_mday,
				txndateTime.tm_hour, txndateTime.tm_min, txndateTime.tm_sec);

		m_dataContainer->GetDateTime(TAG_TXN_DATE_TIME, txndateTime); // Local transaction date and time

		DBGF_TRACE("Received txndateTime yyyy-mm-dd %d-%d-%d hh:MM:ss %d:%d:%d",
				txndateTime.tm_year, txndateTime.tm_mon, txndateTime.tm_mday,
				txndateTime.tm_hour, txndateTime.tm_min, txndateTime.tm_sec);

		//stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_year%100;
		//stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_mon + 1;
		//stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_mday;
		stream << std::setw(2) << std::setfill('0') << std::right
				<< txndateTime.tm_hour;
		stream << std::setw(2) << std::setfill('0') << std::right
				<< txndateTime.tm_min;
		stream << std::setw(2) << std::setfill('0') << std::right
				<< txndateTime.tm_sec;

		DBGF_TRACE("formated with sstream %s", stream.str().c_str());
		//	DBGF_TRACE("use hardcoded 155959 for now");
		fieldValue = stream.str();

	}

	fieldLength = fieldValue.length();

	RequestData[FIELD_12_TAG] = fieldValue;

	DBGF_TRACE("GetField12Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());

}
void CIBAcquirerMessageData::GetField13Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int isVoid = 0;
	m_dataContainer->GetDataInt(TAG_TXN_IS_VOID, isVoid);// Local transaction date and time
	if (isVoid == 1) {
		m_dataContainer->GetDataString(TAG_TXN_FIELD_13, fieldValue);// Local transaction date and time
	} else {
		std::ostringstream stream;
		fieldValue.clear();

		DBGF_TRACE("GetField13Value");
		struct tm txndateTime = { 0 };

		m_dataContainer->GetDateTime(TAG_TXN_DATE_TIME, txndateTime);// Local transaction date and time

		stream << std::setw(2) << std::setfill('0') << std::right
				<< txndateTime.tm_mon + 1;
		stream << std::setw(2) << std::setfill('0') << std::right
				<< txndateTime.tm_mday;
		//stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_year%100;

		DBGF_TRACE("formated with sstream %s", stream.str().c_str());

		fieldValue = stream.str();

	}
	fieldLength = fieldValue.length();

	RequestData[FIELD_13_TAG] = fieldValue;

	DBGF_TRACE("GetField13Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}
void CIBAcquirerMessageData::GetField14Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int cardEntryMode = 0;
	fieldValue = "";
	fieldLength = 0;

	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

	int type = common::UNDEFINED;

	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, type);
	if ((cardEntryMode == card::ICard::MANUAL/* && type == common::PURCHASE*/)
			|| (type != common::PURCHASE) || msgId == 320) {
		m_dataContainer->GetDataString(TAG_CARD_EXPIRY_DATE, fieldValue);
		fieldLength = fieldValue.length();
		RequestData[FIELD_14_TAG] = fieldValue;
	}
}

void CIBAcquirerMessageData::GetField18Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = m_configParams.businessDayTerminal;
	fieldLength = fieldValue.length();

	RequestData[FIELD_18_TAG] = fieldValue;

//	DBGF_TRACE("GetField18Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField19Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;

	fieldValue = m_configParams.nii;
	fieldLength = fieldValue.length();

	RequestData[FIELD_19_TAG] = fieldValue;

//	DBGF_TRACE("GetField19Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void CIBAcquirerMessageData::GetField22Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	long transactionInfo = 0;
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	int len;
	std::string str = "";
	unsigned char pinStatus;
	fieldLength = cardEntryMode = pinStatus = len = 0;
	transaction::GenericDataContainer txnData = *m_dataContainer;

	txnData.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	txnData.GetDataChar(TAG_TXN_PIN_STATUS, pinStatus);
	txnData.GetDataLong(TAG_TXN_INFO, transactionInfo);

	if (cardEntryMode == card::ICard::CONTACT)
		str.append("051");
	else if (cardEntryMode == card::ICard::CTLS) {
		long txnInfo = 0;
		txnData.GetDataLong(TAG_TXN_INFO, txnInfo);
		if (txnInfo & TXN_INFO_CTLS_MSD) {
			str.append("911");
		} else {
			str.append("071");
		}
	}

	else if (cardEntryMode == card::ICard::MSR) {
		std::string serviceCode;
		txnData.GetDataString(TAG_CARD_SERVICE_CODE, serviceCode);
		if ((serviceCode.at(0) & card::ICard::crInternationalInterchangeWithChip)
				|| (serviceCode.at(0)
						& card::ICard::crNationalInterchangeExceptBilateralWithChip)) {
			str.append("801");

		} else if ((serviceCode.at(0) & card::ICard::crInternationalInterchange)) {
			str.append("021");
		} else

			str.append("001");
	}

	else if (cardEntryMode == card::ICard::MANUAL)
		str.append("011");
	else
		str.append("001");

	fieldValue.clear();
	fieldValue.append(str);
	fieldLength = str.size();
	RequestData[FIELD_22_TAG] = fieldValue;
	DBGF_TRACE("GetField12Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());

}

void CIBAcquirerMessageData::GetField23Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;
	stringstream strm;
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	transaction::GenericDataContainer txnData = *m_dataContainer;

	std::string txnID = "";
	txnData.GetDataString(TAG_TXN_PARENT_ID, txnID);
	if (!txnID.empty()) {
		DBGF_TRACE("Parent Txn ID [%s]", txnID.c_str());
		std::map < std::string, std::string > txnReference;
		txnReference[TAG_TXN_ID] = txnID;
		int totalCount = 0;
		int result = m_journalReference->GetTxn(txnReference, txnData,
				totalCount);
	}

	long txnInfo = 0;
	txnData.GetDataLong(TAG_TXN_INFO, txnInfo);

	if ((txnInfo & TXN_INFO_EARLY_EMV) || (txnInfo & TXN_INFO_CTLS_MSD))
		return;

	txnData.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

	if ((cardEntryMode != card::ICard::CONTACT)
			&& (cardEntryMode != card::ICard::CTLS))
		return;

	if (txnData.GetDataBinary(TAG_CARD_5F34_PAN_SEQ_NO, fieldValue)
			== transaction::TAG_NOTFOUND)
		return;

	uint64_t value = 0L;
	utility::bcd::bcd_to_int((const unsigned char *) fieldValue.c_str(), 1,
			value);
	strm << std::setw(3) << std::setfill('0') << std::right << (int) value;

	fieldValue.clear();
	fieldValue = strm.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_23_TAG] = fieldValue;

//	DBGF_TRACE("GetField23Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void CIBAcquirerMessageData::GetField24Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	/*	int txnType;
	 m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE,txnType);
	 std::string authCode;
	 m_dataContainer->GetDataString(TAG_ACQ_M_AUTH_CODE,authCode);
	 long txnInfo;
	 m_dataContainer->GetDataLong(TAG_TXN_INFO,txnInfo);
	 fieldValue = "";

	 if(txnType == common::VOUCHER_ENTRY_PURCHASE || txnType == common::VOUCHER_ENTRY_REFUND )
	 {
	 if(authCode.length()==0)
	 fieldValue = "211";
	 else
	 fieldValue = "210";
	 }

	 if(txnInfo & TXN_INFO_EFB_APPROVED)
	 {
	 if(authCode.length()==0)
	 fieldValue = "201";
	 else
	 fieldValue = "200";
	 }

	 fieldLength = fieldValue.length();
	 //	DBGF_TRACE("GetField24Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	 * */

	fieldValue = "";
	fieldLength = 0;

	fieldValue = m_configParams.nii;
	fieldLength = fieldValue.length();

	RequestData[FIELD_24_TAG] = fieldValue;
	DBGF_TRACE("GetField24Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField25Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;

	long txnInfo = 0L;
	m_dataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
	/*if (!(txnInfo & TXN_INFO_CARD_FALLBACK_CT))
	 {
	 return;
	 }*/

	int txnType = common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	if (txnType == common::PRE_AUTH)
		fieldValue = "06";
	else
		fieldValue = "00";
	fieldLength = fieldValue.length();
	RequestData[FIELD_25_TAG] = fieldValue;

	DBGF_TRACE("GetField25Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());

}

void CIBAcquirerMessageData::GetField30Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue.clear();
	stringstream strm;

	int txnType = UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);

	common::Amount originalAmt;
	switch (txnType) {
	case COMPLETION:
		m_dataContainer->GetDataAmount(TAG_TXN_PARENT_TOTAL_AMT, originalAmt);
		strm << std::setw(12) << std::setfill('0') << std::right
				<< originalAmt.GetValue() << std::setw(12) << std::setfill('0')
				<< std::right << fieldValue;
		break;

	case TIP_ADJUST:
	case CANCELLATION:
		m_dataContainer->GetDataAmount(TAG_TXN_BASE_AMT, originalAmt);
		strm << std::setw(12) << std::setfill('0') << std::right
				<< originalAmt.GetValue() << std::setw(12) << std::setfill('0')
				<< std::right << fieldValue;
		break;
	}

	fieldValue = strm.str();
	RequestData[FIELD_30_TAG] = fieldValue;
	fieldLength = fieldValue.length();
//    DBGF_TRACE("GetField30Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void CIBAcquirerMessageData::GetField32Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {

	fieldValue.clear();
	fieldValue = m_configParams.aiic;
	fieldLength = fieldValue.length();
	RequestData[FIELD_32_TAG] = fieldValue;
	m_dataContainer->SetDataString(TAG_ACQ_M_AIIC, fieldValue);

//	DBGF_TRACE("GetField32Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField35Value(DL_UINT16 msgId,
		std::string& fieldValue, DL_UINT16& fieldLength) {
	int length = 0;
	int cardEntryMode = 0;
	fieldValue = "";
	fieldLength = 0;

	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if ((cardEntryMode == card::ICard::MSR)
			|| (cardEntryMode == card::ICard::CONTACT)
			|| (cardEntryMode == card::ICard::CTLS)) {
		m_dataContainer->GetDataString(TAG_CARD_TRACK2_DATA, fieldValue);
		m_dataContainer->GetDataInt(TAG_CARD_TRACK2_LENGTH, length);
		fieldLength = length;
		if (fieldLength > 37) {
			fieldLength = 37;
			fieldValue[37] = '\0';
		}
		RequestData[FIELD_35_TAG] = fieldValue;
	}

//	DBGF_TRACE("GetField35Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField37Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;

	int txnType = common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	if (txnType == common::DCC) {
		if ((transaction::TAG_FOUND
				== m_dataContainer->GetDataString(TAG_ACQ_M_RRN, fieldValue))
				&& (fieldValue.length() > 0)) {
			utility::replaceStringInPlace(fieldValue, " ", "");
			stringstream strm;
			strm << std::setw(6) << std::setfill('0') << std::right
					<< fieldValue.c_str();
			strm << std::setw(6) << std::setfill(' ') << std::left;
			fieldValue.clear();
			fieldValue = strm.str();
			fieldLength = fieldValue.length();

			RequestData[FIELD_37_TAG] = fieldValue;
		}
	}else if (common::REFUND == txnType && msgId == 200)
	{
		if ((transaction::TAG_FOUND== m_dataContainer->GetDataString(TAG_TXN_REF_NUM, fieldValue))
				&& (fieldValue.length() > 0)) {
			utility::replaceStringInPlace(fieldValue, " ", "");
			stringstream strm;
			strm << std::setw(12) << std::setfill('0') << std::right
					<< fieldValue.c_str();
			fieldValue.clear();
			fieldValue = strm.str();
			fieldLength = fieldValue.length();

			RequestData[FIELD_37_TAG] = fieldValue;
		}
	}

	else {
		if ((transaction::TAG_FOUND
				== m_dataContainer->GetDataString(TAG_ACQ_M_RRN, fieldValue))
				&& (fieldValue.length() > 0)) {
			utility::replaceStringInPlace(fieldValue, " ", "");
			stringstream strm;
			strm << std::setw(12) << std::setfill('0') << std::right
					<< fieldValue.c_str();
			fieldValue.clear();
			fieldValue = strm.str();
			fieldLength = fieldValue.length();

			RequestData[FIELD_37_TAG] = fieldValue;
		}
	}

	DBGF_TRACE("GetField37Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField38Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;

	//if((/*transaction::TAG_FOUND == */m_dataContainer->GetDataString(TAG_ACQ_M_AUTH_CODE, fieldValue)) /*&& (fieldValue.length() > 0)*/)
	{
		m_dataContainer->GetDataString(TAG_ACQ_M_AUTH_CODE, fieldValue);
		stringstream strm;
		strm << std::setw(6) << std::setfill('0') << std::right
				<< fieldValue.c_str();

		fieldValue.clear();
		fieldValue = strm.str();
		fieldLength = fieldValue.length();

		RequestData[FIELD_38_TAG] = fieldValue;
	}
	DBGF_TRACE("GetField38Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField39Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;
	m_dataContainer->GetDataString(TAG_TXN_DE39_DATA, fieldValue);
	fieldLength = fieldValue.length();

	RequestData[FIELD_39_TAG] = fieldValue;

//    DBGF_TRACE("GetField39Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField41Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue.clear();
	m_dataContainer->GetDataString(TAG_ACQ_M_TID, fieldValue);
	if (fieldValue.length() == 0) {
		DBGF_TRACE("Cannot get TID. use 12345678");
		fieldValue = "12345678";
	}
	fieldLength = fieldValue.length();
	RequestData[FIELD_41_TAG] = fieldValue;

//	DBGF_TRACE("GetField41Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField42Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue.clear();
	m_dataContainer->GetDataString(TAG_ACQ_M_MID, fieldValue);

	int txnType = common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	//if(txnType == common::DCC){
	stringstream strm;
	strm << std::setw(15) << std::setfill(' ') << std::left << fieldValue;
	fieldValue = "";
	fieldValue = strm.str();
	/*}
	 else{
	 //Forcefully set fixed length

	 fieldValue.resize(15);
	 }*/

	fieldLength = fieldValue.length();
	RequestData[FIELD_42_TAG] = fieldValue;
//	DBGF_TRACE("GetField42Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField48Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int txnType = common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	if (txnType == common::DCC) {
		fieldValue = "";
		fieldLength = 0;
		config::IConfigProvider* configProvider =
				AppComponents::getInstance()->getConfig();
		if (!configProvider) {
			DBGF_TRACE("Instance of configManager is not available");
			return;
		}

		if ((configProvider->get(config::CONFIG_ACQUIRER_ACQUIRER_NAME,
				fieldValue) == true) && (fieldValue != "NA")) {
			fieldLength = fieldValue.length();
			RequestData[FIELD_48_TAG] = fieldValue;
		}
	} else {
		std::string cvm = "0000", temp, password;
		std::string extTxnType = "9999", cvvReasonVal = "00";
		std::string userIdTagHeader = "000102", pswdTagHeader = "000202";
		std::stringstream strm;
		int txnType = 0, cvvReason = 0, userId = 0;
		int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
		bool sendUserId = false, sendPassword = false;

		m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
		m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

		if (m_dataContainer->GetDataInt(TAG_TXN_USER_ID, userId)
				== transaction::TAG_FOUND) {
			//		cMgr->get(config::CONFIG_USER_MANAGEMENT_SEND_UID, sendUserId);
			//		cMgr->get(config::CONFIG_USER_MANAGEMENT_HOST_PASSWORD_VALIDATION, sendPassword);
			sendUserId = (sendPassword ? true : sendUserId);
		}

		// Send DE48 only for manual entry or merchant deposit or if user processing is enabled
		if (!((cardEntryMode == card::ICard::MANUAL)
				|| (txnType == common::MERCHANT_DEPOSIT) || sendUserId))
			return;

		if (m_dataContainer->GetDataString(TAG_CARD_CVV, cvm)
				!= transaction::TAG_FOUND)
			cvvReasonVal = "00";
		else if (m_dataContainer->GetDataInt(TAG_CARD_CVV_BYPASS_REASON,
				cvvReason) == transaction::TAG_FOUND) {
			DBGF_TRACE("GetField48Value cvvReason %d ", cvvReason);
			if (cvvReason == card::ICard::CVV_REASON_UNDEFINED
					|| cvvReason == card::ICard::CVV_NOT_PROVIDED)
				cvvReasonVal = "00";
			else if (cvvReason == card::ICard::CVV_NOT_READABLE)
				cvvReasonVal = "02";
			else if (cvvReason == card::ICard::CVV_NOT_ON_CARD)
				cvvReasonVal = "09";
			else
				cvvReasonVal = "01";
		} else if (cardEntryMode == card::ICard::MANUAL)
			cvvReasonVal = "01";

		m_dataContainer->GetDataString(TAG_CARD_CVV, cvm);
		fieldValue.append("                   ");
		fieldValue.append("00");

		strm << std::setw(4) << std::setfill('0') << std::right << cvm;
		temp.clear();
		utility::bcd::string_to_bcd(strm.str(), temp, 2);
		fieldValue.append(temp);

		temp.clear();
		utility::bcd::string_to_bcd(cvvReasonVal, temp, 1);
		fieldValue.append(temp);

		if (txnType == common::MERCHANT_DEPOSIT)
			extTxnType = "9000";

		temp.clear();
		utility::bcd::string_to_bcd(extTxnType, temp, 2);
		fieldValue.append(temp);

		// Add user id and password
		if (sendUserId) {
			temp.clear();
			utility::bcd::string_to_bcd(userIdTagHeader, temp, 3);
			fieldValue.append(temp);

			strm.str(std::string());
			strm << std::setw(4) << std::setfill('0') << std::right << userId;

			temp.clear();
			utility::bcd::string_to_bcd(strm.str(), temp, 2);
			fieldValue.append(temp);
		}

#if 0
		if(sendPassword)
		{
			password = m_configParams.password;
			if(password != NULL)
			{
				temp.clear();
				utility::bcd::string_to_bcd(pswdTagHeader, temp, 3);
				fieldValue.append(temp);

				temp.clear();
				utility::bcd::string_to_bcd(password, temp, 2);
				fieldValue.append(temp);
			}
		}
#endif

		fieldLength = fieldValue.length();
		RequestData[FIELD_48_TAG] = fieldValue;

		//	DBGF_TRACE("GetField48Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	}

}

void CIBAcquirerMessageData::GetField49Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int isDCC = 0;
	m_dataContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
	if (isDCC == 1) {
		fieldValue.clear();
		int type = 0;
		m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, type);
		//if(type == common::PURCHASE){
		m_dataContainer->GetDataString(TAG_TXN_DCC_CURRENCY_CODE, fieldValue);
		/*}else{
		 fieldValue = m_configParams.currencyCode;
		 }*/
		fieldLength = fieldValue.length();
		RequestData[FIELD_49_TAG] = fieldValue;
	}

//    DBGF_TRACE("GetField49Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField50Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
#if 0
	fieldValue = m_configParams.currencyCode;
	fieldLength = fieldValue.length();
#endif

	int isDCC = 0;
	m_dataContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
	if (isDCC == 1) {
		fieldValue.clear();
		fieldValue = m_configParams.currencyCode;
		fieldLength = fieldValue.length();
		RequestData[FIELD_50_TAG] = fieldValue;
	}

}

void CIBAcquirerMessageData::GetField52Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	long txnInfo = 0L;
	m_dataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

	if (!(txnInfo & TXN_INFO_CVM_ONLINE_PIN)) {
		DBGF_TRACE("GetField52Value:No online PIN [%08X]", txnInfo);
		return;
	}
//--HSHM--071117-- we no longer use ADK-SEC
//	com_verifone_seccmd::PINBlockParams pinBlockPara;
//	com_verifone_seccmd::PropData       propData;
//	com_verifone_seccmd::EncPINBlock    pinBlock;
//    unsigned char PropData[FILENAME_SIZE] = {0};
//    unsigned char Stan[STAN_SIZE+1] = {0};
//    uint8_t PinBlock[8] = {0};
//	stringstream strm;
//	string pan;
//	common::Amount txnAmt;
//    uint8_t errCode = 0;
//    long stan = 0L;
//	int result, len;
//
//    memset(&pinBlockPara, 0x00, sizeof(pinBlockPara));
//    memset(&propData, 0x00, sizeof(propData));
//    memset(&pinBlock, 0x00, sizeof(pinBlock));
//
//    m_dataContainer->GetDataString(TAG_CARD_PAN, pan);
//	m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
//    m_dataContainer->GetDataLong(TAG_ACQ_M_STAN, stan);
//    pinBlockPara.PinBlockFormat = 0;
//    pinBlockPara.pPAN  = (u_char *)pan.c_str();
//
//	strm << setfill('0') << setw(12) << std::right << txnAmt.GetValue();
//    utility::bcd::ascii_to_hex_buffer((unsigned char *)strm.str().c_str(), pinBlockPara.TransAmount, &len);
//
//    strm.clear();
//    strm.str(std::string());
//    strm << setfill('0') << setw(6) << std::right << stan;
//
//    // Using extra char buffer as stringstream is be behaving odd.
//    pinBlockPara.pSTAN = (u_char *)Stan;
//    strcpy((char *)Stan,strm.str().c_str());
//
//    pinBlock.ucPINBlockLen = 8;
//    pinBlock.pPINBlock = PinBlock;
//
//    result = Sec_RetrieveEncryptedPIN( HostID, &pinBlockPara, 1, propData, &pinBlock, &errCode, SC_APITimeOut );
//	if(result != 0 || errCode != 0)
//	{
//        DBGF_TRACE("Sec_RetrieveEncryptedPIN Failed result:%d ErrCode:%d, ucPINBlockLen: %d", result, errCode, pinBlock.ucPINBlockLen);
//        pinBlock.ucPINBlockLen = 0;
//	}
//
//	fieldValue.append((char *)pinBlock.pPINBlock, pinBlock.ucPINBlockLen);
//	fieldLength = pinBlock.ucPINBlockLen;

	string strPinBlock;
	char pinBlock[9];
	int len = 0;
	memset(pinBlock, 0, sizeof(pinBlock));
	if (transaction::TAG_NOTFOUND
			== m_dataContainer->GetDataString(TAG_CARD_ONLINE_PIN_BLOCK,
					strPinBlock)) {
		DBGF_TRACE("TAG_CARD_ONLINE_PIN_BLOCK:Not found online PIN");
		return;
	}
	utility::bcd::ascii_to_hex_buffer((unsigned char *) strPinBlock.c_str(),
			(unsigned char *) pinBlock, &len);
	DBGF_TRACE("strPinBlock:%s  (len):%d", strPinBlock.c_str(), len);
	DBGF_TRACE("pinBlock:%X%X%X%X%X%X%X%X", pinBlock[0], pinBlock[1],
			pinBlock[2], pinBlock[3], pinBlock[4], pinBlock[5], pinBlock[6],
			pinBlock[7]);
	fieldValue.append((char *) pinBlock, len);
	fieldLength = len;
	RequestData[FIELD_52_TAG] = fieldValue;
}

//TODO: Need to remove char buffers.
void CIBAcquirerMessageData::GetField54Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
#if 0
	long txnInfo;
	unsigned char accountSelected, additionalAmount[20], amountSign = 'D';
	std::stringstream strm;
	int currencyCode, cardType = 0;
	fieldValue = "";
	fieldLength = currencyCode = accountSelected = 0;
	txnInfo = 0L;

	common::Amount cashAmt;
	m_dataContainer->GetDataAmount(TAG_TXN_CASHBACK_AMT, cashAmt);

	common::Amount tipAmt;
	m_dataContainer->GetDataAmount(TAG_TXN_TIP_AMOUNT, tipAmt);

	m_dataContainer->GetDataChar(TAG_TXN_ACCOUNT_TYPE, accountSelected);
	m_dataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
	currencyCode = m_configParams.currencyCode;

	if(accountSelected == CREDIT)
	strm << "30";
	else if(accountSelected == CHEQUE)
	strm << "20";
	else if(accountSelected == SAVINGS)
	strm << "10";
	else
	strm << "00";
	strm << "40";
	strm << std::setw(3) << std::setfill('0') << std::right << currencyCode;
	DBGF_TRACE("inside GetField54Value");
	m_dataContainer->GetDataInt(TAG_CARD_CARD_TYPE, cardType);

	if(cardType == common::CREDIT_CARD)
	amountSign = 'C';

	strm << setw(1) << std::hex << amountSign;
	if((unsigned long long)cashAmt > 0L)
	strm << setw(12) << std::setfill('0') << std::dec << std::right << cashAmt.GetValue();
	else if(((unsigned long long)tipAmt > 0) && (TXN_INFO_TIP_ADJUSTED & txnInfo))
	strm << setw(12) << std::setfill('0') << std::dec << std::right << tipAmt.GetValue();
	else
	return;

	fieldValue = strm.str().c_str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_54_TAG] = fieldValue;

	DBGF_TRACE("GetField54Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
#endif
}

int CIBAcquirerMessageData::DeserializeSchemeAdditionalTags(
		transaction::GenericDataContainer & txnData) {
#if 0
	std::string tlv;
	if (txnData.GetDataBinary(TAG_CARD_SCHEME_ADD_TLV, tlv) == transaction::TAG_NOTFOUND)
	{
		return SUCCESS;
	}

	printHexLog((unsigned char *)tlv.c_str(), tlv.length());

	unsigned short i = 0;
	size_t tlvLength = tlv.length();
	std::string tagTemp;
	for (; (tlv[i] != 0x00) && (i < tlvLength); )
	{
		unsigned char c = (unsigned char )tlv[i++];
		tagTemp.append((const char *)&c, 1);
		if ((c & 0x1F) != 0x1F)
		{
			if (tlv[i] > 0)
			{
				printHexLog((unsigned char *)&tlv[i - tagTemp.length()], (short int)tlv[i] + 1 + tagTemp.length());
				txnData.SetDataBinary(tagTemp, tlv[i], (const char *)&tlv[i+1]);
			}

			i += (1 + tlv[i]);
			tagTemp.clear();
		}
	}

#endif
	return SUCCESS;
}

std::vector<std::string> CIBAcquirerMessageData::InitializeTagListCtls(
		transaction::GenericDataContainer & txnData) {
	std::string mandateTagArray;
	std::string issuerName = "";
	txnData.GetDataString(TAG_CARD_ISSUER_NAME, issuerName);
	DBGF_TRACE("Issuer Name : %s", issuerName.c_str());
	if (issuerName == "VISA") {
		mandateTagArray ="\x5F\x2A\x82\x84\x95\x9A\x9C\x9F\x02\x9F\x03\x9F\x09\x9F\x10\x9F\x1A\x9F\x26\x9F\x27"
							"\x9F\x33\x9F\x34\x9F\x35\x9F\x36\x9F\x37\x9F\x6E\x5F\x34" ;
	}
	else
	{
		mandateTagArray =
				// "\x9F\x02\x9F\x03\x82\x9F\x36\x9F\x26\x9F\x27\x9F\x34\x9F\x1E"
				//"\x9F\x09\x9F\x33\x9F\x1A\x95\x5F\x2A\x9A\x9F\x37\x9C\x9F\x10\x9F\x35\x84\x9F\x6E\x5F\x34"
				"\x5F\x2A\x82\x84\x95\x9A\x9C\x9F\x02\x9F\x03\x9F\x09\x9F\x10\x9F\x1A\x9F\x26\x9F\x27"
				"\x9F\x33\x9F\x34\x9F\x35\x9F\x36\x9F\x37\x9F\x6E\x9F\x1E\x5F\x34" ;
	}
	std::string addMandateTagArrayHex;
	std::string tagArray;

	tagArray=mandateTagArray;//.assign( mandateTagArray),sizeof(mandateTagArray) - 1); // To eliminate null size is reduced by 1

	if (txnData.GetDataBinary(TAG_CARD_SCHEME_ADD_TAG, addMandateTagArrayHex)
			== transaction::TAG_FOUND) {
		tagArray.append(addMandateTagArrayHex);
	}

	std::string tagTemp;
	std::vector < std::string > tagList = std::vector<std::string>();

	for (unsigned int i = 0; i < tagArray.length(); i++) {
		unsigned char c = (unsigned char) tagArray[i];
		tagTemp.append((const char *) &c, 1);
		if ((c & 0x1F) != 0x1F) {
			if (std::find(tagList.begin(), tagList.end(), tagTemp)
					== tagList.end()) // Removing the duplicate entry
					{
				tagList.push_back(tagTemp);
			}
			tagTemp.clear();
		}
	}

	return tagList;
}

std::vector<std::string> CIBAcquirerMessageData::InitializeMandateTagList(
		transaction::GenericDataContainer & txnData) {

	std::vector < std::string > tagList2 = std::vector<std::string>();
	std::string issuerName = "";
	txnData.GetDataString(TAG_CARD_ISSUER_NAME, issuerName);
	/*if(issuerName == "VISA"){
	 tagList2.push_back(TAG_CARD_5F2A_TRANS_CURRENCY);
	 tagList2.push_back(TAG_CARD_82_AIP);
	 tagList2.push_back(TAG_CARD_84_DEDICATED_FILE_NAME);
	 tagList2.push_back(TAG_CARD_95_TVR);
	 tagList2.push_back(TAG_CARD_9A_DATE);
	 tagList2.push_back(TAG_CARD_9C_TRANS_TYPE);
	 tagList2.push_back(TAG_CARD_9F02_TXN_AMOUNT);
	 tagList2.push_back(TAG_CARD_9F03_TXN_ADD_AMOUNT);
	 //tagList2.push_back(TAG_CARD_9F09_VERSION_NUMBER);
	 tagList2.push_back(TAG_CARD_9F10_ISS_APPL_DATA);
	 tagList2.push_back(TAG_CARD_9F1A_TERM_COUNTRY_CODE);
	 tagList2.push_back(TAG_CARD_9F1E_IFD_NUMBER);
	 tagList2.push_back(TAG_CARD_9F26_CRYPTOGRAM);
	 tagList2.push_back(TAG_CARD_9F27_CID);
	 tagList2.push_back(TAG_CARD_9F33_TERM_CAPABILITY);
	 tagList2.push_back(TAG_CARD_9F34_CVM_RES);

	 tagList2.push_back(TAG_CARD_9F36_ATC);
	 tagList2.push_back(TAG_CARD_9F37_RANDOM_NUMBER);
	 //tagList2.push_back(TAG_CARD_9F41_TRANS_COUNT);
	 //tagList2.push_back(TAG_CARD_9F53_MER_CATECORY_CODE);

	 //tagList2.push_back(TAG_CARD_9F1E_IFD_NUMBER);
	 tagList2.push_back(TAG_CARD_5F34_PAN_SEQ_NO);
	 }else{*/

	int txnType = 0;
	txnData.GetDataInt(TAG_TXN_IS_VOID, txnType);
	tagList2.push_back(TAG_CARD_5F2A_TRANS_CURRENCY);
	tagList2.push_back(TAG_CARD_82_AIP);
	if (txnType != 1)
		tagList2.push_back(TAG_CARD_84_DEDICATED_FILE_NAME);
	tagList2.push_back(TAG_CARD_95_TVR);
	tagList2.push_back(TAG_CARD_9A_DATE);
	tagList2.push_back(TAG_CARD_9C_TRANS_TYPE);
	tagList2.push_back(TAG_CARD_9F02_TXN_AMOUNT);
	tagList2.push_back(TAG_CARD_9F03_TXN_ADD_AMOUNT);
	tagList2.push_back(TAG_CARD_9F09_VERSION_NUMBER);
	tagList2.push_back(TAG_CARD_9F10_ISS_APPL_DATA);
	tagList2.push_back(TAG_CARD_9F1A_TERM_COUNTRY_CODE);
	tagList2.push_back(TAG_CARD_9F26_CRYPTOGRAM);
	if (txnType != 1)
		tagList2.push_back(TAG_CARD_9F27_CID);
	tagList2.push_back(TAG_CARD_9F33_TERM_CAPABILITY);
	if (txnType != 1) {
		tagList2.push_back(TAG_CARD_9F34_CVM_RES);
		tagList2.push_back(TAG_CARD_9F35_TERM_TYPE);
	}
	tagList2.push_back(TAG_CARD_9F36_ATC);

	tagList2.push_back(TAG_CARD_9F37_RANDOM_NUMBER);

	if (txnType != 1)
		tagList2.push_back(TAG_CARD_9F41_TRANS_COUNT);
	tagList2.push_back(TAG_CARD_9F53_MER_CATECORY_CODE);

	tagList2.push_back(TAG_CARD_9F1E_IFD_NUMBER);
	tagList2.push_back(TAG_CARD_5F34_PAN_SEQ_NO);
	//}

	//tagList2.push_back(TAG_CARD_9F0D_IAC_DEFAULT);
	//tagList2.push_back(TAG_CARD_9F0E_IAC_DENIAL);
	//tagList2.push_back(TAG_CARD_9F0F_IAC_ONLINE);

	//tagList2.push_back(TAG_CARD_9F06_AID);

	/*

	 */

	std::string addMandateTagArrayHex;
	if (txnData.GetDataBinary(TAG_CARD_SCHEME_ADD_TAG, addMandateTagArrayHex)
			== transaction::TAG_FOUND) {
		tagList2.push_back(TAG_CARD_SCHEME_ADD_TAG);
	}

	return tagList2;

//    unsigned char mandateTagArray[] = {
//                                           "\x9F\x02\x9f\x03\x82\x9f\x36\x9f\x26\x9f\x27\x9f\x34\x9f\x1e\x9f\x0d\x9f\x0e"
//                                           "\x9f\x0f\x9f\x09\x9f\x33\x9f\x1a\x9f\x35\x95\x5f\x2a\x9a\x9c\x9f\x37\x9f\x06\x9F\x41\x9F\x53\x5F\x34"
//                                         };

//    std::string addMandateTagArrayHex;
//    std::string tagArray;
//
//    tagArray.assign((const char *)mandateTagArray, sizeof(mandateTagArray)-1); // To eliminate null size is reduced by 1
//
//    if (txnData.GetDataBinary(TAG_CARD_SCHEME_ADD_TAG, addMandateTagArrayHex) == transaction::TAG_FOUND)
//    {
//        tagArray.append(addMandateTagArrayHex);
//    }
//
//    std::string tagTemp;
//    std::vector<std::string> tagList = std::vector<std::string> ();
//
//    for (unsigned int i = 0; i < tagArray.length(); i++)
//    {
//        unsigned char c = (unsigned char )tagArray[i];
//        tagTemp.append((const char *)&c, 1);
//        if ((c & 0x1F) != 0x1F)
//        {
//            if (std::find(tagList.begin(), tagList.end(), tagTemp) == tagList.end()) // Removing the duplicate entry
//            {
//                tagList.push_back(tagTemp);
//            }
//            tagTemp.clear();
//        }
//    }
//
//    return tagList;
}

bool CIBAcquirerMessageData::AppendTLV(std::string tag, std::string & tlv,
		transaction::GenericDataContainer & txnData) {
	std::string tagValue;
	bool result = false;
	tlv.append(tag);
	if (txnData.GetDataBinary(tag, tagValue) != transaction::TAG_NOTFOUND) {
		tlv.append(1, (char) tagValue.length());
		tlv.append((const char *) tagValue.c_str(), tagValue.length());
		result = true;
	} else {
		tlv.append(1, (char) 0x00);
	}

	return result;
}

void CIBAcquirerMessageData::GetField55Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "";
	fieldLength = 0;

	transaction::GenericDataContainer txnData = *m_dataContainer;

	int txnType = 0;
	txnData.GetDataInt(TAG_TXN_IS_VOID, txnType);
	if (txnType == 1 || msgId == 400) {
		std::string issuerName = "";
		txnData.GetDataString(TAG_CARD_ISSUER_NAME, issuerName);
		if (issuerName == "VISA") {
			return;
		}

	}
	std::string txnID = "";
	txnData.GetDataString(TAG_TXN_PARENT_ID, txnID);
	if (!txnID.empty()) {
		std::map < std::string, std::string > txnReference;
		txnReference[TAG_TXN_ID] = txnID;
		int totalCount = 0;
		int result = m_journalReference->GetTxn(txnReference, txnData,
				totalCount);
	}

	long txnInfo = 0;
	txnData.GetDataLong(TAG_TXN_INFO, txnInfo);
	if ((txnInfo & TXN_INFO_EARLY_EMV) || (txnInfo & TXN_INFO_CTLS_MSD)) {
		return;
	}

	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;

	txnData.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

	std::string strAid;
	bool isEpal = false;

	if ((txnData.GetDataBinary(TAG_CARD_9F06_AID, strAid)
			== transaction::TAG_FOUND)
			&& (std::memcmp(strAid.c_str(), RID_EPAL, 5) == 0))
		isEpal = true;

	if (cardEntryMode == card::ICard::CTLS)
	{
		// For CTLS, All tags need to be considered as optional tag
		DeserializeSchemeAdditionalTags(txnData);
		// fieldValue.append("\x9F\x6E\x07\x08\x18\x00\x00\x30\x30\x00", 10);
		std::vector < std::string > tagList = InitializeTagListCtls(txnData);
		if (tagList.size()) {
			// Form a field 55 packet
			std::vector<std::string>::iterator it = tagList.begin();
			for (; it != tagList.end(); ++it) {
				if ((std::memcmp(it->c_str(), TAG_CARD_95_TVR, it->length())
						== 0) && isEpal) {
					// For ePAL, set the TVR to 00 00 00 00 00 before sending to the host
					fieldValue.append("\x95\x05\x00\x00\x00\x00\x00", 7);
				} else {
					std::string tlv;
					if (AppendTLV(*it, tlv, txnData)) {
						fieldValue.append(tlv);
					}
				}

			}
		}

		fieldLength = fieldValue.length();

		fieldLength = fieldValue.length();
	}
	else if ((cardEntryMode == card::ICard::CONTACT)) {
		DeserializeSchemeAdditionalTags(txnData);
		// Adding Mandate Tags
		std::vector < std::string > tagList = InitializeMandateTagList(txnData);
		// SPS donot want zero length tags in DE 55. Code ported from Bendigo 3.0
#if 0
		if (tagList.size())
		{
			// Form a field 55 packet
			std::vector<std::string>::iterator it = tagList.begin();
			for (; it != tagList.end(); ++it)
			{
				std::string tlv;
				AppendTLV(*it, tlv, txnData);
				fieldValue.append(tlv);
			}
		}

		//Optional Tags
		tagList.clear();
#endif
		//  tagList.push_back("\x9F\x10");
		// tagList.push_back("\x8A"); //aelshal remove this

		// Enable 84 tag only for EPAL transaction - ADKRA-3316
		if (isEpal)
			tagList.push_back("\x84");

		if (tagList.size()) {
			// Form a field 55 packet
			std::vector<std::string>::iterator it = tagList.begin();
			for (; it != tagList.end(); ++it) {
				std::string tlv;
				if (AppendTLV(*it, tlv, txnData)) {
					fieldValue.append(tlv);
				}
			}
		}
		fieldLength = fieldValue.length();
	}

//    DBGF_TRACE("GetField55Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetField56Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int result = -1;
	fieldValue = "";
	fieldLength = 0;
	bool processParentInfo = false;

	if (!m_dataContainer || !m_journalReference)
		return;

	transaction::GenericDataContainer parentTxnData;

	// Copy parent transaction data
	parentTxnData = *m_dataContainer;

	std::string txnID = "";
	m_dataContainer->GetDataString(TAG_TXN_PARENT_ID, txnID);
	if (txnID.empty()) {
		processParentInfo = true;
		result = SUCCESS;
	} else {
		std::map < std::string, std::string > txnReference;
		txnReference[TAG_TXN_ID] = txnID;
		int totalCount = 0;
		result = m_journalReference->GetTxn(txnReference, parentTxnData,
				totalCount);
	}

	if (result == SUCCESS) {
		std::ostringstream strm;

		// Original transaction message type
		int msgId = 0;
		if (parentTxnData.GetDataInt(
				processParentInfo ? TAG_ACQ_M_PARENT_MSG_ID : TAG_ACQ_M_MSG_ID,
				msgId) != transaction::TAG_FOUND)
			return;

		strm << setfill('0') << std::setw(4) << msgId;
		fieldValue.append(strm.str());

		long stan = 0L;
		if (parentTxnData.GetDataLong(
				processParentInfo ? TAG_ACQ_M_PARENT_STAN : TAG_ACQ_M_STAN,
				stan) != transaction::TAG_FOUND) {
			fieldValue = "";
			fieldLength = 0;
			return;
		}

		strm.clear();
		strm.str(std::string());
		strm << setfill('0') << std::setw(6) << std::right << stan;
		DBGF_TRACE("STAN: %s %d", strm.str().c_str());
		fieldValue.append(strm.str());

		// Original transaction date and time
		struct tm dateTime;
		if (parentTxnData.GetDateTime(
				processParentInfo ?
				TAG_ACQ_PARENT_TX_DATE_TIME :
									TAG_ACQ_TX_DATE_TIME, dateTime)
				!= transaction::TAG_FOUND) {
			fieldValue = "";
			fieldLength = 0;
			return;
		}

		// YYYYMMDDHHMMSS
		strm.clear();
		strm.str(std::string());
		strm << setfill('0') << std::setw(2) << std::right << dateTime.tm_mon
				<< setfill('0') << std::setw(2) << std::right
				<< dateTime.tm_mday << setfill('0') << std::setw(2)
				<< std::right << dateTime.tm_hour << setfill('0')
				<< std::setw(2) << std::right << dateTime.tm_min << setfill('0')
				<< std::setw(2) << std::right << dateTime.tm_sec;

		DBGF_TRACE("Date and Time: %s", strm.str().c_str());
		fieldValue.append(strm.str());

		// Original transaction AIIC
		std::string aiic = "";
		if (parentTxnData.GetDataString(
				processParentInfo ? TAG_ACQ_M_PARENT_AIIC : TAG_ACQ_M_AIIC,
				aiic) != transaction::TAG_FOUND) {
			fieldValue = "";
			fieldLength = 0;
			return;
		}

		strm.clear();
		strm.str(std::string());
		strm << setfill('0') << std::setw(11) << std::right << aiic;
		DBGF_TRACE("AIIC: %s %d", strm.str().c_str());
		fieldValue.append(strm.str());
	}

	RequestData[FIELD_56_TAG] = fieldValue;
	fieldLength = fieldValue.length();
//    DBGF_TRACE("GetField56Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

int CIBAcquirerMessageData::GetField60Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {

	DBGF_TRACE("GetField60Value - NMIC %s", m_messageParams->NMIC.c_str());

	if (msgId == 500) {
		Get500Field60Value(fieldValue, fieldLength);
	} else if (msgId == 320) {
		Get320Field60Value(fieldValue, fieldLength);
	} else {
		common::Amount txnAmt;
		m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);

		stringstream strm;
		strm << setfill('0') << setw(txnAmt.GetValue().size()) << std::right
				<< txnAmt.GetValue();

		fieldValue.clear();
		fieldValue = strm.str().c_str();
		fieldLength = fieldValue.length();
		//	DBGF_TRACE("GetField60Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	}

	RequestData[FIELD_60_TAG] = fieldValue;
	return 0;
}

void CIBAcquirerMessageData::Get500Field60Value(std::string& fieldValue,
		DL_UINT16& fieldLength) {
	long l_BatchNumber = 0;
	stringstream strm;
	if (m_dataContainer->GetDataLong(TAG_ACQ_M_BATCH_NUMBER, l_BatchNumber)
			== transaction::TAG_FOUND)
		strm << setfill('0') << setw(6) << std::right << l_BatchNumber;

	fieldValue.clear();
	fieldValue = strm.str().c_str();
	fieldLength = fieldValue.length();
	DBGF_TRACE("Hisham Get500Field60Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());

}
void CIBAcquirerMessageData::Get320Field60Value(std::string& fieldValue,
		DL_UINT16& fieldLength) {

	int txnType = 0;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);

	if (txnType == common::VOID) {
		long stan = 0;
		stringstream strm, msgIDstrm;
		m_dataContainer->GetDataLong(TAG_ACQ_M_STAN, stan);
		strm << setfill('0') << setw(4) << std::right << "0200";
		strm << setfill('0') << setw(6) << std::right << stan;
		strm << setfill('0') << setw(12) << std::right << " ";

		fieldValue.clear();
		fieldValue = strm.str().c_str();
		fieldLength = fieldValue.length();
	} else {
		common::Amount txnAmt;
		m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);

		stringstream strm;
		strm << setfill('0') << setw(txnAmt.GetValue().size()) << std::right
				<< txnAmt.GetValue();

		fieldValue.clear();
		fieldValue = strm.str().c_str();
		fieldLength = fieldValue.length();
	}

	DBGF_TRACE("Hisham Get320Field60Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());

}
/**
 * @param fieldValue (out)
 * @param fieldLength (out)
 */
int CIBAcquirerMessageData::Get191Field60Value(std::string& fieldValue,
		DL_UINT16& fieldLength) {
	DBGF_TRACE("Get191Field60Value entry");
//   DL_UINT16 field60Len = 0;
//   DL_UINT16 fieldOffset = 0;
	unsigned char KeyDataBuffer[MAX_BUFF] = { 0 };
	std::ostringstream stream;
	u_long KeyDataBufferLen = MAX_BUFF;

	char PPID[CC_PPID_LEN + 1] = { 0 };
	int sSKmanPKtcuModulousLen = 0, sSKmanPKtcuExponentLen = 0,
			PKtcuExponentLen = 0, PPIDLen = 0;
	char sSKmanPKtcuModulous[HEX_sSK_PKtcu_MOD_LEN + 1] = { 0 };
	char sSKmanPKtcuExponent[HEX_sSK_PKtcu_EXP_LEN + 1] = { 0 };
	char PKtcuExponent[HEX_PKtcu_EXP_LEN + 1] = { 0 };
	u_long len = 0;

	int retVal = -1;
	unsigned char errCode;
	DBGF_TRACE("Sec_GetKeyData KeyTypeTCURSAPublic ...");
	retVal = com_verifone_seccmd::Sec_GetKeyData(HostID, KeyTypeTCURSAPublic,
			(char*) KeyDataBuffer, &KeyDataBufferLen, &errCode, SC_APITimeOut);
	if (retVal != 0 || errCode != 0) {
		DBGF_TRACE("Sec_GetKeyData retVal %d errCode %d", retVal, errCode);
		ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_191_ERROR);
	}
	DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x Length:%d ErrCode:%d", retVal,
			KeyDataBufferLen, errCode);

	sSKmanPKtcuModulousLen = FindTLV((const char*) KeyDataBuffer,
			KeyDataBufferLen,
			TAG_SSKMAN_PKTCU_MOD, strlen(TAG_SSKMAN_PKTCU_MOD),
			sSKmanPKtcuModulous, sizeof(sSKmanPKtcuModulous));

	if (sSKmanPKtcuModulousLen <= 0) {
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);
	}

	if ((sSKmanPKtcuExponentLen = FindTLV((const char*) KeyDataBuffer,
			KeyDataBufferLen, TAG_SSKMAN_PKTCU_EXP,
			strlen(TAG_SSKMAN_PKTCU_EXP), sSKmanPKtcuExponent,
			sizeof(sSKmanPKtcuExponent))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);

	if ((PKtcuExponentLen = FindTLV((const char*) KeyDataBuffer,
			KeyDataBufferLen, TAG_PKTCU_EXP, strlen(TAG_PKTCU_EXP),
			PKtcuExponent, sizeof(PKtcuExponent))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);

	if ((PPIDLen = FindTLV((const char*) KeyDataBuffer, KeyDataBufferLen,
	TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);

	memset(KeyDataBuffer, 0, sizeof(KeyDataBuffer));

	len = sSKmanPKtcuModulousLen + sSKmanPKtcuExponentLen;
	utility::bcd::int_to_bcd(len, KeyDataBuffer, 2);
	fieldLength += 2;

	memcpy(KeyDataBuffer + fieldLength, sSKmanPKtcuModulous,
			sSKmanPKtcuModulousLen);
	fieldLength += sSKmanPKtcuModulousLen;

	memcpy(KeyDataBuffer + fieldLength, sSKmanPKtcuExponent,
			sSKmanPKtcuExponentLen);
	fieldLength += sSKmanPKtcuExponentLen;

	memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
	fieldLength += PPIDLen;

	len = PKtcuExponentLen;
	utility::bcd::int_to_bcd(len, KeyDataBuffer + fieldLength, 2);
	fieldLength += 2;

	memcpy(KeyDataBuffer + fieldLength, PKtcuExponent, PKtcuExponentLen);
	fieldLength += PKtcuExponentLen;

	utility::util::printHexLog(KeyDataBuffer, fieldLength);

	fieldValue.clear();
	fieldValue.append((char*) KeyDataBuffer, fieldLength);

//   DBGF_TRACE("Field Length:%d ",fieldLength);

	utility::util::printHexLog((unsigned char*) fieldValue.c_str(),
			fieldLength);

	return SUCCESS;
}

int CIBAcquirerMessageData::Get192Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/
DL_UINT16& fieldLength) {
	DBGF_TRACE("Get192Field60Value entry");
//  DL_UINT16 fieldOffset = 0;
	unsigned char KeyDataBuffer[MAX_BUFF] = { 0 };
	u_long KeyDataBufferLen = MAX_BUFF;

	char PPID[8 + 1] = { 0 };
	int sSKtcuDataLen = 0, PPIDLen = 0;
	char sSKtcuData[HEX_sSKtcu_Data_LEN + 1] = { 0 };
//  short len = 0;

	int retVal = 0;
	unsigned char errCode;
	DBGF_TRACE("Sec_GetKeyData KeyTypeEncryptedKI ...");
	retVal = com_verifone_seccmd::Sec_GetKeyData(HostID, KeyTypeEncryptedKI,
			(char*) KeyDataBuffer, &KeyDataBufferLen, &errCode, SC_APITimeOut);
	if (retVal != 0 || errCode != 0) {
		DBGF_TRACE("Sec_GetKeyData retVal %d errCode %d", retVal, errCode);
		ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_192_ERROR);
	}
	DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x ErrCode:%d", retVal, errCode);

	if ((sSKtcuDataLen = FindTLV((const char*) KeyDataBuffer, KeyDataBufferLen,
	TAG_SSKTCU_DATA, strlen(TAG_SSKTCU_DATA), sSKtcuData, sizeof(sSKtcuData)))
			<= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_192_ERROR);

	if ((PPIDLen = FindTLV((const char*) KeyDataBuffer, KeyDataBufferLen,
	TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_192_ERROR);

	memset(KeyDataBuffer, 0, sizeof(KeyDataBuffer));

	utility::bcd::int_to_bcd(sSKtcuDataLen, KeyDataBuffer, 2);
	fieldLength += 2;

	memcpy(KeyDataBuffer + fieldLength, sSKtcuData, sSKtcuDataLen);
	fieldLength += sSKtcuDataLen;

	memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
	fieldLength += PPIDLen;

	fieldValue.clear();
	fieldValue.append((char*) KeyDataBuffer, fieldLength);

	utility::util::printHexLog((unsigned char*) fieldValue.c_str(),
			fieldLength);
	return SUCCESS;
}

int CIBAcquirerMessageData::Get193Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/
DL_UINT16& fieldLength) {
	DBGF_TRACE("Get193Field60Value entry");
//   DL_UINT16 fieldOffset = 0;
	unsigned char KeyDataBuffer[MAX_BUFF] = { 0 };
	u_long KeyDataBufferLen = MAX_BUFF;

	char PPID[CC_PPID_LEN + 1] = { 0 };
	int KCVKIADataLen = 0, PPIDLen = 0;
	char KCVKIAData[KVC_KIA_LEN + 1] = { 0 };
//   short len = 0;

	int retVal = 0;
	unsigned char errCode;
	DBGF_TRACE("Sec_GetKeyData KeyTypeKVCOfKIA ...");
	retVal = com_verifone_seccmd::Sec_GetKeyData(HostID, KeyTypeKVCOfKIA,
			(char*) KeyDataBuffer, &KeyDataBufferLen, &errCode, SC_APITimeOut);
	if (retVal != 0 || errCode != 0) {
		DBGF_TRACE("Sec_GetKeyData retVal %d errCode %d", retVal, errCode);
		ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_193_ERROR);
	}
	DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x ErrCode:%d", retVal, errCode);

	if ((KCVKIADataLen = FindTLV((const char*) KeyDataBuffer, KeyDataBufferLen,
	TAG_KVC_KIA, strlen(TAG_KVC_KIA), KCVKIAData, sizeof(KCVKIAData))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_193_ERROR);

	if ((PPIDLen = FindTLV((const char*) KeyDataBuffer, KeyDataBufferLen,
	TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_193_ERROR);

	memset(KeyDataBuffer, 0, sizeof(KeyDataBuffer));

	memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
	fieldLength += PPIDLen;

	memcpy(KeyDataBuffer + fieldLength, KCVKIAData, KCVKIADataLen);
	fieldLength += KCVKIADataLen;

	fieldValue.clear();
	fieldValue.append((char*) KeyDataBuffer, fieldLength);

	utility::util::printHexLog((unsigned char*) fieldValue.c_str(),
			fieldLength);

	return SUCCESS;
}

int CIBAcquirerMessageData::Get001or101Field60Value(
/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
//   DL_UINT16 fieldOffset = 0;
	unsigned char KeyDataBuffer[MAX_BUFF] = { 0 };
	u_long KeyDataBufferLen = MAX_BUFF;

	char PPID[CC_PPID_LEN + 1] = { 0 };
	char PPASNData[ePPASN_LEN + 1] = { 0 };
	unsigned char KEKFlag = 1;
	int PPASNDataLen = 0, PPIDLen = 0;
//   short len = 0;

	int retVal = 0;
	unsigned char errCode;
	retVal = com_verifone_seccmd::Sec_GetKeyData(HostID, KeyTypeEncryptedPPASN,
			KEKFlag, (char*) KeyDataBuffer, &KeyDataBufferLen, &errCode,
			SC_APITimeOut);
	if (retVal != 0 || errCode != 0) {
		ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_001_101_ERROR);
	}
	DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x ErrCode:%d", retVal, errCode);

	if ((PPIDLen = FindTLV((const char*) KeyDataBuffer, KeyDataBufferLen,
	TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_001_101_ERROR);

	if ((PPASNDataLen = FindTLV((const char*) KeyDataBuffer, KeyDataBufferLen,
	TAG_eKIAn_PPASN, strlen(TAG_eKIAn_PPASN), PPASNData, sizeof(PPASNData)))
			<= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_001_101_ERROR);

	memset(KeyDataBuffer, 0, sizeof(KeyDataBuffer));

	memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
	fieldLength += PPIDLen;

	KeyDataBuffer[fieldLength] = KEKFlag + 0x30;
	fieldLength++;

	memcpy(KeyDataBuffer + fieldLength, PPASNData, PPASNDataLen);
	fieldLength += PPASNDataLen;

	fieldValue.clear();
	fieldValue.append((char*) KeyDataBuffer, fieldLength);

	utility::util::printHexLog((unsigned char*) fieldValue.c_str(),
			fieldLength);

	return SUCCESS;
}

void CIBAcquirerMessageData::GetField62Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	long stan = 0;
	stringstream strm;

	int type = common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, type);
	if (msgId == 220) {
		if (m_dataContainer->GetDataLong(TAG_ACQ_M_INVOICE_NUM, stan)
				== transaction::TAG_FOUND)
			strm << setfill('0') << setw(6) << std::right << stan;

	} else {
		if (m_dataContainer->GetDataLong(TAG_ACQ_M_STAN, stan)
				== transaction::TAG_FOUND)
			strm << setfill('0') << setw(6) << std::right << stan;

	}

	fieldValue.clear();
	fieldValue = strm.str().c_str();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField62Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
	RequestData[FIELD_62_TAG] = fieldValue;
}
void CIBAcquirerMessageData::GetField63Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int type = common::UNDEFINED;
	int parent_type = common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, type);
	m_dataContainer->GetDataInt(TAG_TXN_PARENT_TXN_TYPE, parent_type);
	fieldLength = 0;
	//fieldValue.append(fieldLength, (char)0x0);
	if (msgId == 500) {
		fieldLength = 8;
		fieldValue.append(fieldLength, (char) 0x0);
		Get0500Field63Value(fieldValue, fieldLength);
	} else if (type == common::INSTALLMENT
			|| parent_type == common::INSTALLMENT) {
		fieldLength = 8;
		fieldValue.append(fieldLength, (char) 0x0);
		GetInstallmentField63Value(fieldValue, fieldLength);
	}
	DBGF_TRACE("GetField64Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
	RequestData[FIELD_63_TAG] = fieldValue;
}
/**
 * Specialized field 63 for 0500 for batch totals
 *
 */
void CIBAcquirerMessageData::Get0500Field63Value(
/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	//HSHM batch totals
	unsigned long long AmountVal = 0ul;
	stringstream strm;
	int debitsCount = 0;
	debitsCount = DebitsNumber - DebitsRevNumber;
	long long int debitAmount = 0, debitsRevAmount = 0, creditAmount = 0,
			creditRevAmount = 0;
	DebitsAmount.GetValue(debitAmount);
	DebitsRevAmount.GetValue(debitsRevAmount);

	CreditsAmount.GetValue(creditAmount);
	CreditsRevAmount.GetValue(creditRevAmount);
	strm << setfill('0') << setw(30) << std::right
			<< "000000000000000000000000000000";
	strm << setfill('0') << setw(3) << std::right
			<< DebitsNumber - DebitsRevNumber;
	strm << setfill('0') << setw(12) << std::right
			<< std::to_string(debitAmount - debitsRevAmount).c_str();
	strm << setfill('0') << setw(3) << std::right
			<< CreditsNumber - CreditsRevNumber;
	strm << setfill('0') << setw(12) << std::right
			<< std::to_string(creditAmount - creditRevAmount).c_str();
	//fieldValue="000000000000000000000000000000001000000001000000000000000000";
	fieldValue.clear();
	fieldValue = strm.str().c_str();
	fieldLength = fieldValue.length();
	DBGF_TRACE("Get0500Field63Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::GetInstallmentField63Value(
/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::string name = "", beneficary, period;

	m_dataContainer->GetDataString(TAG_TXN_INSTALLMENT_NAME, name);
	m_dataContainer->GetDataString(TAG_TXN_INSTALLMENT_BENEFICIARY, beneficary);
	m_dataContainer->GetDataString(TAG_TXN_INSTALLMENT_PERIOD, period);

	struct tm txndateTime = { 0 };
	m_dataContainer->GetDateTime(TAG_TXN_DATE_TIME, txndateTime);// Local transaction date and time

	std::string date = "";
	date = std::to_string(txndateTime.tm_year - 100)
			+ std::to_string(txndateTime.tm_mon + 1)
			+ std::to_string(txndateTime.tm_mday);

	stringstream strm;

	//strm << setfill('0') << setw(2) <<std::hex << 0x18;
	strm << setfill('0') << setw(2) << std::right << "56";
	strm << setfill('0') << setw(6) << std::right << date;		//"190922";
	strm << setfill('0') << setw(1) << beneficary;
	strm << setfill(' ') << setw(6) << std::left << name;
	strm << setfill('0') << setw(2) << std::right << period;
	strm << setfill('0') << setw(1) << "0";
	//fieldValue="000000000000000000000000000000001000000001000000000000000000";
	fieldValue.clear();
	fieldValue = "  ";

	std::string s = strm.str().c_str();
	fieldValue[0] = 0x00;
	fieldValue[1] = 0x18;
	fieldValue.append(s);
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetInstallmentField63Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void CIBAcquirerMessageData::GetField64Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldLength = 8;
	fieldValue.append(fieldLength, (char) 0x0);

//	DBGF_TRACE("GetField64Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_64_TAG] = fieldValue;
}

void CIBAcquirerMessageData::GetField70Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = m_messageParams->NMIC;
	fieldLength = m_messageParams->NMIC.length();

//	DBGF_TRACE("GetField70Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_70_TAG] = fieldValue;
}

void CIBAcquirerMessageData::GetField71Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	m_dataContainer->GetDataString(TAG_ACQ_M_SEQ_NUM, fieldValue);
	fieldLength = fieldValue.length();

//	DBGF_TRACE("GetField71Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_71_TAG] = fieldValue;
}

void CIBAcquirerMessageData::GetField72Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	int length = strlen(SOFTWARE_VERSION);
	unsigned char tagLength[3] = { 0 };
	utility::bcd::int_to_bcd(length, tagLength, 2);

	fieldValue.append("\x01\x40", 2);
	fieldValue.append((const char *) tagLength, 2);
	fieldValue.append(SOFTWARE_VERSION);
	fieldLength = fieldValue.length();

	std::string buffers;
	m_dataContainer->GetDataBinary(TAG_TXN_DE72_BAD_TAG_DATA, buffers);
	if (buffers.length() > 0) {
		fieldValue.clear();
		fieldValue.append(buffers.c_str(), buffers.length());
		fieldLength = buffers.length();
//		DBGF_TRACE("GetField72Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
		std::string reset = "";
		m_dataContainer->SetDataString(TAG_TXN_DE72_BAD_TAG_DATA, reset);
	}
}

void CIBAcquirerMessageData::GetField74Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;

	Stream << std::setw(10) << std::setfill('0') << std::right << CreditsNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_74_TAG] = fieldValue;

//	DBGF_TRACE("GetField74Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void CIBAcquirerMessageData::GetField75Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;

	Stream << std::setw(10) << std::setfill('0') << std::right
			<< CreditsRevNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_75_TAG] = fieldValue;

//	DBGF_TRACE("GetField75Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;

}

void CIBAcquirerMessageData::GetField76Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;

	Stream << std::setw(10) << std::setfill('0') << std::right << DebitsNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_76_TAG] = fieldValue;

//	DBGF_TRACE("GetField76Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;

}

void CIBAcquirerMessageData::GetField77Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;

	Stream << std::setw(10) << std::setfill('0') << std::right
			<< DebitsRevNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_77_TAG] = fieldValue;

//	DBGF_TRACE("GetField77Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void CIBAcquirerMessageData::GetField86Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;
	Amount creditAmt(CreditsAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right
			<< creditAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_86_TAG] = fieldValue;

//	DBGF_TRACE("GetField86Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void CIBAcquirerMessageData::GetField87Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;
	Amount creditsRevAmt(CreditsRevAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right
			<< creditsRevAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_87_TAG] = fieldValue;

//	DBGF_TRACE("GetField87Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;

}

void CIBAcquirerMessageData::GetField88Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;
	Amount debitsAmt(DebitsAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right
			<< debitsAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_76_TAG] = fieldValue;

//	DBGF_TRACE("GetField76Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void CIBAcquirerMessageData::GetField89Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;
	Amount debitsRevAmt(DebitsRevAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right
			<< debitsRevAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_89_TAG] = fieldValue;

//	DBGF_TRACE("GetField89Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void CIBAcquirerMessageData::GetField97Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	std::stringstream Stream;
	std::string sNetSettlementAmount;
	Amount netSettleAmt(NetSettlementAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right
			<< netSettleAmt.GetValue();

	sNetSettlementAmount = Stream.str();

	if (NetSettlementAmount > (long long) 0) {
		fieldValue.append("43", 2);
		fieldValue.append(sNetSettlementAmount.c_str(), 16);
	} else {
		fieldValue.append("44", 2);

		int Pos = sNetSettlementAmount.find('-');
		if (Pos != std::string::npos)
			sNetSettlementAmount.replace(Pos, 1, "0");

		fieldValue.append(sNetSettlementAmount.c_str(), 16);
	}

	fieldLength = fieldValue.length();
	RequestData[FIELD_97_TAG] = fieldValue;

//	DBGF_TRACE("GetField97Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void CIBAcquirerMessageData::GetField101Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	//m_dataContainer->GetDataString(TAG_ACQ_M_FILE_NAME, fieldValue);
//	cMgr->get(config::CONFIG_TERMINAL_CONFIG_UPDATE_TYPE,fieldValue);
	fieldLength = fieldValue.length();

//	DBGF_TRACE("GetField101Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_101_TAG] = fieldValue;
}

void CIBAcquirerMessageData::GetField109Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue.clear();
	fieldLength = 0;
	if (CreditsFeeAmount > (long long) 0) {
		Amount creditFeeAmt(CreditsFeeAmount);
		std::stringstream Stream;
		Stream << std::setw(16) << std::setfill('0') << std::right
				<< creditFeeAmt.GetValue();

		fieldValue = Stream.str();
		fieldLength = fieldValue.length();
	}

	RequestData[FIELD_109_TAG] = fieldValue;
}

void CIBAcquirerMessageData::GetField110Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue.clear();
	fieldLength = 0;
	if (DebitsFeeAmount > (long long) 0) {
		Amount debitFeeAmt(CreditsFeeAmount);
		std::stringstream Stream;
		Stream << std::setw(16) << std::setfill('0') << std::right
				<< debitFeeAmt.GetValue();

		fieldValue = Stream.str();
		fieldLength = fieldValue.length();
	}

	RequestData[FIELD_110_TAG] = fieldValue;
}
void CIBAcquirerMessageData::GetField128Value(DL_UINT16 /*[in]*/msgId, /*[out]*/
std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength) {
	fieldValue = "00000000";
	fieldLength = fieldValue.length();
	RequestData[FIELD_128_TAG] = fieldValue;
}

void CIBAcquirerMessageData::SetField3Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_3_TAG] = fieldValue;

	DBGF_TRACE("SetField3Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField4Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_4_TAG] = fieldValue;

	DBGF_TRACE("SetField4Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField5Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_5_TAG] = fieldValue;

	DBGF_TRACE("SetField5Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField7Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_7_TAG] = fieldValue;

	DBGF_TRACE("SetField7Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField11Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_11_TAG] = fieldValue;

	DBGF_TRACE("SetField11Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField12Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_12_TAG] = fieldValue;

	DBGF_TRACE("SetField12Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}
void CIBAcquirerMessageData::SetField13Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_13_TAG] = fieldValue;

	DBGF_TRACE("SetField13Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}
void CIBAcquirerMessageData::SetField14Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_14_TAG] = fieldValue;

	DBGF_TRACE("SetField14Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}
void CIBAcquirerMessageData::SetField18Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_18_TAG] = fieldValue;

	DBGF_TRACE("SetField18Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField19Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_19_TAG] = fieldValue;

	DBGF_TRACE("SetField19Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField24Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_24_TAG] = fieldValue;
	DBGF_TRACE("SetField24Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}
void CIBAcquirerMessageData::SetField32Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_32_TAG] = fieldValue;

	DBGF_TRACE("SetField32Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField37Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_37_TAG] = fieldValue;

	DBGF_TRACE("SetField37Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField38Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_38_TAG] = fieldValue;

	DBGF_TRACE("SetField38Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField39Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_39_TAG] = fieldValue;

	DBGF_TRACE("SetField39Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField41Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_41_TAG] = fieldValue;

	DBGF_TRACE("SetField41Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField42Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_42_TAG] = fieldValue;

	DBGF_TRACE("SetField42Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField44Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_44_TAG] = fieldValue;

	DBGF_TRACE("SetField44Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField46Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_46_TAG] = fieldValue;

	DBGF_TRACE("SetField46Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField50Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_50_TAG] = fieldValue;
	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_50_TAG].c_str(), fieldLength);
	DBGF_TRACE("SetField50Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField55Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_55_TAG].append(fieldValue.c_str(), fieldLength); //ResponseData[FIELD_55_TAG] = fieldValue;
	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_55_TAG].c_str(), fieldLength);

	DBGF_TRACE("SetField55Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField56Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_56_TAG].append(fieldValue.c_str(), fieldLength);
	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_56_TAG].c_str(), fieldLength);

	DBGF_TRACE("SetField56Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField57Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_57_TAG].append(fieldValue.c_str(), fieldLength);
	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_57_TAG].c_str(), fieldLength);

	DBGF_TRACE("SetField57Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField58Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_58_TAG].append(fieldValue.c_str(), fieldLength);
	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_58_TAG].c_str(), fieldLength);

	DBGF_TRACE("SetField58Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField59Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_59_TAG].append(fieldValue.c_str(), fieldLength);
	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_59_TAG].c_str(), fieldLength);

	DBGF_TRACE("SetField59Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField60Value(DL_UINT16 msgId,
		std::string fieldValue, DL_UINT16 fieldLength) {
	DBGF_TRACE("SetField60Value - fieldLength %d  fieldValue : %s MsgId:%d",
			fieldLength, fieldValue.c_str(), msgId);

	ResponseData[FIELD_60_TAG].append(fieldValue.c_str(), fieldLength);

	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_60_TAG].c_str(), fieldLength);

	DBGF_TRACE("SetField60Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField62Value(DL_UINT16 msgId,
		std::string fieldValue, DL_UINT16 fieldLength) {
	ResponseData[FIELD_62_TAG] = fieldValue;
	utility::util::printHexLog(
			(unsigned char*) ResponseData[FIELD_62_TAG].c_str(), fieldLength);
	DBGF_TRACE("SetField62Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}
void CIBAcquirerMessageData::SetField64Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_64_TAG] = fieldValue;

	DBGF_TRACE("SetField64Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField68Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_68_TAG] = fieldValue;
	//cMgr->set(config::CONFIG_TERMINAL_CONFIG_UPDATE_STATE,fieldValue);

	DBGF_TRACE("SetField68Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField70Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_70_TAG] = fieldValue;

	DBGF_TRACE("SetField70Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField71Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_71_TAG] = fieldValue;

	DBGF_TRACE("SetField71Value - fieldLength %d  fieldValue : %s", fieldLength,
			fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField72Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_72_TAG] = fieldValue;

	utility::util::printHexLog((unsigned char *) fieldValue.c_str(),
			fieldLength);

	DBGF_TRACE("SetField72Value - fieldLength %d  fieldValue : %s[%d]",
			fieldLength, fieldValue.c_str(), fieldValue.length());
}

void CIBAcquirerMessageData::SetField97Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_97_TAG] = fieldValue;

	utility::util::printHexLog((unsigned char *) fieldValue.c_str(),
			fieldLength);

	DBGF_TRACE("SetField97Value - fieldLength %d  fieldValue : %s[%d]",
			fieldLength, fieldValue.c_str(), fieldValue.length());
}

void CIBAcquirerMessageData::SetField101Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_101_TAG] = fieldValue;
	//cMgr->set(config::CONFIG_TERMINAL_CONFIG_UPDATE_TYPE,fieldValue);

	DBGF_TRACE("SetField101Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

void CIBAcquirerMessageData::SetField128Value(DL_UINT16 /*[in]*/msgId,
		std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength) {
	ResponseData[FIELD_128_TAG] = fieldValue;

	utility::util::printHexLog((unsigned char *) fieldValue.c_str(),
			fieldLength);

	DBGF_TRACE("SetField128Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

std::string CIBAcquirerMessageData::intToString(DL_SINT32 /*[in]*/value,
		size_t /*[in]*/width) {
	std::ostringstream strm;

	if (width <= 0) {
		strm << value;
	} else {
		strm << std::setw(width) << std::setfill('0') << std::right << value;
	}

	return strm.str();
}

int CIBAcquirerMessageData::CalculateHHMMValue(int inputValue,
		int inputOffsetValue, int inputModulus, int& outputValue) {
	outputValue = inputValue + inputOffsetValue;

	DBGF_TRACE(
			"inputValue%d inputOffsetValue:%d inputModulus:%d outputValue:%d",
			inputValue, inputOffsetValue, inputModulus, outputValue);

	if (outputValue < 0) {
		outputValue += inputModulus;
		return -1;
	} else if (outputValue >= inputModulus) {
		outputValue -= inputModulus;
		return 1;
	}

	return 0;
}

int CIBAcquirerMessageData::CalculateMMDDValue(int inputValue,
		int inputOffsetValue, int inputModulus, int& outputValue) {
	outputValue = inputValue + inputOffsetValue;

	DBGF_TRACE(
			"inputValue%d inputOffsetValue:%d inputModulus:%d outputValue:%d",
			inputValue, inputOffsetValue, inputModulus, outputValue);

	if (outputValue <= 0) {
		outputValue += inputModulus;
		return -1;
	} else if (outputValue > inputModulus) {
		outputValue -= inputModulus;
		return 1;
	}

	return 0;
}

int CIBAcquirerMessageData::DaysInAMonth(int month, int year) {
	DL_UINT32 numberOfDays = 0;

	if (month == 4 || month == 6 || month == 9 || month == 11) {
		numberOfDays = 30;
	} else if (month == 2) {
		bool isLeapYear = (year % 4 == 0 && year % 100 != 0)
				|| (year % 400 == 0);

		if (isLeapYear)
			numberOfDays = 29;
		else
			numberOfDays = 28;
	} else
		numberOfDays = 31;

	return numberOfDays;
}

void CIBAcquirerMessageData::ConvertToUMTDate(struct tm dateAndTime,
		struct tm& UMTDateAndTime) {
	int carry = 0;
	int UMTOffsetAction = 0;
	int UMTOffsetInMinutes = 0;
	int offsetHours = 0, offsetMinutes = 0;

	UMTOffsetAction = m_configParams.umtOffsetAction;
	DBGF_TRACE("UMTOffsetAction: %d", UMTOffsetAction);

	UMTOffsetInMinutes = m_configParams.umtOffsetInMinutes;
	DBGF_TRACE("UMTOffsetInMinutes: %d", UMTOffsetInMinutes);

	// Calculate offset of hours and Minutes based on host configuration
	if (UMTOffsetInMinutes > 0) {
		offsetHours = (UMTOffsetInMinutes / 60) % 24;
		offsetMinutes = UMTOffsetInMinutes % 60;
	}

	// Decrement offset of hours and Minutes based on host configuration
	if (UMTOffsetAction != 0x0D) {
		offsetHours = -offsetHours;
		offsetMinutes = -offsetMinutes;
	}

	// Calculate UMT seconds
	UMTDateAndTime.tm_sec = dateAndTime.tm_sec;

	// Calculate UMT month
	UMTDateAndTime.tm_mon = dateAndTime.tm_mon;

	// Calculate UMT minutes
	carry = CalculateHHMMValue(dateAndTime.tm_min, offsetMinutes, 60,
			UMTDateAndTime.tm_min);

	// Calculate UMT hours
	carry = CalculateHHMMValue(dateAndTime.tm_hour, offsetHours + carry, 24,
			UMTDateAndTime.tm_hour);

	if (carry != 0) {
		bool calculateDaysLater = false;

		// Calculate UMT days
		carry = CalculateMMDDValue(dateAndTime.tm_mday, carry,
				DaysInAMonth(UMTDateAndTime.tm_mon, dateAndTime.tm_year),
				UMTDateAndTime.tm_mday);

		if (carry == -1) {
			calculateDaysLater = true;
		}

		// Calculate UMT Month
		carry = CalculateMMDDValue(dateAndTime.tm_mon, carry, 12,
				UMTDateAndTime.tm_mon);

		// Calculate UMT month and days
		if (carry == -1) {
			UMTDateAndTime.tm_mon = 12;
			UMTDateAndTime.tm_mday = 31;
		} else if (carry == 1) {
			UMTDateAndTime.tm_mon = 1;
			UMTDateAndTime.tm_mday = 1;
		}

		// Re-calculate UMT days based on pre-existing condition
		if (calculateDaysLater) {
			UMTDateAndTime.tm_mday = DaysInAMonth(UMTDateAndTime.tm_mon,
					dateAndTime.tm_year);
		}
	} else {
		// Calculate Days
		UMTDateAndTime.tm_mday = dateAndTime.tm_mday;
	}

	DBGF_TRACE("ConvertToUMTDate DONE");
}
void CIBAcquirerMessageData::Initialize(void) {
	RequestData.clear();
	ResponseData.clear();
}
void CIBAcquirerMessageData::GetRequestData(
		std::map<int, std::string> &ReqData) {
	ReqData = RequestData;
}

void CIBAcquirerMessageData::GetResponseData(
		std::map<int, std::string> &RespData) {
	RespData = ResponseData;
}

int CIBAcquirerMessageData::AddTLV(char* buffer, int bufferSize,
		unsigned int bufferUsed, const char * tag, unsigned int tagSize,
		const char * value, unsigned int valueSize) {
	com_verifone_TLVLite::SafeBuffer safeBuffer(buffer, bufferSize, bufferUsed);
	safeBuffer.append(
			com_verifone_TLVLite::TagLenVal(
					com_verifone_TLVLite::ConstData_t(tag, tagSize),
					com_verifone_TLVLite::ConstData_t(value, valueSize)));
	return safeBuffer.getLength();
}

int CIBAcquirerMessageData::FindTLV(const char* buffer, int bufferSize,
		const char * tag, unsigned int tagSize, char* value,
		unsigned int maxValueSize) {
	int valueLen = 0;
	com_verifone_TLVLite::ConstData_t tlvData(buffer, bufferSize);

	com_verifone_TLVLite::ConstData tlvVal =
			com_verifone_TLVLite::findTagValueInPool(tlvData,
					com_verifone_TLVLite::ConstData_t(tag, tagSize));

	valueLen =
			(maxValueSize >= tlvVal.getSize()) ?
					tlvVal.getSize() : maxValueSize;
	memcpy(value, tlvVal.getCharBuffer(), valueLen);

	return valueLen;
}

int CIBAcquirerMessageData::GetHostTotals() {
	if (!m_journalReference)
		ERROR_RETURN(1);

	journal::VFIJournal *m_journal = (journal::VFIJournal *) m_journalReference;

	int result;
	VFIHostTotals hostTotals;
	if ((result = m_journal->GetTotals(hostTotals)) != SUCCESS) {
		DBGF_TRACE("result: %d", result);
		ERROR_RETURN(result);
	}

	CreditsNumber = hostTotals.GetCreditCount();
	CreditsRevNumber = hostTotals.GetCreditReversalCount();
	DebitsNumber = hostTotals.GetDebitCount();
	DebitsRevNumber = hostTotals.GetDebitReversalCount();
	CreditsAmount = hostTotals.GetCreditAmount();
	CreditsRevAmount = hostTotals.GetCreditReversalAmount();
	DebitsAmount = hostTotals.GetDebitAmount();
	DebitsRevAmount = hostTotals.GetDebitReversalAmount();
	NetSettlementAmount = hostTotals.GetNetAmount();
	CreditsFeeAmount = hostTotals.GetCreditFeeAmount();
	DebitsFeeAmount = hostTotals.GetDebitFeeAmount();

	DBGF_TRACE("Credit count: %d", CreditsNumber);
	DBGF_TRACE("Credit reversal count: %d", CreditsRevNumber);
	DBGF_TRACE("Debit count: %d", DebitsNumber);
	DBGF_TRACE("Debit reversal count: %d", DebitsRevNumber);
	DBGF_TRACE("Credit amount: %s", CreditsAmount.GetValue().c_str());
	DBGF_TRACE("Credit reversal amount: %s",
			CreditsRevAmount.GetValue().c_str());
	DBGF_TRACE("Debit amount: %s", DebitsAmount.GetValue().c_str());
	DBGF_TRACE("Debit reversal amount: %s", DebitsRevAmount.GetValue().c_str());
	DBGF_TRACE("Net amount: %s", NetSettlementAmount.GetValue().c_str());
	DBGF_TRACE("Credit Fee amount: %s", CreditsFeeAmount.GetValue().c_str());
	DBGF_TRACE("Debit Fee amount: %s", DebitsFeeAmount.GetValue().c_str());

	return SUCCESS;
}

void CIBAcquirerMessageData::FetchAcquirerMessageDataConfigParams() //--HSHM--190418--
{
	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams(); //--HSHM--190418--
	this->m_configParams = defaultConfigParams;
}
////QR Start

QRMessageData::QRMessageData(
		const AcquirerMessageDataConfigParams& configParams) {
	this->m_Type = common::UNDEFINED;
	this->m_dataContainer = NULL;
	this->m_configParams = configParams;
}
QRMessageData::~QRMessageData() {

}
// get the value of a Field
void QRMessageData::GetFieldValue(uint16_t fieldNum, std::string& fieldValue,
		uint16_t& fieldLength) {
	//	DBGF_TRACE("GetFieldValue %d", fieldNum);
	switch (fieldNum) {
	case QR_AmountTrxn: {
		GetField_AmountTrxn_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Currency: {
		GetField_Currency_Value(fieldValue, fieldLength);
	}
		break;
	case QR_MerchantReference: {
		GetField_MerchantReference_Value(fieldValue, fieldLength);
	}
		break;
	case QR_TahweelQR: {
		GetField_TahweelQR_Value(fieldValue, fieldLength);
	}
		break;
	case QR_mVisaQR: {
		GetField_mVisaQR_Value(fieldValue, fieldLength);
	}
		break;
	case QR_MerchantId: {
		GetField_MerchantId_Value(fieldValue, fieldLength);
	}
		break;
	case QR_TerminalId: {
		GetField_TerminalId_Value(fieldValue, fieldLength);
	}
		break;
	case QR_DateTimeLocalTrxn: {
		GetField_DateTimeLocalTrxn_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Validity: {
		GetField_Validity_Value(fieldValue, fieldLength);
	}
		break;
	case QR_LoyaltyNumber: {
		GetField_LoyaltyNumber_Value(fieldValue, fieldLength);
	}
		break;
	case QR_CustomerLabel: {
		GetField_CustomerLabel_Value(fieldValue, fieldLength);
	}
		break;
	case QR_PurposeOfTransaction: {
		GetField_PurposeOfTransaction_Value(fieldValue, fieldLength);
	}
		break;
	case QR_BillNumber: {
		GetField_BillNumber_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Tip: {
		GetField_Tip_Value(fieldValue, fieldLength);
	}
		break;
	case QR_ConvenienceFeeFixed: {
		GetField_ConvenienceFeeFixed_Value(fieldValue, fieldLength);
	}
		break;
	case QR_ConvenienceFeePercentage: {
		GetField_ConvenienceFeePercentage_Value(fieldValue, fieldLength);
	}
		break;
	case QR_SecureHash: {
		GetField_SecureHash_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Message: {
		GetField_Message_Value(fieldValue, fieldLength);
	}
		break;
//				case QR_TxnDate: //Response only field
//				{
//					GetField_TxnDate_Value(fieldValue, fieldLength);
//				}
//					break;
//				case QR_Success: //Response only field
//				{
//					GetField_Success_Value(fieldValue, fieldLength);
//				}
		break;
	case QR_ISOQR: {
		GetField_ISOQR_Value(fieldValue, fieldLength);
	}
		break;
//				case QR_MName: //Response only field
//				{
//					GetField_MName_Value(fieldValue, fieldLength);
//				}
//					break;
	case QR_SystemReference: {
		GetField_SystemReference_Value(fieldValue, fieldLength);
	}
		break;
	case QR_NetworkReference: {
		GetField_NetworkReference_Value(fieldValue, fieldLength);
	}
		break;
//				case QR_RefundReason: //Response only field
//				{
//					GetField_RefundReason_Value(fieldValue, fieldLength);
//				}
//					break;
//				case QR_ReceiverAccountNumber: //Response only field
//				{
//					GetField_ReceiverAccountNumber_Value(fieldValue, fieldLength);
//				}
//					break;
//				case QR_ReceiverName:  //Response only field
//				{
//					GetField_ReceiverName_Value(fieldValue, fieldLength);
//				}
//					break;
//				case QR_ReceiverScheme: //Response only field
//				{
//					GetField_ReceiverScheme_Value(fieldValue, fieldLength);
//				}
//					break;
	case QR_MobileNumber: {
		GetField_MobileNumber_Value(fieldValue, fieldLength);
	}
		break;
//				case QR_IsPaid: //Response only field
//				{
//					GetField_IsPaid_Value(fieldValue, fieldLength);
//				}
//					break;
	case QR_PaidThrough: {
		GetField_PaidThrough_Value(fieldValue, fieldLength);
	}
		break;
//				case QR_Payer:  //Response only field
//				{
//					GetField_Payer_Value(fieldValue, fieldLength);
//				}
//					break;
//				case QR_PayerName:  //Response only field
//				{
//					GetField_PayerName_Value(fieldValue, fieldLength);
//				}
//					break;
//				case QR_Scheme:  //Response only field
//				{
//					GetField_Scheme_Value(fieldValue, fieldLength);
//				}
//					break;
//				case QR_SystemTxnId: //Response only field
//				{
//					GetField_SystemTxnId_Value(fieldValue, fieldLength);
//				}
		break;
	case QR_FetchType:
			GetField_FetchType_Value(fieldValue, fieldLength);
			break;
		case QR_DisplayLength:
			GetField_DisplayLength_Value(fieldValue, fieldLength);
			break;
		case QR_DisplayStart:
			GetField_DisplayStart_Value(fieldValue, fieldLength);
			break;
		case QR_FromDate:
			GetField_FromDate_Value(fieldValue, fieldLength);
			break;
		case QR_ToDate:
			GetField_ToDate_Value(fieldValue, fieldLength);
			break;
	default:
		DBGF_TRACE("GetField[%2d] Failed (unknown Field)!!!", fieldNum);
		return;

	}

	DBGF_TRACE("GetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());

}
// set the value of a Field
void QRMessageData::SetFieldValue(uint16_t fieldNum, std::string fieldValue,
		uint16_t fieldLength) {
	//	DBGF_TRACE("SetFieldValue %d", fieldNum);
	switch (fieldNum) {
	case QR_AmountTrxn: {
		SetField_AmountTrxn_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Currency: {
		SetField_Currency_Value(fieldValue, fieldLength);
	}
		break;
	case QR_MerchantReference: {
		SetField_MerchantReference_Value(fieldValue, fieldLength);
	}
		break;
	case QR_TahweelQR: {
		SetField_TahweelQR_Value(fieldValue, fieldLength);
	}
		break;
	case QR_mVisaQR: {
		SetField_mVisaQR_Value(fieldValue, fieldLength);
	}
		break;
//			case QR_MerchantId: //Request only field
//			{
//				SetField_MerchantId_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_TerminalId: //Request only field
//			{
//				SetField_TerminalId_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_DateTimeLocalTrxn: //Request only field
//			{
//				SetField_DateTimeLocalTrxn_Value(fieldValue, fieldLength);
//			}
		break;
	case QR_Validity: {
		SetField_Validity_Value(fieldValue, fieldLength);
	}
		break;
//			case QR_LoyaltyNumber://Request only field
//			{
//				SetField_LoyaltyNumber_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_CustomerLabel://Request only field
//			{
//				SetField_CustomerLabel_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_PurposeOfTransaction://Request only field
//			{
//				SetField_PurposeOfTransaction_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_BillNumber://Request only field
//			{
//				SetField_BillNumber_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_Tip://Request only field
//			{
//				SetField_Tip_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_ConvenienceFeeFixed://Request only field
//			{
//				SetField_ConvenienceFeeFixed_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_ConvenienceFeePercentage://Request only field
//			{
//				SetField_ConvenienceFeePercentage_Value(fieldValue, fieldLength);
//			}
//				break;
//			case QR_SecureHash: //Request only field
//			{
//				SetField_SecureHash_Value(fieldValue, fieldLength);
//			}
//				break;
	case QR_Message: {
		SetField_Message_Value(fieldValue, fieldLength);
	}
		break;
	case QR_TxnDate: {
		SetField_TxnDate_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Success: {
		SetField_Success_Value(fieldValue, fieldLength);
	}
		break;
	case QR_ISOQR: {
		SetField_ISOQR_Value(fieldValue, fieldLength);
	}
		break;
	case QR_MName: {
		SetField_MName_Value(fieldValue, fieldLength);
	}
		break;
	case QR_SystemReference: {
		SetField_SystemReference_Value(fieldValue, fieldLength);
	}
		break;
	case QR_NetworkReference: {
		SetField_NetworkReference_Value(fieldValue, fieldLength);
	}
		break;
//			case QR_RefundReason: //Request only field
//			{
//				SetField_RefundReason_Value(fieldValue, fieldLength);
//			}
//				break;
	case QR_ReceiverAccountNumber: {
		SetField_ReceiverAccountNumber_Value(fieldValue, fieldLength);
	}
		break;
	case QR_ReceiverName: {
		SetField_ReceiverName_Value(fieldValue, fieldLength);
	}
		break;
	case QR_ReceiverScheme: {
		SetField_ReceiverScheme_Value(fieldValue, fieldLength);
	}
		break;
	case QR_MobileNumber: {
		SetField_MobileNumber_Value(fieldValue, fieldLength);
	}
		break;
	case QR_IsPaid: {
		SetField_IsPaid_Value(fieldValue, fieldLength);
	}
		break;
	case QR_PaidThrough: {
		SetField_PaidThrough_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Payer: {
		SetField_Payer_Value(fieldValue, fieldLength);
	}
		break;
	case QR_PayerName: {
		SetField_PayerName_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Scheme: {
		SetField_Scheme_Value(fieldValue, fieldLength);
	}
		break;
	case QR_SystemTxnId: {
		SetField_SystemTxnId_Value(fieldValue, fieldLength);
	}
		break;
	case QR_IsTahweelQR: {
		SetField_IsTahweelQR_Value(fieldValue, fieldLength);
	}
		break;
	case QR_IsmVisaQR: {
		SetField_IsmVisaQR_Value(fieldValue, fieldLength);
	}
		break;
	case QR_Transactions: {
		SetField_Transactions_Value(fieldValue, fieldLength);
	}
	   break;
	default:
		DBGF_TRACE("SetField[%2d] Failed (unknown Field)!!!", fieldNum);
		return;

	}

	DBGF_TRACE("SetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());

}

void QRMessageData::setTransactionDataContainer(
		transaction::GenericDataContainer* /*[in]*/TxnDataContainer) {
	m_dataContainer = TxnDataContainer;
}

transaction::GenericDataContainer* QRMessageData::getTransactionDataContainer(
		void) {
	return m_dataContainer;
}

//	void setMessageParams(MessageParams* /*[in]*/MsgDef){}

void QRMessageData::Initialize(void) {
}

void QRMessageData::GetRequestData(
		std::map<std::string, std::string> &ReqData) {
	ReqData = RequestData;
}

void QRMessageData::GetResponseData(
		std::map<std::string, std::string> &RespData) {
	RespData = ResponseData;
}

/*
 *	 |           		  |         |     	|    |
 AmountTrxn 		  | Integer | 1-15	| M  | The amount in piasters to be
 |     	|    |encoded at QR data and should
 |     	|    |be greater than zero
 */
void QRMessageData::GetField_AmountTrxn_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_AmountTrxn, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_AmountTrxn]] = fieldValue;
	DBGF_TRACE("GetField_AmountTrxn_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());

}
void QRMessageData::SetField_AmountTrxn_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 1) || (fieldValue.length() > 15)) {
		DBGF_TRACE("SetField_AmountTrxn_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_AmountTrxn]] = fieldValue;

	DBGF_TRACE("SetField_AmountTrxn_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 Currency   		  | Integer | 3-3 	| M  | The Transaction Currency shall
 |    	|    | conform to [ISO 4217] and shall
 |	  	|    | contain the 3-digit numeric
 |	  	|    | representation of the currency.
 |	  	|    | For example, EGP is
 |	  	|    | represented by the value "818"
 */
void QRMessageData::GetField_Currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_Currency, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_Currency]] = fieldValue;
	DBGF_TRACE("GetField_Currency_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_Currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if (fieldValue.length() != 3) {
		DBGF_TRACE("SetField_Currency_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_Currency]] = fieldValue;

	DBGF_TRACE("SetField_Currency_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 MerchantReference | String  | 0-300 | O  | Merchant Reference for this
 | transaction
 */
void QRMessageData::GetField_MerchantReference_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_MerchantReference, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_MerchantReference]] = fieldValue;
	DBGF_TRACE(
			"GetField_MerchantReference_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_MerchantReference_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {

	if (fieldValue.length() > 300) {
		DBGF_TRACE(
				"SetField_MerchantReference_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_MerchantReference]] = fieldValue;

	DBGF_TRACE(
			"SetField_MerchantReference_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*
 -------------------------------------------------------------------
 TahweelQR 		  | Boolean | 4-5   | M  | QR to contain Tahweel
 | merchant data
 */
void QRMessageData::GetField_TahweelQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_TahweelQR, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_TahweelQR]] = fieldValue;
	DBGF_TRACE("GetField_TahweelQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_TahweelQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 4) || (fieldValue.length() > 5)) {
		DBGF_TRACE("SetField_TahweelQR_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_TahweelQR]] = fieldValue;

	DBGF_TRACE("SetField_TahweelQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 mVisaQR 		  | Boolean | 4-5   | M  | QR to contain mVisa merchant
 */
void QRMessageData::GetField_mVisaQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_mVisaQR, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_mVisaQR]] = fieldValue;
	DBGF_TRACE("GetField_mVisaQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_mVisaQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 4) || (fieldValue.length() > 5)) {
		DBGF_TRACE("SetField_mVisaQR_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_mVisaQR]] = fieldValue;

	DBGF_TRACE("SetField_mVisaQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*												data
 --------------------------------------------------------------------
 MerchantId 		  | String 	| 11-18 | M  | The UPG merchant ID
 */
void QRMessageData::GetField_MerchantId_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_MerchantId, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_MerchantId]] = fieldValue;
	DBGF_TRACE("GetField_MerchantId_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 TerminalId 		  | String  | 6-8   | M  | The UPG terminal ID
 */
void QRMessageData::GetField_TerminalId_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {

	m_dataContainer->GetDataString(TAG_UPG_TerminalId, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_TerminalId]] = fieldValue;
	DBGF_TRACE("GetField_TerminalId_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 DateTimeLocalTrxn | String  | 12-12 | M  | The request execution date and
 time with format
 �YYMMDDHHMMSS� and it
 should be unique per terminal
 requests
 */
void QRMessageData::GetField_DateTimeLocalTrxn_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	DBGF_TRACE("GetField_AmountTrxn_Value");
//		char buffer[12 + 1] = { 0 };
//		memset(buffer,0,sizeof(buffer));
//		struct tm UMTDateAndTime = { 0 };
//
//		time_t t = time(0);
//		struct tm *dateTime = ::localtime(&t);
//		assert(dateTime != NULL);
//
//		dateTime->tm_mon += 1;
//		dateTime->tm_year += 1900;
//
//		DBGF_TRACE("Day:%d Mon:%d year:%d  HH:%d MM:%d SS:%d", dateTime->tm_mday, dateTime->tm_mon,
//				dateTime->tm_year,dateTime->tm_hour,dateTime->tm_min,dateTime->tm_sec);
//
//
//		strftime(buffer,sizeof(buffer),"%y%m%%d%H%M%S",dateTime);

//	   fieldValue.clear();
//		fieldValue.append(buffer);
//		fieldLength = fieldValue.length();

	m_dataContainer->GetDataString(TAG_UPG_DateTimeLocalTrxn, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_DateTimeLocalTrxn]] = fieldValue;
	DBGF_TRACE(
			"GetField_DateTimeLocalTrxn_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 Validity 		  | String  | 0-15   | O |Transaction validity in minutes.
 If not provided, defaults to
 system default configuration
 ConsumerMobileNumber String 0-25 O Encode consumer mobile
 number at QR data. To prompt
 the consumer for this value,
 please set field value with
 "***".
 */
void QRMessageData::GetField_Validity_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_Validity, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_Validity]] = fieldValue;
	DBGF_TRACE("GetField_Validity_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_Validity_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if (fieldValue.length() > 15) {
		DBGF_TRACE("SetField_Validity_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_Validity]] = fieldValue;

	DBGF_TRACE("SetField_Validity_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 LoyaltyNumber     | String  | 0-25   | O |Encode loyalty number at QR
 data. To prompt the consumer
 for this value, please set field
 value with "***".
 */
void QRMessageData::GetField_LoyaltyNumber_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_LoyaltyNumber, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_LoyaltyNumber]] = fieldValue;
	DBGF_TRACE("GetField_LoyaltyNumber_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 CustomerLabel 	  | String  | 0-25   | O | Encode customer label at QR
 data. To prompt the consumer
 for this value, please set field
 value with "***".
 */
void QRMessageData::GetField_CustomerLabel_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_CustomerLabel, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_CustomerLabel]] = fieldValue;
	DBGF_TRACE("GetField_CustomerLabel_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 PurposeOfTransaction | String  | 0-25  | O |Encode purpose of transaction
 at QR data. To prompt the
 consumer for this value, please
 set field value with "***".
 */
void QRMessageData::GetField_PurposeOfTransaction_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_PurposeOfTransaction, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_PurposeOfTransaction]] = fieldValue;
	DBGF_TRACE(
			"GetField_PurposeOfTransaction_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 BillNumber 	       | String  | 0-25   | O | Encode bill number at QR data.
 To prompt the consumer for
 this value, please set field value
 with "***".
 */
void QRMessageData::GetField_BillNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {

	m_dataContainer->GetDataString(TAG_UPG_BillNumber, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_BillNumber]] = fieldValue;
	DBGF_TRACE("GetField_BillNumber_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 Tip				   |  Boolean| 4-5    | C | Encode special value at QR to
 have mobile application to
 prompt the consumer to input
 tip amount. Absent if the
 request has
 ConvenienceFeeFixed or
 ConvenienceFeePercentage
 */
void QRMessageData::GetField_Tip_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {

	m_dataContainer->GetDataString(TAG_UPG_Tip, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_Tip]] = fieldValue;
	DBGF_TRACE("GetField_Tip_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 ConvenienceFeeFixed |Decimal | 1-15  | C  |The convenience fee fixed
 amount in piasters to be
 encoded at QR data. Absent if
 the request Tip enabled or has
 ConvenienceFeePercentage
 */
void QRMessageData::GetField_ConvenienceFeeFixed_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_ConvenienceFeeFixed, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_ConvenienceFeeFixed]] = fieldValue;
	DBGF_TRACE(
			"GetField_ConvenienceFeeFixed_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*--------------------------------------------------------------------
 ConvenienceFeePercentage | Decimal | 1-5  | C  |The convenience fee
 percentage to be encoded at
 QR data. Only two decimal
 places allowed. Absent if the
 request Tip enabled or has
 ConvenienceFeeFixed
 */
void QRMessageData::GetField_ConvenienceFeePercentage_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_ConvenienceFeePercentage,
			fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_ConvenienceFeePercentage]] = fieldValue;
	DBGF_TRACE(
			"GetField_ConvenienceFeePercentage_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*
 --------------------------------------------------------------------
 SecureHash  			| String  | 20-250  | M  |	A keyed hash message
 authorization code (HMAC) is aD
 */
void QRMessageData::GetField_SecureHash_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	std::string lLocalDateTime;
	std::string lTerminal;
	std::string lMerchant;
	std::string lHashKeyAscii;
	char lSecureHashAscii[100];

	unsigned char SEC_HA_HEX[150];
	memset(SEC_HA_HEX, '\0', sizeof(SEC_HA_HEX));
	char lHashKeyBin[150];
	std::string lFormattedValue_Ascii;
	int lHashKeyBin_len = 0;
	unsigned int SEC_HA_Len = 0;

	memset(lHashKeyBin, 0, sizeof(lHashKeyBin));
	memset(lSecureHashAscii, 0, sizeof(lSecureHashAscii));
	m_dataContainer->GetDataString(TAG_UPG_DateTimeLocalTrxn, lLocalDateTime);
	m_dataContainer->GetDataString(TAG_UPG_MerchantId, lMerchant);
	m_dataContainer->GetDataString(TAG_UPG_TerminalId, lTerminal);
	m_dataContainer->GetDataString(TAG_UPG_HASHKEY, lHashKeyAscii);
	lFormattedValue_Ascii = "DateTimeLocalTrxn=" + lLocalDateTime
			+ "&MerchantId=" + lMerchant + "&TerminalId=" + lTerminal;

	utility::bcd::ascii_to_hex_buffer((unsigned char *) lHashKeyAscii.c_str(),
			(unsigned char *) lHashKeyBin, &lHashKeyBin_len);

	DBGF_TRACE("lHashKeyAscii - lHashKeyAscii: %s length %d  binLength : %d",
			lHashKeyAscii.c_str(), lHashKeyAscii.length(), lHashKeyBin_len);

	HMAC(EVP_sha256(), lHashKeyBin, lHashKeyBin_len,
			(const unsigned char *) lFormattedValue_Ascii.c_str(),
			lFormattedValue_Ascii.length(), SEC_HA_HEX, &SEC_HA_Len);
	utility::hex2asc((unsigned char *) lSecureHashAscii,
			(unsigned char *) SEC_HA_HEX, SEC_HA_Len);
	fieldValue += lSecureHashAscii;
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_SecureHash]] = fieldValue;
	DBGF_TRACE("GetField_SecureHash_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());

}

/*
 --------------------------------------------------------------------

 Message 				  String     0-250   M  The message describes the
 transaction execution result
 */
void QRMessageData::GetField_Message_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_Message, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_Message]] = fieldValue;
	DBGF_TRACE("GetField_Message_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_Message_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if (fieldValue.length() > 250) {
		DBGF_TRACE("SetField_Message_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_Message]] = fieldValue;

	DBGF_TRACE("SetField_Message_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*
 TxnDate 				  String      12-12   O The QR transaction initiation
 datetime
 */
void QRMessageData::SetField_TxnDate_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if (fieldValue.length() != 12) {
		DBGF_TRACE("SetField_TxnDate_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_TxnDate]] = fieldValue;

	DBGF_TRACE("SetField_TxnDate_Value %s - fieldLength %d  fieldValue : %s",
			QR_FIELDS_STR[QR_TxnDate].c_str(), fieldLength, fieldValue.c_str());
}

/*
 Success     			  Boolean      4-5    M  True, if the QR transaction initiated
 successfully
 */
void QRMessageData::SetField_Success_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {

	if ((fieldValue.length() < 4) || (fieldValue.length() > 5)) {
		DBGF_TRACE("SetField_Success_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_Success]] = fieldValue;

	DBGF_TRACE("SetField_Success_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*
 ISOQR 	                  String     150-500  M  The QR code formatted in ISO.
 */
void QRMessageData::GetField_ISOQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {

	m_dataContainer->GetDataString(TAG_UPG_ISOQR, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_ISOQR]] = fieldValue;
	DBGF_TRACE("GetField_ISOQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_ISOQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 150) || (fieldValue.length() > 500)) {
		DBGF_TRACE("SetField_ISOQR_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_ISOQR]] = fieldValue;

	DBGF_TRACE("SetField_ISOQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*
 MName       			  String      1-250   M The UPG merchant name
 */
void QRMessageData::SetField_MName_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 1) || (fieldValue.length() > 250)) {
		DBGF_TRACE("SetField_MName_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_MName]] = fieldValue;

	DBGF_TRACE("SetField_MName_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*
 SystemReference 		  Integer     1-10    M  QR initiated UPG transaction ID.
 This fields will be used at check
 payment status request so that in
 success payment it enables you to
 replace QR with transaction
 receipt. Also, this field value is
 encoded at QR data as Reference
 label and consumer mobile
 application send it back to backend
 server for transaction
 confirmation.
 */
void QRMessageData::GetField_SystemReference_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_SystemReference, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_SystemReference]] = fieldValue;
	DBGF_TRACE(
			"GetField_SystemReference_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_SystemReference_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	if ((fieldValue.length() < 1) || (fieldValue.length() > 10)) {
		DBGF_TRACE(
				"SetField_SystemReference_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_SystemReference]] = fieldValue;

	DBGF_TRACE(
			"SetField_SystemReference_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*----------------------------------------------------------------------
 NetworkReference 		  String 		10-36 M Tahweel transaction ID in case of
 original transaction is Tahweel
 transaction. Or mVisa reference
 number in case of original
 transaction is mVisa transaction.
 Absent if the request includes value
 for TxnId
 */
void QRMessageData::GetField_NetworkReference_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_NetworkReference, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_NetworkReference]] = fieldValue;
	DBGF_TRACE(
			"GetField_NetworkReference_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_NetworkReference_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	if ((fieldValue.length() < 10) || (fieldValue.length() > 36)) {
		DBGF_TRACE(
				"SetField_NetworkReference_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_NetworkReference]] = fieldValue;

	DBGF_TRACE(
			"SetField_NetworkReference_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------
 RefundReason    		String          0-250 O The refund reason
 */
void QRMessageData::GetField_RefundReason_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_RefundReason, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_RefundReason]] = fieldValue;
	DBGF_TRACE("GetField_RefundReason_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------
 ReceiverAccountNumber   String           9-14 O Registered
 Consumer/Merchant Mobile
 Number or Merchant Id for
 Tahweel transactions and
 masked mVisa card number
 for mVisa transactions
 */
void QRMessageData::SetField_ReceiverAccountNumber_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {

	if ((fieldValue.length() < 9) || (fieldValue.length() > 14)) {
		DBGF_TRACE(
				"SetField_ReceiverAccountNumber_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_ReceiverAccountNumber]] = fieldValue;

	DBGF_TRACE(
			"SetField_ReceiverAccountNumber_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 ReceiverName 			String 			1-64 O Receiver consumer name as
 per receiver scheme response
 for Tahweel transactions or
 receiver name for mVisa
 transactions
 */
void QRMessageData::SetField_ReceiverName_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {

	if ((fieldValue.length() == 0) || (fieldValue.length() > 64)) {
		DBGF_TRACE(
				"SetField_ReceiverName_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_ReceiverName]] = fieldValue;

	DBGF_TRACE("SetField_ReceiverName_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 ReceiverScheme 			String 			3-20 O Receiver Tahweel Scheme
 Name
 */
void QRMessageData::SetField_ReceiverScheme_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {

	if ((fieldValue.length() < 3) || (fieldValue.length() > 20)) {
		DBGF_TRACE(
				"SetField_ReceiverScheme_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_ReceiverScheme]] = fieldValue;

	DBGF_TRACE(
			"SetField_ReceiverScheme_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 MobileNumber 			String 			9-14 M (consumer mobile number,
 or merchant mobile
 number, or Tahweel
 merchant ID) registered at
 Tahweel to receive the R2P
 request
 */
void QRMessageData::GetField_MobileNumber_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_MobileNumber, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_MobileNumber]] = fieldValue;
	DBGF_TRACE("GetField_MobileNumber_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_MobileNumber_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {

	if ((fieldValue.length() < 9) || (fieldValue.length() > 14)) {
		DBGF_TRACE(
				"SetField_MobileNumber_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_MobileNumber]] = fieldValue;

	DBGF_TRACE("SetField_MobileNumber_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 IsPaid 					Boolean          4-5 M Transaction payment
 status
 */
void QRMessageData::SetField_IsPaid_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 4) || (fieldValue.length() > 5)) {
		DBGF_TRACE("SetField_IsPaid_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_IsPaid]] = fieldValue;

	DBGF_TRACE("SetField_IsPaid_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 PaidThrough 			String 			4-50 M The source of transaction
 execution (Card, Tahweel,
 mVisa)

 */
void QRMessageData::GetField_PaidThrough_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_PaidThrough, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_PaidThrough]] = fieldValue;
	DBGF_TRACE("GetField_PaidThrough_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void QRMessageData::SetField_PaidThrough_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 4) || (fieldValue.length() > 50)) {
		DBGF_TRACE("SetField_PaidThrough_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_PaidThrough]] = fieldValue;

	DBGF_TRACE("SetField_PaidThrough_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 Payer 					String 			9-16 O Masked card number in
 case of (card or mVisa)
 transaction or (mobile
 number or Tahweel
 merchant ID) in case of
 Tahweel transaction
 */
void QRMessageData::SetField_Payer_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {

	if ((fieldValue.length() < 9) || (fieldValue.length() > 16)) {
		DBGF_TRACE("SetField_Payer_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_Payer]] = fieldValue;

	DBGF_TRACE("SetField_Payer_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 PayerName 				String        0-100 O payer name that
 confirmed/paid the
 transaction
 */
void QRMessageData::SetField_PayerName_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if (fieldValue.length() > 100) {
		DBGF_TRACE("SetField_PayerName_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_PayerName]] = fieldValue;

	DBGF_TRACE("SetField_PayerName_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 Scheme 					String 		  3-20  O  payer Tahweel Scheme
 Name for Tahweel
 transactions
 */
void QRMessageData::SetField_Scheme_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 3) || (fieldValue.length() > 20))
		DBGF_TRACE("SetField_Scheme_Value - fieldLength %d out of range!!",
				fieldLength);
	ResponseData[QR_FIELDS_STR[QR_Scheme]] = fieldValue;

	DBGF_TRACE("SetField_Scheme_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 SystemTxnId 			String 		  10-14 O The transaction Id in UPG.

 */
void QRMessageData::SetField_SystemTxnId_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 10) || (fieldValue.length() > 14))
		DBGF_TRACE("SetField_SystemTxnId_Value - fieldLength %d out of range!!",
				fieldLength);
	ResponseData[QR_FIELDS_STR[QR_SystemTxnId]] = fieldValue;

	DBGF_TRACE("SetField_SystemTxnId_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 IsTahweelQR 			Boolean		 4-5 M True if the returned QR contain
 Tahweel block
 */
void QRMessageData::SetField_IsTahweelQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 4) || (fieldValue.length() > 5)) {
		DBGF_TRACE("SetField_IsTahweelQR_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_IsTahweelQR]] = fieldValue;

	DBGF_TRACE("SetField_IsTahweelQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*-----------------------------------------------------------------------

 IsmVisaQR 				Boolean 	4-5 M True if the returned QR contain
 mVisa block
 */
void QRMessageData::SetField_IsmVisaQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	if ((fieldValue.length() < 4) || (fieldValue.length() > 5)) {
		DBGF_TRACE("SetField_IsmVisaQR_Value - fieldLength %d out of range!!",
				fieldLength);
	}
	ResponseData[QR_FIELDS_STR[QR_IsmVisaQR]] = fieldValue;

	DBGF_TRACE("SetField_IsmVisaQR_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
/*FetchType 					String 		1-1 					M 				0 = Fetch by Transaction
 Number
 1 = Fetch for Merchant
 2 = Fetch within dates range
 */
void QRMessageData::GetField_FetchType_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_FetchType, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_FetchType]] = fieldValue;
	DBGF_TRACE("GetField_FetchType_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
/*DisplayLength 				String 		1-5	 				M 				Number of Transactions
 required to be returned for the
 request
 */
void QRMessageData::GetField_DisplayLength_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_DisplayLength, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_DisplayLength]] = fieldValue;
	DBGF_TRACE("GetField_DisplayLength_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
/*DisplayStart 					String 		1-5 					M 				The index to start fetch data
 from
 */
void QRMessageData::GetField_DisplayStart_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	//m_dataContainer->GetDataString(TAG_UPG_DisplayStart, fieldValue);
	fieldValue="0";
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_DisplayStart]] = fieldValue;
	DBGF_TRACE("GetField_DisplayStart_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

/*DateFrom 			String 				12-12 				O 				The transaction execution date
 and time with format
 �yyyyMMdd� to start search
 from
 -----------------------------------------------------------------------

 */
void QRMessageData::GetField_FromDate_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_DateFrom, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_FromDate]] = fieldValue;
	DBGF_TRACE("GetField_DateFromt_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
/*DateTo 					String 				12-12 				O 				The transaction execution date
 and time with format
 �yyyyMMdd� to end search to
 -----------------------------------------------------------------------

 */
void QRMessageData::GetField_ToDate_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	m_dataContainer->GetDataString(TAG_UPG_DateTo, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[QR_FIELDS_STR[QR_ToDate]] = fieldValue;
	DBGF_TRACE("GetField_DateTo_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
/*Transactions
 *The array of transactions returned from
 applying search parameters
 */

void QRMessageData::SetField_Transactions_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	ResponseData[QR_FIELDS_STR[QR_Transactions]] = fieldValue;
	DBGF_TRACE("SetField_Transactions_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
////QR End

///RM start

RM_MessageData::RM_MessageData(
		const AcquirerMessageDataConfigParams& configParams) {
	this->m_Type = common::UNDEFINED;
	this->m_dataContainer = NULL;
	this->m_configParams = configParams;
}
RM_MessageData::~RM_MessageData() {

}
// get the value of a Field
void RM_MessageData::GetFieldValue(uint16_t fieldNum, std::string& fieldValue,
		uint16_t& fieldLength) {
	//	DBGF_TRACE("GetFieldValue %d", fieldNum);
	switch (fieldNum) {
	case RM_Vendor:
		GetField_Vendor_Value(fieldValue, fieldLength);
		break;
	case RM_TermType:
		GetField_TermType_Value(fieldValue, fieldLength);
		break;
	case RM_TermSerial:
		GetField_TermSerial_Value(fieldValue, fieldLength);
		break;
	case RM_StatMsgInterval:
		GetField_StatMsgInterval_Value(fieldValue, fieldLength);
		break;
	case RM_Software_Ver:
		GetField_Software_Ver_Value(fieldValue, fieldLength);
		break;
	case RM_Software_UTD:
		GetField_Software_UTD_Value(fieldValue, fieldLength);
		break;
	case RM_Software_LUDT:
		GetField_Software_LUDT_Value(fieldValue, fieldLength);
		break;
	case RM_Firmware_Ver:
		GetField_Firmware_Ver_Value(fieldValue, fieldLength);
		break;
	case RM_Firmware_UTD:
		GetField_Firmware_UTD_Value(fieldValue, fieldLength);
		break;
	case RM_Firmware_LUDT:
		GetField_Firmware_LUDT_Value(fieldValue, fieldLength);
		break;
	case RM_AppData:
		GetField_AppData_Value(fieldValue, fieldLength);
		break;
	case RM_TermID:
		GetField_TermID_Value(fieldValue, fieldLength);
		break;
	case RM_MerchantID:
		GetField_MerchantID_Value(fieldValue, fieldLength);
		break;
	case RM_MasterApp:
		GetField_MasterApp_Value(fieldValue, fieldLength);
		break;
	case RM_Config_Ver:
		GetField_Config_Ver_Value(fieldValue, fieldLength);
		break;
	case RM_Config_UTD:
		GetField_Config_UTD_Value(fieldValue, fieldLength);
		break;
	case RM_TraceNo:
		GetField_TraceNo_Value(fieldValue, fieldLength);
		break;
	case RM_Config_LUDT:
		GetField_Config_LUDT_Value(fieldValue, fieldLength);
		break;
	case RM_BatchData:
		GetField_BatchData_Value(fieldValue, fieldLength);
		break;
	case RM_TNeeded:
		GetField_TNeeded_Value(fieldValue, fieldLength);
		break;
	case RM_TEnquiry:
		GetField_TEnquiry_Value(fieldValue, fieldLength);
		break;
	case RM_TChoosed:
		GetField_TChoosed_Value(fieldValue, fieldLength);
		break;
	case RM_TicketID:
		GetField_TicketID_Value(fieldValue, fieldLength);
		break;
	case RM_AutoTicket:
		GetField_AutoTicket_Value(fieldValue, fieldLength);
		break;
	case RM_TVisit:
		GetField_TVisit_Value(fieldValue, fieldLength);
		break;
	case RM_TVisitorId:
		GetField_TVisitorId_Value(fieldValue, fieldLength);
		break;
	case RM_SimData:
		GetField_SimData_Value(fieldValue, fieldLength);
		break;
	case RM_CellTowersData:
		GetField_CellTowersData_Value(fieldValue, fieldLength);
		break;

	default:
		DBGF_TRACE("GetField[%2d] Failed (unknown Field)!!!", fieldNum);
		return;

	}

	DBGF_TRACE("GetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());
}

// set the value of a Field
void RM_MessageData::SetFieldValue(uint16_t fieldNum, std::string fieldValue,
		uint16_t fieldLength) {
	switch (fieldNum) {

	default:
		DBGF_TRACE("SetField[%2d] Failed (unknown Field)!!!", fieldNum);
		return;

	}

	DBGF_TRACE("SetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());

}

void RM_MessageData::setTransactionDataContainer(
		transaction::GenericDataContainer* /*[in]*/TxnDataContainer) {
	m_dataContainer = TxnDataContainer;
}
transaction::GenericDataContainer* RM_MessageData::getTransactionDataContainer(
		void) {

	return m_dataContainer;

}

void RM_MessageData::Initialize(void) {
	RequestData.clear();
	ResponseData.clear();
}

void RM_MessageData::GetRequestData(
		std::map<std::string, std::string> &ReqData) {
	ReqData = RequestData;
}

void RM_MessageData::GetResponseData(
		std::map<std::string, std::string> &RespData) {
	RespData = ResponseData;
}

void RM_MessageData::GetField_Vendor_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "Verifone";
	fieldLength = fieldValue.length();

	DBGF_TRACE("GetField_Vendor_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TermType_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {

	int result = vfisysinfo::sysGetPropertyString(
			vfisysinfo::SYS_PROP_HW_MODEL_NAME, fieldValue);
	fieldLength = fieldValue.length();

	DBGF_TRACE("GetField_TermType_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TermSerial_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	int result = vfisysinfo::sysGetPropertyString(
			vfisysinfo::SYS_PROP_HW_SERIALNO, fieldValue);
	fieldLength = fieldValue.length();

	DBGF_TRACE("GetField_TermSerial_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_StatMsgInterval_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	fieldValue = "000100";
	fieldLength = fieldValue.length();
	DBGF_TRACE(
			"GetField_StatMsgInterval_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_Software_Ver_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	config::IConfigProvider* configProvider =
			AppComponents::getInstance()->getConfig();
	if (configProvider) {
		std::string strConfigParam;
		int iConfigParam = 0;
		long lConfigParam = 0L;
		strConfigParam.clear();
		if ((configProvider->get(config::CONFIG_TERMINAL_SW_VER, strConfigParam)
				== true) && (strConfigParam != "NA")) {
			fieldValue = strConfigParam; //CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL = "0000"
		}
	}
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Software_Ver_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_Software_UTD_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	fieldValue = "true";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Software_UTD_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());

}

void RM_MessageData::GetField_Software_LUDT_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	fieldValue = "26/08/2020 07:00:00";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Software_LUDT_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_Firmware_Ver_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	int result = vfisysinfo::sysGetPropertyString(
			vfisysinfo::SYS_PROP_OS_VERSION, fieldValue);
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Firmware_Ver_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_Firmware_UTD_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	fieldValue = "true";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Firmware_UTD_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

void RM_MessageData::GetField_Firmware_LUDT_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	fieldValue = "26/08/2020 07:00:00";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Firmware_LUDT_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

void RM_MessageData::GetField_AppData_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	vfiipc::JSObject l_JS_AppData;
	std::string lData;
		lData.clear();
		uint16_t lDate_len = 0;


	//config ludt
		lData.clear();
		lDate_len = 0;
		GetField_Config_LUDT_Value(lData, lDate_len);
		l_JS_AppData(RM_FIELDS_STR[RM_Config_LUDT]) = lData;
	//config UTD
		lData.clear();
		lDate_len = 0;
		GetField_Config_UTD_Value(lData, lDate_len);
		l_JS_AppData(RM_FIELDS_STR[RM_Config_UTD]) = lData;
	//config ver
		lData.clear();
		lDate_len = 0;
		GetField_Config_Ver_Value(lData, lDate_len);
		l_JS_AppData(RM_FIELDS_STR[RM_Config_Ver]) = lData;
	//master app
		lData.clear();
		lDate_len = 0;
		GetField_MasterApp_Value(lData, lDate_len);
		l_JS_AppData(RM_FIELDS_STR[RM_MasterApp]) = lData;
	//merchant id
		lData.clear();
		lDate_len = 0;
		GetField_MerchantID_Value(lData, lDate_len);
		l_JS_AppData(RM_FIELDS_STR[RM_MerchantID]) = lData;
	//terminal id
		lData.clear();
		lDate_len = 0;
		GetField_TermID_Value(lData, lDate_len);
		l_JS_AppData(RM_FIELDS_STR[RM_TermID]) = lData;
	//config app
	//	lData.clear();
	//	lDate_len = 0;
	//	GetField_Config_Ver_Value(lData, lDate_len);
	//	l_JS_AppData[0](RM_FIELDS_STR[RM_Config_Ver]) = lData;

	//trace no
	//		lData.clear();
	//		lDate_len=0;
	//		GetField_TraceNo_Value(lData,lDate_len);
	//		l_JS_AppData[0](RM_FIELDS_STR[RM_TraceNo])=lData;


	vfiipc::JSObject LL_data;
	LL_data[0]=l_JS_AppData;
	fieldValue = LL_data.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_AppDataprepare_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
// batch data for now set it static
/*lData.clear();
	lDate_len = 0;
	GetField_BatchData_Value(lData, lDate_len);
	vfiipc::JSObject lBatchData;
	if (lBatchData.load(lData)) {
		l_JS_AppData[0](RM_FIELDS_STR[RM_BatchData]) = lBatchData;
	}*/

	DBGF_TRACE("GetField_AppData_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TermID_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	config::IConfigProvider* configProvider =
			AppComponents::getInstance()->getConfig();
	if (configProvider) {
		std::string strConfigParam;
		int iConfigParam = 0;
		long lConfigParam = 0L;
		strConfigParam.clear();
		if ((configProvider->get(config::CONFIG_ACQUIRER_TERMINAL_ID,
				strConfigParam) == true) && (strConfigParam != "NA")) {
			fieldValue = strConfigParam;
		}
	}
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TermID_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_MerchantID_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	config::IConfigProvider* configProvider =
			AppComponents::getInstance()->getConfig();
	if (configProvider) {
		std::string strConfigParam;
		int iConfigParam = 0;
		long lConfigParam = 0L;
		strConfigParam.clear();
		if ((configProvider->get(
				config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID,
				strConfigParam) == true) && (strConfigParam != "NA")) {
			fieldValue = strConfigParam;
		}
	}
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_MerchantID_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_MasterApp_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "true";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_MasterApp_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_Config_Ver_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	config::IConfigProvider* configProvider =
			AppComponents::getInstance()->getConfig();
	if (configProvider) {
		std::string strConfigParam;
		int iConfigParam = 0;
		long lConfigParam = 0L;
		strConfigParam.clear();
		if ((configProvider->get(config::CONFIG_TERMINAL_SW_VER, strConfigParam)
				== true) && (strConfigParam != "NA")) {
			fieldValue = strConfigParam;
		}
	}
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Config_Ver_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_Config_UTD_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "true";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Config_UTD_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TraceNo_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue.clear();
//fieldValue = "null";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TraceNo_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_Config_LUDT_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	fieldValue = "26/08/2020 07:00:00";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_Config_LUDT_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_BatchData_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	vfiipc::JSObject l_JS_BatchData;
	l_JS_BatchData[0](RM_FIELDS_STR[RM_BatchNo]) = "1";
	l_JS_BatchData[0](RM_FIELDS_STR[RM_ApprovedTrans]) = "5";
	l_JS_BatchData[0](RM_FIELDS_STR[RM_RejectedTrans]) = "0";

	fieldValue = l_JS_BatchData.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_BatchData_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TNeeded_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "false";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TNeeded_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TEnquiry_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "false";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TEnquiry_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TChoosed_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "1";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TChoosed_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TicketID_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "0";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TicketID_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_AutoTicket_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "0";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_AutoTicket_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TVisit_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "false";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TVisit_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_TVisitorId_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	fieldValue = "0";
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_TVisitorId_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_SimData_Value(/*[out]*/std::string& fieldValue, /*[out]*/
uint16_t& fieldLength) {
	vfiipc::JSObject l_JS_SimData;
	char lData[100];
	char SimData[500];
	std::string lData2;
	std::string l_int_Data;
	com_ErrorCodes com_errno;
	memset(SimData, 0, sizeof(SimData));

	//current SIM
	///////////////////////////////////////////////////////////////////
	int selectedSIM =-1;
	 com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&selectedSIM,&com_errno);
	l_JS_SimData(RM_FIELDS_STR[RM_CurrentSim]) = selectedSIM;
	//////////////////////////////////////////////////////////////////
	//local IP
	struct com_NetworkInterfaceInfo *netinfo = NULL;
			int ret;
			const char* scope;
			ret = com_GetNetworkInterfaceInfo(COM_INTERFACE_GPRS0 , &netinfo, &com_errno);
			if (ret == -1) {
			    LOGF_TRACE("Failed to get the interface Info of ETH0");
			    l_JS_SimData(RM_FIELDS_STR[RM_LocalIP]) = "NULL";
			    }
			else
			{
			std::string IP_AD =netinfo->IPV4_Addr;
		    l_JS_SimData(RM_FIELDS_STR[RM_LocalIP]) = IP_AD;

			}
			com_NetworkInterfaceInfo_Free(netinfo);
	/////////////////////////////////////////////////////////////////
	//SimChangedCount
			l_JS_SimData(RM_FIELDS_STR[RM_SimChangedCount]) = "0";
	////////////////////////////////////////////////////////////////
	////SimMCCMNC
	memset(lData, 0, sizeof(lData));
	com_GetDevicePropertyString(COM_PROP_GSM_MCC, lData, sizeof(lData) - 1,
				&com_errno);
	com_GetDevicePropertyString(COM_PROP_GSM_MNC, &(lData[strlen(lData)]),
					sizeof(lData) - strlen(lData) - 1, &com_errno);
	l_JS_SimData(RM_FIELDS_STR[RM_SimMCCMNC]) = lData;
    ////////////////////////////////////////////////////////////////
	// SIMSerial
	memset(lData, 0, sizeof(lData));
	com_GetDevicePropertyString(COM_PROP_GSM_SIM_ID, lData, sizeof(lData) - 1,
			&com_errno);

	l_JS_SimData(RM_FIELDS_STR[RM_SimSerial]) = lData;
    ////////////////////////////////////////////////////////////////
   //SimSuccConnCount
	l_JS_SimData(RM_FIELDS_STR[RM_SimSuccConnCount]) = "5";
	//////////////////////////////////////////////////////////////

	/////////////////////////////////////////////////////////////
	/*com_IPConfig lIPConfig;
	std::string profile = "";
	profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(
			common::ActiveMediaModes::RM);
	if (0== com_AttachNetwork(
					AppComponents::getInstance()->getNetworkProfile()->gitProfileProp(
							profile, common::ProfileProps::NETWORK).c_str(),
					&com_errno)) {
		l_JS_SimData(RM_FIELDS_STR[RM_LocalIP]) = lIPConfig.ip_addr;
	}*/
	vfiipc::JSObject l_JS_SimData_1;
	l_JS_SimData_1[0]=l_JS_SimData;
	fieldValue = l_JS_SimData_1.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_SimData_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void RM_MessageData::GetField_CellTowersData_Value(
/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength) {
	vfiipc::JSObject l_JS_CellTowersData;
	char lData[500];
	int l_int_Data;
	long long LongData=-1;
	// check presence of SIM card
	com_ErrorCodes com_errno;
	/////////////////////////////////////////////////////////////////////////
	memset(lData, 0, sizeof(lData));
	com_GetDevicePropertyString(COM_PROP_GSM_CELL_ID, lData, sizeof(lData) - 1,
			&com_errno);
     utility::strtoll(lData,LongData,16);
	l_JS_CellTowersData(RM_FIELDS_STR[RM_CID]) = LongData;
	//////////////////////////////////////////////////////////////////////////
	memset(lData, 0, sizeof(lData));
	com_GetDevicePropertyString(COM_PROP_GSM_LAC, lData, sizeof(lData) - 1,
			&com_errno);
    utility::strtoll(lData,LongData,16);
	l_JS_CellTowersData(RM_FIELDS_STR[RM_LAC]) = LongData;
	/////////////////////////////////////////////////////////////////////////
	memset(lData, 0, sizeof(lData));
	com_GetDevicePropertyString(COM_PROP_GSM_MCC, lData, sizeof(lData) - 1,
			&com_errno);
	LongData=stoi(lData);
    //utility::strtoll(lData,LongData,16);
	l_JS_CellTowersData(RM_FIELDS_STR[RM_MCC]) = LongData;
    ////////////////////////////////////////////////////////////////////////////
	memset(lData, 0, sizeof(lData));
	com_GetDevicePropertyString(COM_PROP_GSM_MNC, lData, sizeof(lData) - 1,
			&com_errno);
	utility::strtoll(lData,LongData,16);
	l_JS_CellTowersData(RM_FIELDS_STR[RM_MNC]) = LongData;
    ///////////////////////////////////////////////////////////////////////////
	/*memset(lData, 0, sizeof(lData));
	com_GetDevicePropertyInt(COM_PROP_GSM_SIGNAL_DBM, &l_int_Data, &com_errno);
	l_JS_CellTowersData(RM_FIELDS_STR[RM_SigStrength]) = l_int_Data;*/
   ///////////////////////////////////////////////////////////////////////////
	vfiipc::JSObject l_JS_Cell;
	l_JS_Cell[0] = l_JS_CellTowersData;
	fieldValue = l_JS_Cell.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE(
			"GetField_CellTowersData_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
///RM End


// MPGSstart
MPGS_MessageData::MPGS_MessageData(
		const AcquirerMessageDataConfigParams& configParams) {
	this->m_Type = common::UNDEFINED;
	this->m_dataContainer = NULL;
	this->m_configParams = configParams;
}
MPGS_MessageData::~MPGS_MessageData() {

}
// get the value of a Field
void MPGS_MessageData::GetFieldValue(uint16_t fieldNum, std::string& fieldValue,
		uint16_t& fieldLength) {
	//	DBGF_TRACE("GetFieldValue %d", fieldNum);
	switch (fieldNum) {
	case MPGS_apiOperation:
		GetField_apiOperation_Value(fieldValue, fieldLength);
		break;
	case MPGS_transaction:
		GetField_transaction_Value(fieldValue, fieldLength);
		break;
	case MPGS_currency:
		GetField_currency_Value(fieldValue, fieldLength);
		break;
	case MPGS_amount:
		GetField_amount_Value(fieldValue, fieldLength);
		break;
	case MPGS_source:
		GetField_source_Value(fieldValue, fieldLength);
		break;
	case MPGS_sourceOfFunds:
		GetField_sourceOfFunds_Value(fieldValue, fieldLength);
		break;
//	case MPGS_type:
//		GetField_type_Value(fieldValue, fieldLength);
//		break;
	case MPGS_provided:
	GetField_provided_Value(fieldValue, fieldLength);
		break;
	case MPGS_card:
		GetField_card_Value(fieldValue, fieldLength);
	break;
//	case MPGS_number:
//		GetField_number_Value(fieldValue, fieldLength);
//		break;
	case MPGS_expiry:
		GetField_expiry_Value(fieldValue, fieldLength);
  	break;
//	case MPGS_month:
//		GetField_month_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_year:
//		GetField_year_Value(fieldValue, fieldLength);
//		break;
	case MPGS_emvRequest:
		GetField_emvRequest_Value(fieldValue, fieldLength);
		break;
//	case MPGS_TAG_82:
//		GetField_TAG_82_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_95:
//		GetField_TAG_95_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F02:
//		GetField_TAG_9F02_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9A:
//		GetField_TAG_9A_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_5F2A:
//		GetField_TAG_5F2A_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F1A:
//		GetField_TAG_9F1A_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F10:
//		GetField_TAG_9F10_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F34:
//		GetField_TAG_9F34_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F36:
//		GetField_TAG_9F36_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9C:
//		GetField_TAG_9C_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F26:
//		GetField_TAG_9F26_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F27:
//		GetField_TAG_9F27_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F37:
//		GetField_TAG_9F37_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_9F33:
//		GetField_TAG_9F33_Value(fieldValue, fieldLength);
//		break;
	case MPGS_posTerminal:
		GetField_posTerminal_Value(fieldValue, fieldLength);
		break;
// case MPGS_inputCapability:
//		GetField_inputCapability_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_panEntryMode:
//		GetField_panEntryMode_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_pinEntryCapability:
//		GetField_pinEntryCapability_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_location:
//		GetField_location_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_lane:
//		GetField_lane_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_attended:
//		GetField_attended_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_serialNumber:
//		GetField_serialNumber_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_onlineReasonCode:
//		GetField_onlineReasonCode_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_cardPresenceCapability:
//		GetField_cardPresenceCapability_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_authorizationMethod:
//		GetField_authorizationMethod_Value(fieldValue, fieldLength);
//		break;
	case MPGS_address:
		GetField_address_Value(fieldValue, fieldLength);
		break;
	case MPGS_airline:
		GetField_airline_Value(fieldValue, fieldLength);
		break;
//	case MPGS_country:
//		GetField_country_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_city:
//		GetField_City_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_gatewayEntryPoint:
//		GetField_gatewayEntryPoint_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_merchant:
//		GetField_merchant_Value(fieldValue, fieldLength);
//		break;
case MPGS_order:
		GetField_order_Value(fieldValue, fieldLength);
		break;
//		break;
//	case MPGS_creationTime:
//		GetField_creationTime_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_id:
//		GetField_id_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_status:
//		GetField_status_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_totalAuthorizedAmount:
//		GetField_totalAuthorizedAmount_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_totalCapturedAmount:
//		GetField_totalCapturedAmount_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_totalRefundedAmount:
//		GetField_totalRefundedAmount_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_cardholderActivated:
//		GetField_cardholderActivated_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_response:
//		GetField_response_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_gatewayCode:
//		GetField_gatewayCode_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_result:
//		GetField_result_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_brand:
//		GetField_brand_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_emvResponse:
//		GetField_emvResponse_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_4D3E:
//		GetField_TAG_4D3E_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_TAG_5A2F:
//		GetField_TAG_5A2F_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_fundingMethod:
//		GetField_fundingMethod_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_issuer:
//		GetField_issuer_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_scheme:
//		GetField_scheme_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_timeOfRecord:
//		GetField_timeOfRecord_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_acquirer:
//		GetField_acquirer_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_receipt:
//		GetField_receipt_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_terminal:
//		GetField_terminal_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_version:
//		GetField_version_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_sequenceNumber:
//		GetField_sequenceNumber_Value(fieldValue, fieldLength);
//		break;
//	case MPGS_frequency:
//		GetField_frequency_Value(fieldValue, fieldLength);
//		break;
	default:
		DBGF_TRACE("GetField[%2d] Failed (unknown Field)!!!", fieldNum);
		return;

	}

	DBGF_TRACE("GetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());
}
// set the value of a Field
void MPGS_MessageData::SetFieldValue(uint16_t fieldNum, std::string fieldValue,
		uint16_t fieldLength) {
	switch (fieldNum) {
//	case MPGS_ID_ORDER:
//		SetField_id_order_value(fieldValue, fieldLength);
//			break;
//		case MPGS_gatewayCode:
//			SetField_gatewayCode_value(fieldValue, fieldLength);
//			break;
//		case MPGS_issuer:
//			SetField_issuer_Value(fieldValue, fieldLength);
//			break;
//		case MPGS_batch:
//			SetField_batch_Value(fieldValue, fieldLength);
//			break;
//		case MPGS_ID_accuirer:
//			SetField_id_ACQ_Value(fieldValue, fieldLength);
//			break;
//		case MPGS_merchantid_ACQ:
//			SetField_Merchantid_ACQ_Value(fieldValue, fieldLength);
//			break;
//		case MPGS_receipt:
//			SetField_receipt_Value(fieldValue, fieldLength);
//		break;
//		case MPGS_terminal:
//			SetField_terminal_Value(fieldValue, fieldLength);
//	  	break;
	//	case MPGS_month:
	//		SetField_month_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_year:
	//		SetField_year_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_82:
	//		SetField_TAG_82_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_95:
	//		SetField_TAG_95_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F02:
	//		SetField_TAG_9F02_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9A:
	//		SetField_TAG_9A_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_5F2A:
	//		SetField_TAG_5F2A_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F1A:
	//		SetField_TAG_9F1A_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F10:
	//		SetField_TAG_9F10_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F34:
	//		SetField_TAG_9F34_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F36:
	//		SetField_TAG_9F36_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9C:
	//		SetField_TAG_9C_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F26:
	//		SetField_TAG_9F26_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F27:
	//		SetField_TAG_9F27_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F37:
	//		SetField_TAG_9F37_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_9F33:
	//		SetField_TAG_9F33_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_panEntryMode:
	//		SetField_panEntryMode_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_pinEntryCapability:
	//		SetField_pinEntryCapability_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_location:
	//		SetField_location_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_lane:
	//		SetField_lane_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_attended:
	//		SetField_attended_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_serialNumber:
	//		SetField_serialNumber_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_onlineReasonCode:
	//		SetField_onlineReasonCode_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_cardPresenceCapability:
	//		SetField_cardPresenceCapability_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_authorizationMethod:
	//		SetField_authorizationMethod_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_country:
	//		SetField_country_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_city:
	//		SetField_City_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_gatewayEntryPoint:
	//		SetField_gatewayEntryPoint_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_merchant:
	//		SetField_merchant_Value(fieldValue, fieldLength);
	//		break;
		case MPGS_order:
			SetField_order_Value(fieldValue, fieldLength);
			break;
		case MPGS_posTerminal:
			SetField_posTerminal_Value(fieldValue, fieldLength);
			break;
		case MPGS_error:
			SetField_error_Value(fieldValue, fieldLength);
			break;
		case MPGS_transaction:
			SetField_transaction_Value(fieldValue, fieldLength);
			break;
		case MPGS_sourceOfFunds:
			SetField_sourceOfFunds_Value(fieldValue, fieldLength);
			break;
		case MPGS_response:
			SetField_response_Value(fieldValue, fieldLength);
			break;
	//	case MPGS_gatewayCode:
	//		SetField_gatewayCode_Value(fieldValue, fieldLength);
	//		break;
		case MPGS_result:
			SetField_result_Value(fieldValue, fieldLength);
			break;
	//	case MPGS_brand:
	//		SetField_brand_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_emvResponse:
	//		SetField_emvResponse_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_4D3E:
	//		SetField_TAG_4D3E_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_TAG_5A2F:
	//		SetField_TAG_5A2F_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_fundingMethod:
	//		SetField_fundingMethod_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_issuer:
	//		SetField_issuer_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_scheme:
	//		SetField_scheme_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_timeOfRecord:
	//		SetField_timeOfRecord_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_acquirer:
	//		SetField_acquirer_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_receipt:
	//		SetField_receipt_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_terminal:
	//		SetField_terminal_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_version:
	//		SetField_version_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_sequenceNumber:
	//		SetField_sequenceNumber_Value(fieldValue, fieldLength);
	//		break;
	//	case MPGS_frequency:
	//		SetField_frequency_Value(fieldValue, fieldLength);
	//		break;

	default:
		DBGF_TRACE("SetField[%2d] Failed (unknown Field)!!!", fieldNum);
		return;

	}

	DBGF_TRACE("SetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());

}

void MPGS_MessageData::setTransactionDataContainer(
		transaction::GenericDataContainer* /*[in]*/TxnDataContainer) {
	m_dataContainer = TxnDataContainer;
}
transaction::GenericDataContainer* MPGS_MessageData::getTransactionDataContainer(
		void) {

	return m_dataContainer;

}

void MPGS_MessageData::Initialize(void) {
	RequestData.clear();
	ResponseData.clear();
}

void MPGS_MessageData::GetRequestData(
		std::map<std::string, std::string> &ReqData) {
	ReqData = RequestData;
}

void MPGS_MessageData::GetResponseData(
		std::map<std::string, std::string> &RespData) {
	RespData = ResponseData;
}
void MPGS_MessageData::GetField_apiOperation_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	int txnType = 0;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	int parentTxnType=common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_PARENT_TXN_TYPE,parentTxnType);
	if (parentTxnType == common::UNDEFINED) { //Not Reversal
		switch (txnType) {
		case MPGS_INSTALMENT: //--EMAD--230822--
		case MPGS_PURCHASE:
			fieldValue = "PAY";
			break;
		case MPGS_VOID:
			fieldValue = "VOID";
			break;
		case MPGS_REFUND:
			fieldValue = "REFUND";
			break;
		case MPGS_PREAUTH:
			fieldValue = "AUTHORIZE";
			break;
		case MPGS_COMPLETION:
			fieldValue = "CAPTURE";
			break;

		}
	}
	else
	{
		fieldValue = "VOID";
	}


		fieldLength = fieldValue.length();

		DBGF_TRACE("GetField_apiOperation_Value - fieldLength %d  fieldValue : %s",
				fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::GetField_currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	m_dataContainer->GetDataString(TAG_TXN_CURRENCY_NAME,fieldValue);
		fieldLength = fieldValue.length();

		DBGF_TRACE("GetField_currency_Value - fieldLength %d  fieldValue : %s",
				fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::GetField_amount_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	//AMOUNT

			common::Amount txnAmt;
			m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT,txnAmt);
			fieldValue= txnAmt.GetValue();
		   fieldLength = fieldValue.length();

		DBGF_TRACE("GetField_amount_Value - fieldLength %d  fieldValue : %s",
				fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::GetField_source_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	fieldValue = "CARD_PRESENT";
		fieldLength = fieldValue.length();

		DBGF_TRACE("GetField_source_Value - fieldLength %d  fieldValue : %s",
				fieldLength, fieldValue.c_str());
}
void MPGS_MessageData:: GetField_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject l_JS_TransactionData;
	char lData[500];
	int l_int_Data;
	std::string SData;
	SData.clear();
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE,l_int_Data);
	int parentTxnType=common::UNDEFINED;
	m_dataContainer->GetDataInt(TAG_TXN_PARENT_TXN_TYPE,parentTxnType);

	if(l_int_Data==common::MPGS_VOID || parentTxnType!=common::UNDEFINED)
	{

		std::string trxID;
		m_dataContainer->GetDataString(TAG_ACQ_MPGS_TRXID,trxID);
		l_JS_TransactionData(MPGS_FIELDS_STR[MPGS_targetTransactionId]) = trxID;
	}
	else
	{
		//AMOUNT
		SData.clear();
		common::Amount txnAmt;
		m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
		SData = txnAmt.GetValue();
		string amount = "";
		amount = txnAmt.GetFormattedValue(common::Amount::PREFIX_NONE);
		l_JS_TransactionData(MPGS_FIELDS_STR[MPGS_amount]) = amount;

		//CURRENCY name
		SData.clear();
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_NAME, SData);
		l_JS_TransactionData(MPGS_FIELDS_STR[MPGS_currency]) = SData;

	}
//	vfiipc::JSObject l_JS_Transacion;
//	l_JS_Transacion[0]=l_JS_TransactionData;
	fieldValue=l_JS_TransactionData.dump();
	fieldLength = fieldValue.length();
		DBGF_TRACE("GetField_transaction_Value - fieldLength %d  fieldValue : %s",
				fieldLength, fieldValue.c_str());
}
void MPGS_MessageData:: GetField_sourceOfFunds_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	//--EMAD--180423--
	//Check if it's partial refund as we don't send sourceOfFunds Data in case of partial-related refund
	std::string PartialRefund="";
	int trxType = 0;
	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE,trxType);
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_PARTIAL_REFUND, PartialRefund);
	if(PartialRefund=="1"&&trxType==common::MPGS_REFUND)
		return;


	DBGF_TRACE("GetField_sourceOfFunds_Value entry");
	vfiipc::JSObject l_JS_sourceOfFunds;
	vfiipc::JSObject l_JS_provided;
	vfiipc::JSObject l_JS_card;
	vfiipc::JSObject l_JS_expiry;
	vfiipc::JSObject l_JS_pin;
	vfiipc::JSObject l_JS_cardP;

	char lData[500];
	int l_int_Data;
	std::string SData;
	std::string zData;
	SData.clear();
	memset(lData, 0, sizeof(lData));
	int cardEntryMode = 0;

	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE,l_int_Data);

	 //expiry
		SData.clear();
		m_dataContainer->GetDataString(TAG_CARD_EXPIRY_DATE, SData);
		l_JS_expiry(MPGS_FIELDS_STR[MPGS_year]) = SData.substr(0,2);
		l_JS_expiry(MPGS_FIELDS_STR[MPGS_month]) = SData.substr(2,2);
		l_JS_card(MPGS_FIELDS_STR[MPGS_expiry]) = l_JS_expiry;
	//number
		SData.clear();
		m_dataContainer->GetDataString(TAG_CARD_PAN,SData);
		l_JS_card(MPGS_FIELDS_STR[MPGS_number]) = SData;
	//nameOnCard	//--EMAD--230323--
		SData.clear();
	if (m_dataContainer->GetDataString(TAG_CARD_5F20_CARD_HOLDER_NAME, SData)
			== transaction::TAG_FOUND) {
		if (!SData.empty()) {
			SData.erase(remove(SData.begin(), SData.end(), ' '), SData.end());
			l_JS_card(MPGS_FIELDS_STR[MPGS_nameOnCard]) = SData;
		}
	}
	//Track2
		SData.clear();
		if(transaction::TAG_FOUND==m_dataContainer->GetDataString(TAG_CARD_TRACK2_DATA, SData))
		{
			int length=0;
			m_dataContainer->GetDataInt(TAG_CARD_TRACK2_LENGTH, length);
			if(length>37)
			{
				l_JS_card(MPGS_FIELDS_STR[MPGS_track2])=SData.substr(0,37);
			}
			else
				l_JS_card(MPGS_FIELDS_STR[MPGS_track2])=SData;
		}
	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if (cardEntryMode == card::ICard::CONTACT||cardEntryMode == card::ICard::CTLS)
	{
	//emvdatareq
			vfiipc::JSObject l_JS_emvdata;
			SData.clear();
			//TAG_82
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_82_AIP,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_82]) = zData;
			}
			//TAG_92
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_95_TVR,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_95]) = zData;
			}
			//TAG_9F02
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F02_TXN_AMOUNT,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F02]) = zData;
			}
			//TAG_9A
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9A_DATE,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9A]) = zData;
			}
			//TAG_5F2A
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_5F2A_TRANS_CURRENCY,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());
			char dest[4];
			memset(dest,'\0',4);
			zData.copy(dest,3,1);
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_5F2A]) = dest;
			}
			//TAG_9F1A
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F1A_TERM_COUNTRY_CODE,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *)SData.c_str(),
												SData.length());
			char dest[4];
			memset(dest,'\0',4);
			zData.copy(dest,3,1);
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F1A]) = dest;
			}
			//TAG_9F10
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F10_ISS_APPL_DATA,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F10]) = zData;
			}
			//TAG_9F34
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F34_CVM_RES,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F34]) = zData;
			}
			//TAG_9F36
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F36_ATC,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F36]) = zData;
			}
			//TAG_9C
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9C_TRANS_TYPE,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9C]) = zData;
			}
			//TAG_9F26
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F26_CRYPTOGRAM,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F26]) = zData;
			}
			//TAG_9F27
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F27_CID,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F27]) = zData;
			}
			//TAG_9F37
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F37_RANDOM_NUMBER,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F37]) = zData;
			}
			//TAG_9F33
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F33_TERM_CAPABILITY,SData);
			if(SData.length()>0)
			{
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
													SData.length());

			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F33]) = zData;
			}
			//TAG_5F34
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_5F34_PAN_SEQ_NO,SData);
			if (SData.length() > 0) {
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
					SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_5F34]) = zData;

			}
			//TAG_84
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_84_DEDICATED_FILE_NAME, SData);
			if (SData.length() > 0) {
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
					SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_84]) = zData;
			}
			//TAG_9F03
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F03_TXN_ADD_AMOUNT, SData);
			if (SData.length() > 0) {
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
					SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F03]) = zData;
			}
			//TAG_9F09
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F09_VERSION_NUMBER, SData);
			if (SData.length() > 0) {
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
					SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F09]) = zData;
			}
			//TAG_9F6E
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F6E_THIRD_PARTY_DATA, SData);
			if (SData.length() > 0) {
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
					SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F6E]) = zData;
			}
			//TAG_9F35
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_9F35_TERM_TYPE, SData);
			if (SData.length() > 0) {
			zData.clear();
			zData = utility::bytes_to_hex((const unsigned char *) SData.c_str(),
					SData.length());
			l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F35]) = zData;
			}
		//emvRequest
	l_JS_card(MPGS_FIELDS_STR[MPGS_emvRequest]) = l_JS_emvdata;

	}
    //pin
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_ONLINE_PIN_BLOCK, SData);
			if(SData.length()>0)
			{
			// encryption state
			SData.clear();
			m_dataContainer->GetDataString(TAG_TXN_MPGS_ENCRYPT_STATE, SData);
			l_JS_pin(MPGS_FIELDS_STR[MPGS_encryptionState])=SData;
			//pin key Serial Number KSN
			SData.clear();
			m_dataContainer->GetDataString(TAG_TXN_MPGS_KSN, SData);
			l_JS_pin(MPGS_FIELDS_STR[MPGS_keySerialNumber])=SData;
			//pin payload
			SData.clear();
			m_dataContainer->GetDataString(TAG_CARD_ONLINE_PIN_BLOCK, SData);
			l_JS_pin(MPGS_FIELDS_STR[MPGS_payload])=SData;

			l_JS_card(MPGS_FIELDS_STR[MPGS_pin]) = l_JS_pin;

			}
		//TYPE
			l_JS_sourceOfFunds(MPGS_FIELDS_STR[MPGS_type]) = "CARD";
			//card data
	        l_JS_cardP(MPGS_FIELDS_STR[MPGS_card]) = l_JS_card;
		////////////////////////////////////
			//provided
			l_JS_sourceOfFunds(MPGS_FIELDS_STR[MPGS_provided]) = l_JS_cardP;

	fieldValue = l_JS_sourceOfFunds.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_sourceOfFunds_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData:: GetField_posTerminal_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject l_JS_posterminal;
	char lData[500];
	int l_int_Data;
	std::string SData;
	SData.clear();
	int cardEntryMode=0;
	 long txnInfo = 0L;
	m_dataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	switch(cardEntryMode){
	case card::ICard::CONTACT:
		if (txnInfo & TXN_INFO_CVM_ONLINE_PIN)
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_onlineReasonCode]) = "FORCED_BY_TERMINAL";
		 else if (txnInfo & TXN_INFO_CVM_OFFLINE_PIN)
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_onlineReasonCode]) = "FORCED_BY_CHIP";
		 else if (txnInfo & TXN_INFO_CARD_FALLBACK_CT)
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_onlineReasonCode]) = "FORCED_BY_TERMINAL";
		 else
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_onlineReasonCode]) = "FORCED_BY_TERMINAL";

		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_panEntryMode]) = "CHIP";
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_attended]) = "ATTENDED";
		break;
	case card::ICard::CTLS:
		SData.clear();
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_panEntryMode]) = "CONTACTLESS";
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_attended]) = "ATTENDED";
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_onlineReasonCode]) = "FORCED_BY_TERMINAL";
		break;
	case card::ICard::MSR:
		if (txnInfo & TXN_INFO_CARD_FALLBACK_CT) {
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_panEntryMode]) = "CHIP_FALLBACK";
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_onlineReasonCode]) ="UNABLE_TO_PROCESS_CHIP";

		} else
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_panEntryMode]) = "SWIPE";

		if (txnInfo & TXN_INFO_CVM_ONLINE_PIN)
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_onlineReasonCode]) ="FORCED_BY_TERMINAL";

		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_attended]) = "ATTENDED";


		break;
	case card::ICard::MANUAL:
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_attended]) = "UNKNOWN_OR_UNSPECIFIED";
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_panEntryMode]) = "KEYED";
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_cardholderActivated]) = "NOT_CARDHOLDER_ACTIVATED";
		break;
	default:
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_attended]) = "UNKNOWN_OR_UNSPECIFIED";
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_panEntryMode]) = "UNKNOWN";
	}

		SData.clear();
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_TERMINAL_ID, SData);
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_lane]) = SData;

		SData.clear();
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_pinLengthCapability]) = "12";

		SData.clear();
		vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_SERIALNO,SData);
		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_serialNumber]) = SData;

		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_location]) = "MERCHANT_TERMINAL_ON_PREMISES";

		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_inputCapability]) = "CONTACTLESS_CHIP";

		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_pinEntryCapability]) = "PIN_SUPPORTED";

		l_JS_posterminal(MPGS_FIELDS_STR[MPGS_cardPresenceCapability]) = "CARD_PRESENT_AND_CARD_NOT_PRESENT";

	    fieldValue = l_JS_posterminal.dump();
		fieldLength = fieldValue.length();
		DBGF_TRACE("GetField_posterminal_Value - fieldLength %d  fieldValue : %s",
				fieldLength, fieldValue.c_str());
}
void MPGS_MessageData:: GetField_airline_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject ticketNumber;
	vfiipc::JSObject ticket;

	stringstream strm;

	std::string name = "";
	m_dataContainer->GetDataString(TAG_TXN_INSTALLMENT_NAME, name);
	strm << setfill('0') << setw(16) << std::right <<name;

	ticketNumber("ticketNumber") = strm.str().c_str();
	ticket("ticket")=ticketNumber;
	fieldValue = ticket.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_posterminal_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}

void MPGS_MessageData:: GetField_provided_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject l_JS_provided;
	std::string SData;
	SData.clear();

	GetField_card_Value(SData,fieldLength);
	l_JS_provided(MPGS_FIELDS_STR[MPGS_card]) = SData;


	        fieldValue = l_JS_provided.dump();
			fieldLength = fieldValue.length();
			DBGF_TRACE("GetField_provided_Value - fieldLength %d  fieldValue : %s",
					fieldLength, fieldValue.c_str());
}
void MPGS_MessageData:: GetField_card_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject l_JS_card;
	vfiipc::JSObject l_JS_cardss;
	std::string SData;
	SData.clear();

	     //Card
			 ///////////////////////////////////////////////////////
			      //number
			     SData.clear();
			    m_dataContainer->GetDataString(TAG_CARD_PAN,SData);
			    l_JS_card(MPGS_FIELDS_STR[MPGS_number]) = SData;
			 //////////////////////////////////////////////////////
			       //EXPIRY
			    SData.clear();
			   // GetField_expiry_Value(SData,fieldLength);
			    //expiry
				vfiipc::JSObject l_JS_EXPData;
				SData.clear();
				m_dataContainer->GetDataString(TAG_CARD_EXPIRY_DATE, SData);
				std::string year = "";
				std::string month = "";
				//expiry year
				year.clear();
				year.append(SData, 0, 2);
				l_JS_EXPData(MPGS_FIELDS_STR[MPGS_year]) = year;
				//expiry month
				month.clear();
				month.append(SData, 2, 2);
				l_JS_EXPData(MPGS_FIELDS_STR[MPGS_month]) = month;

			    l_JS_card(MPGS_FIELDS_STR[MPGS_expiry]) = l_JS_EXPData;
			 //////////////////////////////////////////////////////
			   	  //EMV REQ DATA

			    SData.clear();
			    GetField_emvRequest_Value(SData,fieldLength);
			    l_JS_card(MPGS_FIELDS_STR[MPGS_emvRequest]) = l_JS_cardss;


			    fieldValue = l_JS_card.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_card_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::GetField_expiry_Value(/*[out]*/std::string& fieldValue, /*[out]*/
		uint16_t& fieldLength) {


	std::string SData;
	  //expiry
	vfiipc::JSObject l_JS_EXPData;
	SData.clear();
	m_dataContainer->GetDataString(TAG_CARD_EXPIRY_DATE, SData);
	std::string year = "";
	std::string month = "";
	//expiry year
	year.clear();
	year.append(SData, 0, 2);
	l_JS_EXPData(MPGS_FIELDS_STR[MPGS_year]) = year;
	//expiry month
	month.clear();
	month.append(SData, 2, 2);
	l_JS_EXPData(MPGS_FIELDS_STR[MPGS_month]) = month;

	fieldValue = l_JS_EXPData.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_expiry_Value - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData:: GetField_emvRequest_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject l_JS_emvdata;
	char lData[500];
	int l_int_Data;
	std::string SData;
	SData.clear();
	///////////////////////////////////////////////////////////////
				    //TAG_82
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_82_AIP,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_82]) = SData;
				    //TAG_92
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_95_TVR,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_95]) = SData;
				    //TAG_9F02
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F02_TXN_AMOUNT,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F02]) = SData;
				    //TAG_9A
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9A_DATE,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9A]) = SData;
				    //TAG_5F2A
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_5F2A_TRANS_CURRENCY,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_5F2A]) = SData;
				    //TAG_9F1A
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F1A_TERM_COUNTRY_CODE,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F1A]) = SData;
				    //TAG_9F10
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F10_ISS_APPL_DATA,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F10]) = SData;
				    //TAG_9F34
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F34_CVM_RES,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F34]) = SData;
				    //TAG_9F36
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F36_ATC,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F36]) = SData;
				    //TAG_9C
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9C_TRANS_TYPE,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9C]) = SData;
				    //TAG_9F26
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F26_CRYPTOGRAM,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F26]) = SData;
				    //TAG_9F27
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F27_CID,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F27]) = SData;
				    //TAG_9F37
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F37_RANDOM_NUMBER,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F37]) = SData;
				    //TAG_9F33
				    SData.clear();
				    m_dataContainer->GetDataString(TAG_CARD_9F33_TERM_CAPABILITY,SData);
				    l_JS_emvdata(MPGS_FIELDS_STR[MPGS_TAG_9F33]) = SData;

				    fieldValue = l_JS_emvdata.dump();
				    fieldLength = fieldValue.length();
			DBGF_TRACE("GetField_emvdata_Value - fieldLength %d  fieldValue : %s",
				    			fieldLength, fieldValue.c_str());


}
void MPGS_MessageData:: GetField_address_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject l_JS_address;
	std::string SData;
	SData.clear();
	///////////////////////////////////////////////////////////////
	//Adress
	        /////////////////////////////////////////////////////////
            //country
	std::string country;
	        country.clear();
	        AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, SData);
           	country=SData.substr(0,3);
			l_JS_address(MPGS_FIELDS_STR[MPGS_country]) = country;
			///////////////////////////////////////////
			//city
			SData.clear();
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, SData);
			l_JS_address(MPGS_FIELDS_STR[MPGS_city]) = SData;

			fieldValue = l_JS_address.dump();
			fieldLength = fieldValue.length();
			DBGF_TRACE("GetField_address_Value - fieldLength %d  fieldValue : %s",
							    			fieldLength, fieldValue.c_str());
}

void MPGS_MessageData:: GetField_order_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	vfiipc::JSObject l_JS_order;
	char lData[500];
	int l_int_Data;
	std::string SData;
	SData.clear();

m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE,l_int_Data);
	//AMOUNT
	SData.clear();
	common::Amount txnAmt;
	m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
	SData = txnAmt.GetValue();
	string amount = "";
	amount = txnAmt.GetFormattedValue(common::Amount::PREFIX_NONE);
	l_JS_order(MPGS_FIELDS_STR[MPGS_amount]) = amount;

	//CURRENCY name
	SData.clear();
	AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_CURRENCY_NAME, SData);
	l_JS_order(MPGS_FIELDS_STR[MPGS_currency]) = SData;

	fieldValue = l_JS_order.dump();
	fieldLength = fieldValue.length();
	DBGF_TRACE("GetField_order_Value - fieldLength %d  fieldValue : %s",
							fieldLength, fieldValue.c_str());

}

////------------------------------------------------------------------------------------------------------------
//--setFields
void MPGS_MessageData::SetField_response_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{

	ResponseData[MPGS_FIELDS_STR[MPGS_response]] = fieldValue;

	DBGF_TRACE("SetField_MPGS_response - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::SetField_result_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{

	ResponseData[MPGS_FIELDS_STR[MPGS_result]] = fieldValue;

	DBGF_TRACE("SetField_MPGS_result - fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::SetField_sourceOfFunds_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{

	ResponseData[MPGS_FIELDS_STR[MPGS_sourceOfFunds]] = fieldValue;

	DBGF_TRACE("SetField_MPGS_sourceOfFunds- fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::SetField_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
 {
	ResponseData[MPGS_FIELDS_STR[MPGS_transaction]] = fieldValue;

	DBGF_TRACE("SetField_MPGS_transaction- fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::SetField_order_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	ResponseData[MPGS_FIELDS_STR[MPGS_order]] = fieldValue;

	DBGF_TRACE("SetField_MPGS_order- fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::SetField_posTerminal_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	ResponseData[MPGS_FIELDS_STR[MPGS_posTerminal]] = fieldValue;

	DBGF_TRACE("SetField_MPGS_posTerminal- fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
void MPGS_MessageData::SetField_error_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength)
{
	ResponseData[MPGS_FIELDS_STR[MPGS_error]] = fieldValue;

	DBGF_TRACE("SetField_MPGS_error- fieldLength %d  fieldValue : %s",
			fieldLength, fieldValue.c_str());
}
	//----------------------------
//		void MPGS_MessageData:: SetField_id_ACQ_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//	//----------------------------
//		void MPGS_MessageData:: SetField_Merchantid_ACQ_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//	//----------------------------
//		void MPGS_MessageData:: SetField_receipt_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//	//----------------------------
//		void MPGS_MessageData:: SetField_terminal_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	//----------------------------


// MPGS End

//IPN  start
IPNMessageData::IPNMessageData(	const AcquirerMessageDataConfigParams& configParams)
{
	this->m_Type = common::UNDEFINED;
	this->m_dataContainer = NULL;
	this->m_configParams = configParams;
}
IPNMessageData::~IPNMessageData() {

}
// get the value of a Field
void IPNMessageData::GetFieldValue(uint16_t fieldNum, std::string& fieldValue,	uint16_t& fieldLength)
{
	//	DBGF_TRACE("GetFieldValue %d", fieldNum);
	switch (fieldNum) {
	case IPN_api_key: {
		GetField_api_key_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_terminal_id: {
		GetField_terminal_id_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_merchant_id: {
		GetField_merchant_id_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_currency: {
		GetField_currency_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_amount_cents: {
		GetField_amount_cents_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_gateway_type: {
		GetField_gateway_type_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_integration_type: {
		GetField_integration_type_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_terminal_integration: {
		GetField_terminal_integration_Value(fieldValue, fieldLength);
	}
	break;

	case IPN_payment_token: {
		GetField_payment_token_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_transaction: {
		GetField_transaction_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_source: {
		GetField_source_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_transaction_id: {
		GetField_transaction_id_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_merchant_reference: {
		GetField_merchant_reference_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_original_transaction: {
		GetField_original_transaction_Value(fieldValue, fieldLength);
	}
	break;


	DBGF_TRACE("GetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());

	}
}
// set the value of a Field
void IPNMessageData::SetFieldValue(uint16_t fieldNum, std::string fieldValue,	uint16_t fieldLength)
{
	//	DBGF_TRACE("SetFieldValue %d", fieldNum);
	switch (fieldNum) {

	case IPN_success: {
		SetField_success_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_message: {
		SetField_message_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_qr_code: {
		SetField_qr_code_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_data: {
		SetField_data_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_id: {
		SetField_id_Value(fieldValue, fieldLength);
	}
	break;
	case IPN_payment_token: {
		SetField_payment_token_Value(fieldValue, fieldLength);
	}
	break;

	case IPN_pending: {
		SetField_pending_Value(fieldValue, fieldLength);
	}
	break;

	default:
		DBGF_TRACE("SetField[%2d] Failed (unknown Field)!!!", fieldNum);
		return;

	}

	DBGF_TRACE("SetField[%2d] (%3d) %s", fieldNum, fieldLength,
			fieldValue.c_str());

}

void IPNMessageData::setTransactionDataContainer(transaction::GenericDataContainer* /*[in]*/TxnDataContainer)
{
	m_dataContainer = TxnDataContainer;
}

transaction::GenericDataContainer* IPNMessageData::getTransactionDataContainer(void) {
	return m_dataContainer;
}

void IPNMessageData::Initialize(void)
{
}

void IPNMessageData::GetRequestData(std::map<std::string, std::string> &ReqData)
{
	ReqData = RequestData;
}

void IPNMessageData::GetResponseData(std::map<std::string, std::string> &RespData)
{
	RespData = ResponseData;
}

void IPNMessageData::GetField_api_key_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_api_key, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_api_key]] = fieldValue;
	DBGF_TRACE("GetField_api_key_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_terminal_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_terminal_id, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_terminal_id]] = fieldValue;
	DBGF_TRACE("GetField_terminal_id_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_merchant_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_merchant_id, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_merchant_id]] = fieldValue;
	DBGF_TRACE("GetField_merchant_id_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_currency, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_currency]] = fieldValue;
	DBGF_TRACE("GetField_currency_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_amount_cents_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_amount_cents, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_amount_cents]] = fieldValue;
	DBGF_TRACE("GetField_amount_cents_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_gateway_type_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_gateway_type, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_gateway_type]] = fieldValue;
	DBGF_TRACE("GetField_gateway_type_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_integration_type_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_integration_type, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_integration_type]] = fieldValue;
	DBGF_TRACE("GetField_integration_type_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_terminal_integration_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_terminal_integration, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_terminal_integration]] = fieldValue;
	DBGF_TRACE("GetField_terminal_integration_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_payment_token_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_payment_token, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_payment_token]] = fieldValue;
	DBGF_TRACE("GetField_payment_token_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_transactionId, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_transaction]] = fieldValue;
	DBGF_TRACE("GetField_transaction_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_source_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_source, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_source]] = fieldValue;
	DBGF_TRACE("GetField_source_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_transaction_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_transactionId, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_transaction_id]] = fieldValue;
	DBGF_TRACE("GetField_transaction_id_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_merchant_reference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_merchant_reference, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_merchant_reference]] = fieldValue;
	DBGF_TRACE("GetField_merchant_reference_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::GetField_original_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	m_dataContainer->GetDataString(TAG_IPN_original_transaction, fieldValue);
	fieldLength = fieldValue.length();
	RequestData[IPN_FIELDS_STR[IPN_original_transaction]] = fieldValue;
	DBGF_TRACE("GetField_original_transaction_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}


void IPNMessageData::SetField_success_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	ResponseData[IPN_FIELDS_STR[IPN_success]] = fieldValue;
	DBGF_TRACE("SetField_success_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::SetField_message_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	ResponseData[IPN_FIELDS_STR[IPN_message]] = fieldValue;
	DBGF_TRACE("SetField_message_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::SetField_qr_code_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	ResponseData[IPN_FIELDS_STR[IPN_qr_code]] = fieldValue;
	DBGF_TRACE("SetField_qr_code_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::SetField_data_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	ResponseData[IPN_FIELDS_STR[IPN_data]] = fieldValue;
	DBGF_TRACE("SetField_data_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	vfiipc::JSObject lJsonData;
	if(lJsonData.load(fieldValue)){
		for(int i=0;i<IPN_last_data_element;i++){
			if(lJsonData.exists(IPN_DATA_FIELDS_STR[i])){
				ResponseData["data_" + IPN_DATA_FIELDS_STR[i]] = lJsonData(IPN_DATA_FIELDS_STR[i]).getString();
			}
		}
	}
}

void IPNMessageData::SetField_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	ResponseData[IPN_FIELDS_STR[IPN_id]] = fieldValue;
	DBGF_TRACE("SetField_id_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::SetField_payment_token_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	ResponseData[IPN_FIELDS_STR[IPN_payment_token]] = fieldValue;
	DBGF_TRACE("SetField_payment_token_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void IPNMessageData::SetField_pending_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength){
	ResponseData[IPN_FIELDS_STR[IPN_pending]] = fieldValue;
	DBGF_TRACE("SetField_pending_Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

