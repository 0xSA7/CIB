#if 0
//  AcquirerMessageData.cpp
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

#include <sys/types.h>
#include <log/liblog.h>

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

#include "AcquirerMessageData.h"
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




using namespace std;
using namespace com_verifone_TLVLite;
using namespace common;
using namespace journal;

// TODO Justin

void printHexLog(unsigned char *data, const short dataLen)
{

}

AcquirerMessageData::AcquirerMessageData(const AcquirerMessageDataConfigParams& configParams)
{
	this->m_Type = common::UNDEFINED;
	this->m_journalReference = NULL;
	this->m_dataContainer = NULL;
	this->m_messageParams = NULL;
	this->m_configParams = configParams;
}

AcquirerMessageData::~AcquirerMessageData()
{
	// No-op
}

void AcquirerMessageData::setTransactionDataContainer(transaction::GenericDataContainer* /*[in]*/TxnDataContainer)
{
	m_dataContainer = TxnDataContainer;
}

transaction::GenericDataContainer*	AcquirerMessageData::getTransactionDataContainer(void)
{
	return m_dataContainer;
}

void AcquirerMessageData::setJournalReference(journal::IJournal *journalReference)
{
    m_journalReference = journalReference;
}

void AcquirerMessageData::setMessageParams(MessageParams* /*[in]*/MsgDef)
{
	m_messageParams = MsgDef;
}

// get the value of a Field
void AcquirerMessageData::GetFieldValue ( DL_UINT16  /*[in]*/msgId, DL_UINT16 /*[in]*/fieldNum, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16 & fieldLength )
{
	RequestData[MSG_ID_TAG] = intToString(msgId,4);

	m_dataContainer->SetDataInt(TAG_ACQ_M_MSG_ID, msgId);

//	DBGF_TRACE("GetFieldValue %d", fieldNum);
	switch(fieldNum)
	{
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

	case 7:
		GetField7Value(msgId, fieldValue, fieldLength);
		break;

	case 11:
		GetField11Value(msgId, fieldValue, fieldLength);
		break;

	case 12:
		GetField12Value(msgId, fieldValue, fieldLength);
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
//	case 62:
//		GetField62Value(msgId, fieldValue, fieldLength);
//		break;
	case 64:
		GetField64Value(msgId, fieldValue, fieldLength);
		break;

	case 70:
		GetField70Value(msgId, fieldValue, fieldLength);
		break;

	case 71:
		GetField71Value(msgId, fieldValue, fieldLength);
		break;

	case 72:
		GetField72Value(msgId, fieldValue, fieldLength);
		break;

	case 74:
		GetField74Value(msgId, fieldValue, fieldLength);
		break;

	case 75:
		GetField75Value(msgId, fieldValue, fieldLength);
		break;
		
	case 76:
		GetField76Value(msgId, fieldValue, fieldLength);
		break;
				
	case 77:
		GetField77Value(msgId, fieldValue, fieldLength);
		break;

	case 86:
		GetField86Value(msgId, fieldValue, fieldLength);
		break;
		
	case 87:
		GetField87Value(msgId, fieldValue, fieldLength);
		break;
		
	case 88:
		GetField88Value(msgId, fieldValue, fieldLength);
		break;
				
	case 89:
		GetField89Value(msgId, fieldValue, fieldLength);
		break;
		
	case 97:
		GetField97Value(msgId, fieldValue, fieldLength);
		break;

	case 101:
		GetField101Value(msgId, fieldValue, fieldLength);
		break;
		
	case 109:
		GetField109Value(msgId, fieldValue, fieldLength);
		break;
		
	case 110:
		GetField110Value(msgId, fieldValue, fieldLength);
		break;

	case 128:
		GetField128Value(msgId, fieldValue, fieldLength);
		break;
	}

	DBGF_TRACE("GetField[%2d] (%3d) %s", fieldNum, fieldLength, fieldValue.c_str());
}

// set the value of a Field
void AcquirerMessageData::SetFieldValue ( DL_UINT16  /*[in]*/msgId, DL_UINT16 /*[in]*/fieldNum, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[MSG_ID_TAG] = intToString(msgId,4);
	DBGF_TRACE("SetFieldValue %d", fieldNum);
	switch(fieldNum)
	{

	case 3:
		SetField3Value(msgId, fieldValue, fieldLength);
		break;

	case 4:
		SetField4Value(msgId, fieldValue, fieldLength);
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

	case 18:
		SetField18Value(msgId, fieldValue, fieldLength);
		break;

	case 19:
		SetField19Value(msgId, fieldValue, fieldLength);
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

	case 46:
		SetField46Value(msgId, fieldValue, fieldLength);
		break;
		
	case 50:
		SetField50Value(msgId, fieldValue, fieldLength);
		break;

	case 55:
		SetField55Value(msgId, fieldValue, fieldLength);
		break;

	case 60:
		SetField60Value(msgId, fieldValue, fieldLength);
		break;
//	case 62:
//		SetField62Value(msgId, fieldValue, fieldLength);
//		break;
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

int AcquirerMessageData::GetProcessingCode(std::string &SProcCode)
{
	int txnType = 0;
	unsigned char accountSelected = 0;

	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);

	common::Amount cashAmt;
	m_dataContainer->GetDataAmount(TAG_TXN_CASHBACK_AMT, cashAmt);

	m_dataContainer->GetDataChar(TAG_TXN_ACCOUNT_TYPE, accountSelected);

	if (txnType == common::VOID)
	{
	    m_dataContainer->GetDataInt(TAG_TXN_PARENT_TXN_TYPE, txnType);
	    DBGF_TRACE("Parent Txn Type [%d]", txnType);
	}

	int index = 0;
    while(PROC_CODE[index].TxnType != TRANSACTION_END)
    {
        if((txnType == PROC_CODE[index].TxnType))
        {
        	SProcCode = PROC_CODE[index].ProcCode;

			if((unsigned long long)cashAmt > 0)
				SProcCode.replace(0,2,"09");

			int Pos = SProcCode.find('x');

			switch (accountSelected)
			{
				case CREDIT:
					SProcCode.replace(Pos,2,"30");
					break;
				case CHEQUE:
					SProcCode.replace(Pos,2,"20");
					break;
				case SAVINGS:
					SProcCode.replace(Pos,2,"10");
					break;
				default:
					SProcCode.replace(Pos,2,"00");
					break;
			}
			return SUCCESS;
		}
        index++;
    }
    ERROR_RETURN(ACQ_PROC_CODE_NOT_SUPPORTED_ERROR);

}


void AcquirerMessageData::GetField1Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue = m_messageParams->SecondaryBitmap;
	fieldLength = m_messageParams->SecondaryBitmap.length();
	RequestData[FIELD_1_TAG] = fieldValue;
}

void AcquirerMessageData::GetField2Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	int cardEntryMode = 0;
	fieldValue = "";
	fieldLength = 0;

	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if(cardEntryMode == card::ICard::MANUAL)
	{
		m_dataContainer->GetDataString(TAG_CARD_PAN, fieldValue);
		fieldLength = fieldValue.length();
		RequestData[FIELD_2_TAG] = fieldValue;
	}

}

int AcquirerMessageData::GetField3Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	int Result;
	fieldValue.clear();
	fieldLength = 0;

	if((Result = GetProcessingCode(fieldValue)) != SUCCESS)
		ERROR_RETURN(Result);

	fieldLength = fieldValue.length();
	RequestData[FIELD_3_TAG] = fieldValue;

//	DBGF_TRACE("fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

	return SUCCESS;
}

void AcquirerMessageData::GetField4Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    int txnType = common::UNDEFINED;
	stringstream strm;
	fieldValue = "";
	fieldLength = 0;
	common::Amount txnAmt;

	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	m_dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
	if((!txnAmt.GetValue().empty()) && (txnType != common::CANCELLATION))
		strm << setfill('0') << setw(12) << std::right << txnAmt.GetValue();
	else
	    strm << setfill('0') << setw(12) << std::right << 0;

    fieldValue = strm.str().c_str();
    fieldLength = fieldValue.length();
    RequestData[FIELD_4_TAG] = fieldValue;

//	DBGF_TRACE("fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField7Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	char buffer[10 + 1] = {0};
	struct tm UMTDateAndTime = {0};

    time_t t = time(0);
    struct tm *dateTime = ::localtime(&t);
    assert(dateTime != NULL);

    dateTime->tm_mon += 1;
    dateTime->tm_year += 1900;

	DBGF_TRACE("Month:%d Day:%d Hour:%d Min:%d Sec:%d", dateTime->tm_mon, dateTime->tm_mday, dateTime->tm_hour, dateTime->tm_min, dateTime->tm_sec);

	ConvertToUMTDate(*dateTime, UMTDateAndTime);
	// UMT date and time
	sprintf(buffer, "%02d%02d%02d%02d%02d", UMTDateAndTime.tm_mon, UMTDateAndTime.tm_mday, UMTDateAndTime.tm_hour, UMTDateAndTime.tm_min, UMTDateAndTime.tm_sec);

	fieldValue.clear();
	fieldValue.append(buffer);
	fieldLength = fieldValue.length();
	RequestData[FIELD_7_TAG] = fieldValue;

	m_dataContainer->SetDateTime(TAG_ACQ_TX_DATE_TIME, UMTDateAndTime);        // transmission date and time

//	DBGF_TRACE("GetField7Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void AcquirerMessageData::GetField11Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	long stan = 0;
	stringstream strm;
	if(m_dataContainer->GetDataLong(TAG_ACQ_M_STAN,stan)==transaction::TAG_FOUND)
		strm << setfill('0') << setw(6) << std::right << stan;

	fieldValue.clear();
	fieldValue = strm.str().c_str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_11_TAG] = fieldValue;

//	DBGF_TRACE("GetField11Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField12Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::ostringstream stream;
	fieldValue.clear();

	DBGF_TRACE("GetField12Value");
	struct tm txndateTime = {0};

	DBGF_TRACE("Initial txndateTime yyyy-mm-dd %d-%d-%d hh:MM:ss %d:%d:%d",
	            txndateTime.tm_year,
	            txndateTime.tm_mon,
	            txndateTime.tm_mday,
	            txndateTime.tm_hour,
	            txndateTime.tm_min,
	            txndateTime.tm_sec);

	m_dataContainer->GetDateTime(TAG_TXN_DATE_TIME,txndateTime);		// Local transaction date and time

    DBGF_TRACE("Received txndateTime yyyy-mm-dd %d-%d-%d hh:MM:ss %d:%d:%d",
                txndateTime.tm_year,
                txndateTime.tm_mon,
                txndateTime.tm_mday,
                txndateTime.tm_hour,
                txndateTime.tm_min,
                txndateTime.tm_sec);

	stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_year%100;
	stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_mon + 1;
	stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_mday;
	stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_hour;
	stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_min;
	stream << std::setw(2) << std::setfill('0') << std::right << txndateTime.tm_sec;
	
	DBGF_TRACE("formated with sstream %s", stream.str().c_str());
	DBGF_TRACE("use hardcoded 155959 for now");
	fieldValue = "151231235959";//stream.str();
	fieldLength = fieldValue.length();

	RequestData[FIELD_12_TAG] = fieldValue;
	
	DBGF_TRACE("GetField12Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void AcquirerMessageData::GetField14Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	int cardEntryMode = 0;
	fieldValue = "";
	fieldLength = 0;

	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

	if(cardEntryMode == card::ICard::MANUAL)
	{
		m_dataContainer->GetDataString(TAG_CARD_EXPIRY_DATE, fieldValue);
		fieldLength = fieldValue.length();
		RequestData[FIELD_14_TAG] = fieldValue;
	}
}

void AcquirerMessageData::GetField18Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue = m_configParams.businessDayTerminal;
	fieldLength = fieldValue.length();

	RequestData[FIELD_18_TAG] = fieldValue;
	
//	DBGF_TRACE("GetField18Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}


void AcquirerMessageData::GetField19Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue = "";
	fieldLength = 0;

	fieldValue = m_configParams.nii;
	fieldLength = fieldValue.length();

	RequestData[FIELD_19_TAG] = fieldValue;

//	DBGF_TRACE("GetField19Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void AcquirerMessageData::GetField22Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	unsigned char pinStatus;
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	int len;
	std::string str = "";
	long transactionInfo = 0;
	unsigned char POSData[20];
	bool emvEnabled = false;
	bool ctlsEnabled = false;
	fieldLength = cardEntryMode = pinStatus = len = 0;
    transaction::GenericDataContainer txnData = *m_dataContainer;

    std::string txnID = "";
    txnData.GetDataString(TAG_TXN_PARENT_ID, txnID);
    if(!txnID.empty())
    {
        DBGF_TRACE("Parent Txn ID [%s]", txnID.c_str());
        std::map<std::string, std::string> txnReference;
        txnReference[TAG_TXN_ID] = txnID;

        int totalCount = 0;
        int result = m_journalReference->GetTxn(txnReference, txnData, totalCount);
    }

	emvEnabled = m_configParams.emvEnabled;
	ctlsEnabled = m_configParams.ctlsEnabled;

	txnData.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	txnData.GetDataChar(TAG_TXN_PIN_STATUS, pinStatus);
	txnData.GetDataLong(TAG_TXN_INFO, transactionInfo);

	//Additional Pad
	str.append("0");

	//Bit 1
	if(ctlsEnabled)
		str.append("A");
	else if(emvEnabled)
		str.append("5");
	else
		str.append("2");

	//Bit 2-4 : Fixed
	str.append("101");

	//Bit 5
	if(cardEntryMode == card::ICard::MANUAL)
	{
		int manualEntryType = 0;
		if(txnData.GetDataInt(TAG_CARD_MANUAL_ENTRY_TYPE, manualEntryType) == transaction::TAG_FOUND)
		{
			switch((card::ICard::_ManualEntryType)manualEntryType)
			{
				case card::ICard::CUSTOMER:
				case card::ICard::ECS:
				case card::ICard::ECN:
					str.append("0");
					break;
				case card::ICard::MAIL:
					str.append("2");
					break;
				case card::ICard::PHONE:
					str.append("3");
					break;
				case card::ICard::RCUR:
					str.append("4");
					break;
				default:
					str.append("1");
					break;
			}
		}
		else
			str.append("1");
	}
	else
		str.append("0");

	//Bit 6
	if(cardEntryMode == card::ICard::MANUAL)
	{
		int manualEntryType;
		if(txnData.GetDataInt(TAG_CARD_MANUAL_ENTRY_TYPE, manualEntryType) == transaction::TAG_FOUND)
 		{
			switch((card::ICard::_ManualEntryType)manualEntryType)
			{
				case card::ICard::CUSTOMER:
				case card::ICard::ECS:
				case card::ICard::ECN:
					str.append("1");
					break;
				default:
					str.append("0");
					break;
			}
 		}
 		else
 			str.append("0");
	}
	else
		str.append("1");

	//Bit 7
	if (transactionInfo & TXN_INFO_CTLS_MSD)
	    str.append("8");
	else if(cardEntryMode == card::ICard::CTLS)
		str.append("7");
	else if(cardEntryMode == card::ICard::MANUAL)
		str.append("6");
	else if(cardEntryMode == card::ICard::CONTACT)
		str.append("5");
	else
		str.append("2");

	//Bit 8
	if (transactionInfo & TXN_INFO_CVM_NO_CVM)
        str.append("0");
	else if(pinStatus == common::PIN_PROMPTED_AND_ENTERED)
		str.append("1");
	else
		str.append("5");

	//Bit 9
    if (transactionInfo & TXN_INFO_CVM_NO_CVM)
        str.append("0");
    else if ((pinStatus == common::PIN_PROMPTED_AND_ENTERED) && (transactionInfo & TXN_INFO_CVM_OFFLINE_PIN))
        str.append("1");
    else if ((pinStatus == common::PIN_PROMPTED_AND_ENTERED) && (transactionInfo & TXN_INFO_CVM_ONLINE_PIN))
        str.append("3");
	else
		str.append("4");

	//Bit 10
	if(emvEnabled)
		str.append("3");
	else
		str.append("1");

	//Bit 11-15 : Fixed for Now
	str.append("4C101");
	utility::bcd::ascii_to_hex_buffer((unsigned char*)str.c_str(), POSData, &len);

	fieldValue.clear();
	fieldValue.append((char*)POSData, len);
	fieldLength = 8;
	RequestData[FIELD_22_TAG] = fieldValue;
}

void AcquirerMessageData::GetField23Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue = "";
	fieldLength = 0;
	stringstream strm;
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
    transaction::GenericDataContainer txnData = *m_dataContainer;

    std::string txnID = "";
    txnData.GetDataString(TAG_TXN_PARENT_ID, txnID);
    if(!txnID.empty())
    {
        DBGF_TRACE("Parent Txn ID [%s]", txnID.c_str());
        std::map<std::string, std::string> txnReference;
        txnReference[TAG_TXN_ID] = txnID;
        int totalCount = 0;
        int result = m_journalReference->GetTxn(txnReference, txnData, totalCount);
    }

    long txnInfo = 0;
    txnData.GetDataLong(TAG_TXN_INFO, txnInfo);

    if ((txnInfo & TXN_INFO_EARLY_EMV) || (txnInfo & TXN_INFO_CTLS_MSD))
        return;


	txnData.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

	if ((cardEntryMode != card::ICard::CONTACT) && (cardEntryMode != card::ICard::CTLS))
		return;

	if (txnData.GetDataBinary(TAG_CARD_5F34_PAN_SEQ_NO, fieldValue) == transaction::TAG_NOTFOUND)
	    return;

	uint64_t value = 0L;
	utility::bcd::bcd_to_int((const unsigned char *)fieldValue.c_str(), 1, value);
	strm << std::setw(3) << std::setfill('0') << std::right << (int)value;

	fieldValue.clear();
	fieldValue = strm.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_23_TAG] = fieldValue;

//	DBGF_TRACE("GetField23Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void AcquirerMessageData::GetField24Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	int txnType;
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
}

void AcquirerMessageData::GetField25Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    fieldValue = "";
    fieldLength = 0;

    long txnInfo = 0L;
    m_dataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    if (!(txnInfo & TXN_INFO_CARD_FALLBACK_CT))
    {
        return;
    }

    fieldValue = "1504";
    fieldLength = fieldValue.length();
    RequestData[FIELD_25_TAG] = fieldValue;

//    DBGF_TRACE("GetField25Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void AcquirerMessageData::GetField30Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    fieldValue.clear();
    stringstream strm;

    int txnType = UNDEFINED;
    m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);

    common::Amount originalAmt;
    switch(txnType)
    {
        case COMPLETION:
            m_dataContainer->GetDataAmount(TAG_TXN_PARENT_TOTAL_AMT, originalAmt);
            strm << std::setw(12) << std::setfill('0') << std::right << originalAmt.GetValue() << std::setw(12) << std::setfill('0') << std::right << fieldValue;
            break;

        case TIP_ADJUST:
        case CANCELLATION:
            m_dataContainer->GetDataAmount(TAG_TXN_BASE_AMT, originalAmt);
            strm << std::setw(12) << std::setfill('0') << std::right << originalAmt.GetValue() << std::setw(12) << std::setfill('0') << std::right << fieldValue;
            break;
    }

    fieldValue = strm.str();
    RequestData[FIELD_30_TAG] = fieldValue;
    fieldLength = fieldValue.length();
//    DBGF_TRACE("GetField30Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

}

void AcquirerMessageData::GetField32Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{

	fieldValue.clear();
	fieldValue = m_configParams.aiic;
	fieldLength = fieldValue.length();
	RequestData[FIELD_32_TAG] = fieldValue;
	m_dataContainer->SetDataString(TAG_ACQ_M_AIIC, fieldValue);
	
//	DBGF_TRACE("GetField32Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField35Value(DL_UINT16  msgId, std::string& fieldValue, DL_UINT16& fieldLength)
{
	int length = 0;
        int cardEntryMode = 0;
	fieldValue = "";
	fieldLength = 0;

	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if((cardEntryMode == card::ICard::MSR) ||(cardEntryMode == card::ICard::CONTACT) || (cardEntryMode == card::ICard::CTLS))
	{
	    m_dataContainer->GetDataString(TAG_CARD_TRACK2_DATA, fieldValue);
	    m_dataContainer->GetDataInt(TAG_CARD_TRACK2_LENGTH, length);
	    fieldLength = length;
	    RequestData[FIELD_35_TAG] = fieldValue;
	}

//	DBGF_TRACE("GetField35Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField37Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    fieldValue = "";
    fieldLength = 0;

    if((transaction::TAG_FOUND == m_dataContainer->GetDataString(TAG_ACQ_M_RRN, fieldValue)) && (fieldValue.length() > 0))
    {
        utility::replaceStringInPlace(fieldValue, " ", "");
    	stringstream strm;
    	strm << std::setw(12) << std::setfill('0') << std::right << fieldValue.c_str();
    	fieldValue.clear();
    	fieldValue = strm.str();
    	fieldLength = fieldValue.length();
	
    	RequestData[FIELD_37_TAG] = fieldValue;
    }
//	DBGF_TRACE("GetField37Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField38Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    fieldValue = "";
    fieldLength = 0;

    if((transaction::TAG_FOUND == m_dataContainer->GetDataString(TAG_ACQ_M_AUTH_CODE, fieldValue)) && (fieldValue.length() > 0))
    {
    	stringstream strm;
    	strm << std::setw(6) << std::setfill('0') << std::right << fieldValue.c_str();

    	fieldValue.clear();
    	fieldValue = strm.str();
    	fieldLength = fieldValue.length();
	
    	RequestData[FIELD_38_TAG] = fieldValue;
    }
    DBGF_TRACE("GetField38Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField39Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    fieldValue = "";
    fieldLength = 0;
    m_dataContainer->GetDataString(TAG_TXN_DE39_DATA,fieldValue);
	fieldLength = fieldValue.length();

    RequestData[FIELD_39_TAG] = fieldValue;

//    DBGF_TRACE("GetField39Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField41Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue.clear();
	m_dataContainer->GetDataString(TAG_ACQ_M_TID,fieldValue);
	if (fieldValue.length() == 0)
	{
	    DBGF_TRACE("Cannot get TID. use 12345678");
	    fieldValue = "12345678";
	}
	fieldLength = fieldValue.length();
	RequestData[FIELD_41_TAG] = fieldValue;

//	DBGF_TRACE("GetField41Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField42Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue.clear();
	m_dataContainer->GetDataString(TAG_ACQ_M_MID,fieldValue);

	//Forcefully set fixed length
	fieldValue.resize(15);
	fieldLength = fieldValue.length();
	RequestData[FIELD_42_TAG] = fieldValue;
//	DBGF_TRACE("GetField42Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField48Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::string cvm = "0000", temp, password;
	std::string extTxnType ="9999", cvvReasonVal ="00";
	std::string userIdTagHeader = "000102", pswdTagHeader = "000202";
	std::stringstream strm;
	int txnType = 0, cvvReason = 0, userId = 0;
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	bool sendUserId = false, sendPassword = false;

	m_dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	m_dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

	if(m_dataContainer->GetDataInt(TAG_TXN_USER_ID, userId)== transaction::TAG_FOUND)
	{
//		cMgr->get(config::CONFIG_USER_MANAGEMENT_SEND_UID, sendUserId);
//		cMgr->get(config::CONFIG_USER_MANAGEMENT_HOST_PASSWORD_VALIDATION, sendPassword);
		sendUserId = (sendPassword ? true : sendUserId);
	}

	// Send DE48 only for manual entry or merchant deposit or if user processing is enabled
	if(!((cardEntryMode == card::ICard::MANUAL) || (txnType == common::MERCHANT_DEPOSIT) || sendUserId))
		return;

	if(m_dataContainer->GetDataString(TAG_CARD_CVV, cvm) != transaction::TAG_FOUND)
		cvvReasonVal = "00";
	else if (m_dataContainer->GetDataInt(TAG_CARD_CVV_BYPASS_REASON, cvvReason) == transaction::TAG_FOUND)
	{
		DBGF_TRACE("GetField48Value cvvReason %d ",cvvReason);
		if(cvvReason == card::ICard::CVV_REASON_UNDEFINED || cvvReason == card::ICard::CVV_NOT_PROVIDED)
			cvvReasonVal = "00";
		else if(cvvReason == card::ICard::CVV_NOT_READABLE)
			cvvReasonVal = "02";
		else if(cvvReason == card::ICard::CVV_NOT_ON_CARD)
			cvvReasonVal = "09";
		else
			cvvReasonVal = "01";
	}
	else if(cardEntryMode == card::ICard::MANUAL)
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

	if(txnType == common::MERCHANT_DEPOSIT)
		extTxnType = "9000";

	temp.clear();
	utility::bcd::string_to_bcd(extTxnType, temp, 2);
	fieldValue.append(temp);

	// Add user id and password
	if(sendUserId)
	{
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

void AcquirerMessageData::GetField49Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    fieldValue.clear();
    fieldValue = m_configParams.currencyCode;
    fieldLength = fieldValue.length();
    RequestData[FIELD_49_TAG] = fieldValue;

//    DBGF_TRACE("GetField49Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField50Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
#if 0
		fieldValue = m_configParams.currencyCode;
		fieldLength = fieldValue.length();
#endif

	fieldValue = "000";
	fieldLength = 3;

	RequestData[FIELD_50_TAG] = fieldValue;
}

void AcquirerMessageData::GetField52Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    long txnInfo = 0L;
    m_dataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

    if (!(txnInfo & TXN_INFO_CVM_ONLINE_PIN))
    {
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
//    result = Sec_RetrieveEncryptedPIN( SPSHostID, &pinBlockPara, 1, propData, &pinBlock, &errCode, SC_APITimeOut );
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
    int len=0;
    memset(pinBlock,0,sizeof(pinBlock));
    if(transaction::TAG_NOTFOUND== m_dataContainer->GetDataString(TAG_CARD_ONLINE_PIN_BLOCK, strPinBlock))
    {
    	   DBGF_TRACE("TAG_CARD_ONLINE_PIN_BLOCK:Not found online PIN");
    	        return;
    }
    utility::bcd::ascii_to_hex_buffer((unsigned char *)strPinBlock.c_str(), (unsigned char *)pinBlock, &len);
    DBGF_TRACE("strPinBlock:%s  (len):%d",strPinBlock.c_str(),len);
    DBGF_TRACE("pinBlock:%X%X%X%X%X%X%X%X",pinBlock[0],pinBlock[1],pinBlock[2],pinBlock[3],pinBlock[4],pinBlock[5],pinBlock[6],pinBlock[7]);
    fieldValue.append((char *)pinBlock, len);
    fieldLength = len;
	RequestData[FIELD_52_TAG] = fieldValue;
}


//TODO: Need to remove char buffers.
void AcquirerMessageData::GetField54Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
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

int AcquirerMessageData::DeserializeSchemeAdditionalTags(transaction::GenericDataContainer & txnData)
{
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

std::vector<std::string> AcquirerMessageData::InitializeTagListCtls(transaction::GenericDataContainer & txnData)
{
    unsigned char mandateTagArray[] = {
                                        "\x9F\x02\x9F\x03\x82\x9F\x36\x9F\x26\x9F\x27\x9F\x34\x9F\x1E\x9F\x0D\x9F\x0E"
                                        "\x9F\x0F\x9F\x09\x9F\x33\x9F\x1A\x95\x5F\x2A\x9A\x9F\x37\x9C\x9F\x06\x9F\x10\x8A\x9F\x35\x9F\x53\x84"
                                      };

    std::string addMandateTagArrayHex;
    std::string tagArray;

    tagArray.assign((const char *)mandateTagArray, sizeof(mandateTagArray)-1); // To eliminate null size is reduced by 1

    if (txnData.GetDataBinary(TAG_CARD_SCHEME_ADD_TAG, addMandateTagArrayHex) == transaction::TAG_FOUND)
    {
        tagArray.append(addMandateTagArrayHex);
    }

    std::string tagTemp;
    std::vector<std::string> tagList = std::vector<std::string> ();

    for (unsigned int i = 0; i < tagArray.length(); i++)
    {
        unsigned char c = (unsigned char )tagArray[i];
        tagTemp.append((const char *)&c, 1);
        if ((c & 0x1F) != 0x1F)
        {
            if (std::find(tagList.begin(), tagList.end(), tagTemp) == tagList.end()) // Removing the duplicate entry
            {
                tagList.push_back(tagTemp);
            }
            tagTemp.clear();
        }
    }

    return tagList;
}

std::vector<std::string> AcquirerMessageData::InitializeMandateTagList(transaction::GenericDataContainer & txnData)
{
    unsigned char mandateTagArray[] = {
                                        "\x9F\x02\x9f\x03\x82\x9f\x36\x9f\x26\x9f\x27\x9f\x34\x9f\x1e\x9f\x0d\x9f\x0e"
                                        "\x9f\x0f\x9f\x09\x9f\x33\x9f\x1a\x9f\x35\x95\x5f\x2a\x9a\x9c\x9f\x37\x9f\x06"
                                      };

    std::string addMandateTagArrayHex;
    std::string tagArray;

    tagArray.assign((const char *)mandateTagArray, sizeof(mandateTagArray)-1); // To eliminate null size is reduced by 1

    if (txnData.GetDataBinary(TAG_CARD_SCHEME_ADD_TAG, addMandateTagArrayHex) == transaction::TAG_FOUND)
    {
        tagArray.append(addMandateTagArrayHex);
    }

    std::string tagTemp;
    std::vector<std::string> tagList = std::vector<std::string> ();

    for (unsigned int i = 0; i < tagArray.length(); i++)
    {
        unsigned char c = (unsigned char )tagArray[i];
        tagTemp.append((const char *)&c, 1);
        if ((c & 0x1F) != 0x1F)
        {
            if (std::find(tagList.begin(), tagList.end(), tagTemp) == tagList.end()) // Removing the duplicate entry
            {
                tagList.push_back(tagTemp);
            }
            tagTemp.clear();
        }
    }

    return tagList;
}

bool AcquirerMessageData::AppendTLV(std::string tag, std::string & tlv, transaction::GenericDataContainer & txnData)
{
    std::string tagValue;
    bool result = false;
    tlv.append(tag);
    if (txnData.GetDataBinary(tag, tagValue) != transaction::TAG_NOTFOUND)
    {
        tlv.append(1, (char)tagValue.length());
        tlv.append((const char *)tagValue.c_str(), tagValue.length());
        result = true;
    }
    else
    {
        tlv.append(1, (char)0x00);
    }

    return result;
}


void AcquirerMessageData::GetField55Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue = "";
	fieldLength = 0;

    transaction::GenericDataContainer txnData = *m_dataContainer;
    std::string txnID = "";
    txnData.GetDataString(TAG_TXN_PARENT_ID, txnID);
    if(!txnID.empty())
    {
        std::map<std::string, std::string> txnReference;
        txnReference[TAG_TXN_ID] = txnID;
        int totalCount = 0;
        int result = m_journalReference->GetTxn(txnReference, txnData, totalCount);
    }

    long txnInfo = 0;
    txnData.GetDataLong(TAG_TXN_INFO, txnInfo);
	if ((txnInfo & TXN_INFO_EARLY_EMV) || (txnInfo & TXN_INFO_CTLS_MSD))
	{
	    return;
	}

	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;

    txnData.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

    std::string strAid;
    bool isEpal = false;

    if ((txnData.GetDataBinary(TAG_CARD_9F06_AID, strAid) == transaction::TAG_FOUND) && (std::memcmp(strAid.c_str(), RID_EPAL, 5) == 0))
        isEpal = true;

    if (cardEntryMode == card::ICard::CTLS)
    {
        // For CTLS, All tags need to be considered as optional tag
        DeserializeSchemeAdditionalTags(txnData);
        std::vector<std::string> tagList = InitializeTagListCtls(txnData);
        if (tagList.size())
        {
            // Form a field 55 packet
            std::vector<std::string>::iterator it = tagList.begin();
            for (; it != tagList.end(); ++it)
            {
                if ((std::memcmp(it->c_str(), TAG_CARD_95_TVR, it->length()) == 0) && isEpal)
                {
                    // For ePAL, set the TVR to 00 00 00 00 00 before sending to the host
                    fieldValue.append("\x95\x05\x00\x00\x00\x00\x00", 7);
                }
                else
                {
                    std::string tlv;
                    if (AppendTLV(*it, tlv, txnData))
                    {
                        fieldValue.append(tlv);
                    }
                }

            }
        }
        fieldLength = fieldValue.length();
    }
    else if ((cardEntryMode == card::ICard::CONTACT))
	{
        DeserializeSchemeAdditionalTags(txnData);
        // Adding Mandate Tags
        std::vector<std::string> tagList = InitializeMandateTagList(txnData);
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
        tagList.push_back("\x9F\x10");
        tagList.push_back("\x8A");

        // Enable 84 tag only for EPAL transaction - ADKRA-3316
        if(isEpal)
            tagList.push_back("\x84");

        if (tagList.size())
        {
            // Form a field 55 packet
            std::vector<std::string>::iterator it = tagList.begin();
            for (; it != tagList.end(); ++it)
            {
                std::string tlv;
                if (AppendTLV(*it, tlv, txnData))
                {
                    fieldValue.append(tlv);
                }
            }
        }
        fieldLength = fieldValue.length();
    }

//    DBGF_TRACE("GetField55Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::GetField56Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    int result = -1;
    fieldValue = "";
    fieldLength = 0;
    bool processParentInfo = false;

    if(!m_dataContainer || !m_journalReference)
        return;

    transaction::GenericDataContainer parentTxnData;

    // Copy parent transaction data
    parentTxnData = *m_dataContainer;

    std::string txnID = "";
    m_dataContainer->GetDataString(TAG_TXN_PARENT_ID, txnID);
    if(txnID.empty())
    {
        processParentInfo = true;
        result = SUCCESS;
    }
    else
    {
        std::map<std::string, std::string> txnReference;
        txnReference[TAG_TXN_ID] = txnID;
        int totalCount = 0;
        result = m_journalReference->GetTxn(txnReference, parentTxnData, totalCount);
    }

    if(result == SUCCESS)
    {
        std::ostringstream strm;

        // Original transaction message type
        int msgId = 0;
        if(parentTxnData.GetDataInt(processParentInfo ? TAG_ACQ_M_PARENT_MSG_ID : TAG_ACQ_M_MSG_ID, msgId) != transaction::TAG_FOUND)
            return;

        strm << setfill('0') << std::setw(4) << msgId;
        fieldValue.append(strm.str());

        long stan = 0L;
        if(parentTxnData.GetDataLong(processParentInfo ? TAG_ACQ_M_PARENT_STAN : TAG_ACQ_M_STAN, stan) != transaction::TAG_FOUND)
        {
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
        if(parentTxnData.GetDateTime(processParentInfo ? TAG_ACQ_PARENT_TX_DATE_TIME : TAG_ACQ_TX_DATE_TIME, dateTime) != transaction::TAG_FOUND)
        {
            fieldValue = "";
            fieldLength = 0;
            return;
        }

        // YYYYMMDDHHMMSS
        strm.clear();
        strm.str(std::string());
        strm << setfill('0') << std::setw(2) << std::right << dateTime.tm_mon
                << setfill('0') << std::setw(2) << std::right << dateTime.tm_mday
                << setfill('0') << std::setw(2) << std::right << dateTime.tm_hour
                << setfill('0') << std::setw(2) << std::right << dateTime.tm_min
                << setfill('0') << std::setw(2) << std::right << dateTime.tm_sec;

        DBGF_TRACE("Date and Time: %s", strm.str().c_str());
        fieldValue.append(strm.str());

        // Original transaction AIIC
        std::string aiic = "";
        if(parentTxnData.GetDataString(processParentInfo ? TAG_ACQ_M_PARENT_AIIC : TAG_ACQ_M_AIIC, aiic) != transaction::TAG_FOUND)
        {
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

int  AcquirerMessageData::GetField60Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{

	DBGF_TRACE("GetField60Value - NMIC %s", m_messageParams->NMIC.c_str());

	if((msgId == 9820) &&  (m_messageParams->NMIC == "191"))
	{
		return Get191Field60Value(fieldValue,fieldLength);
	}
	else if((msgId == 9820) &&  (m_messageParams->NMIC == "192"))
	{
		return Get192Field60Value(fieldValue,fieldLength);
	}
	else if((msgId == 9820) &&  (m_messageParams->NMIC == "193"))
	{
		return Get193Field60Value(fieldValue,fieldLength);
	}
	else if((msgId == 1800 && m_messageParams->NMIC == "001") || (msgId == 1820 && m_messageParams->NMIC == "101"))
	{
		return Get001or101Field60Value(fieldValue,fieldLength);
	}

//	DBGF_TRACE("GetField60Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());

	RequestData[FIELD_60_TAG] = fieldValue;
	return 0;
}


/**
 * @param fieldValue (out)
 * @param fieldLength (out)
 */
int AcquirerMessageData::Get191Field60Value(std::string& fieldValue, DL_UINT16& fieldLength)
{
    DBGF_TRACE("Get191Field60Value entry");
//   DL_UINT16 field60Len = 0;
//   DL_UINT16 fieldOffset = 0;
   unsigned char KeyDataBuffer[MAX_BUFF] = {0};
   std::ostringstream stream;
   u_long KeyDataBufferLen = MAX_BUFF;

   char PPID[CC_PPID_LEN+1] = {0};
   int sSKmanPKtcuModulousLen = 0, sSKmanPKtcuExponentLen = 0, PKtcuExponentLen = 0, PPIDLen = 0;
   char sSKmanPKtcuModulous[HEX_sSK_PKtcu_MOD_LEN + 1] = {0};
   char sSKmanPKtcuExponent[HEX_sSK_PKtcu_EXP_LEN + 1] = {0};
   char PKtcuExponent[HEX_PKtcu_EXP_LEN+1] = {0};
   u_long len = 0;


   int retVal = -1;
   unsigned char errCode;
   DBGF_TRACE("Sec_GetKeyData KeyTypeTCURSAPublic ...");
   retVal = com_verifone_seccmd::Sec_GetKeyData( SPSHostID, KeyTypeTCURSAPublic, (char*)KeyDataBuffer, &KeyDataBufferLen, &errCode, SC_APITimeOut);
   if(retVal != 0 || errCode != 0)
   {
       DBGF_TRACE("Sec_GetKeyData retVal %d errCode %d", retVal, errCode);
       ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_191_ERROR);
   }
   DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x Length:%d ErrCode:%d",retVal, KeyDataBufferLen, errCode);

   sSKmanPKtcuModulousLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,
                                    TAG_SSKMAN_PKTCU_MOD,
                                    strlen(TAG_SSKMAN_PKTCU_MOD),
                                    sSKmanPKtcuModulous,
                                    sizeof(sSKmanPKtcuModulous));

   if(sSKmanPKtcuModulousLen <= 0)
   {
      ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);
   }


   if((sSKmanPKtcuExponentLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_SSKMAN_PKTCU_EXP, strlen(TAG_SSKMAN_PKTCU_EXP), sSKmanPKtcuExponent, sizeof(sSKmanPKtcuExponent))) <= 0)
	ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);

   if((PKtcuExponentLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_PKTCU_EXP, strlen(TAG_PKTCU_EXP), PKtcuExponent, sizeof(PKtcuExponent))) <= 0)
	ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);

   if((PPIDLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
	ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_191_ERROR);

   memset(KeyDataBuffer,0,sizeof(KeyDataBuffer));

   len = sSKmanPKtcuModulousLen + sSKmanPKtcuExponentLen;
   utility::bcd::int_to_bcd(len, KeyDataBuffer, 2);
   fieldLength += 2;

   memcpy(KeyDataBuffer + fieldLength, sSKmanPKtcuModulous, sSKmanPKtcuModulousLen);
   fieldLength += sSKmanPKtcuModulousLen;

   memcpy(KeyDataBuffer + fieldLength, sSKmanPKtcuExponent, sSKmanPKtcuExponentLen);
   fieldLength += sSKmanPKtcuExponentLen;
  
   memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
   fieldLength += PPIDLen;

   len = PKtcuExponentLen;
   utility::bcd::int_to_bcd(len, KeyDataBuffer + fieldLength, 2);
   fieldLength += 2;

   memcpy(KeyDataBuffer + fieldLength, PKtcuExponent, PKtcuExponentLen);
   fieldLength += PKtcuExponentLen;

   printHexLog(KeyDataBuffer ,fieldLength);

   fieldValue.clear();
   fieldValue.append((char*)KeyDataBuffer,fieldLength);

//   DBGF_TRACE("Field Length:%d ",fieldLength);

   printHexLog((unsigned char*)fieldValue.c_str(),fieldLength);

   return SUCCESS;
}

int AcquirerMessageData::Get192Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    DBGF_TRACE("Get192Field60Value entry");
//  DL_UINT16 fieldOffset = 0;
  unsigned char KeyDataBuffer[MAX_BUFF] = {0};
  u_long KeyDataBufferLen = MAX_BUFF;

  char PPID[8+1] = {0};
  int sSKtcuDataLen = 0, PPIDLen = 0;
  char sSKtcuData[HEX_sSKtcu_Data_LEN + 1] = {0};
//  short len = 0;


   int retVal = 0;
   unsigned char errCode;
   DBGF_TRACE("Sec_GetKeyData KeyTypeEncryptedKI ...");
   retVal = com_verifone_seccmd::Sec_GetKeyData( SPSHostID, KeyTypeEncryptedKI, (char*)KeyDataBuffer, &KeyDataBufferLen, &errCode, SC_APITimeOut);
   if(retVal != 0 || errCode != 0)
   {
       DBGF_TRACE("Sec_GetKeyData retVal %d errCode %d", retVal, errCode);
       ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_192_ERROR);
   }
   DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x ErrCode:%d",retVal, errCode);


	if((sSKtcuDataLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_SSKTCU_DATA, strlen(TAG_SSKTCU_DATA), sSKtcuData, sizeof(sSKtcuData))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_192_ERROR);

	if((PPIDLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
		ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_192_ERROR);

	memset(KeyDataBuffer,0,sizeof(KeyDataBuffer));

	utility::bcd::int_to_bcd(sSKtcuDataLen, KeyDataBuffer , 2);
	fieldLength += 2;

	memcpy(KeyDataBuffer + fieldLength, sSKtcuData, sSKtcuDataLen);
	fieldLength += sSKtcuDataLen;

	memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
	fieldLength += PPIDLen;

	fieldValue.clear();
	fieldValue.append((char*)KeyDataBuffer,fieldLength);

	printHexLog((unsigned char*)fieldValue.c_str(),fieldLength);
	return SUCCESS;
}

int AcquirerMessageData::Get193Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
    DBGF_TRACE("Get193Field60Value entry");
//   DL_UINT16 fieldOffset = 0;
	  unsigned char KeyDataBuffer[MAX_BUFF] = {0};
	  u_long KeyDataBufferLen = MAX_BUFF;

	  char PPID[CC_PPID_LEN+1] = {0};
	  int KCVKIADataLen = 0, PPIDLen = 0;
	  char KCVKIAData[KVC_KIA_LEN+1] = {0};
//   short len = 0;


   int retVal = 0;
   unsigned char errCode;
   DBGF_TRACE("Sec_GetKeyData KeyTypeKVCOfKIA ...");
   retVal = com_verifone_seccmd::Sec_GetKeyData( SPSHostID, KeyTypeKVCOfKIA, (char*)KeyDataBuffer, &KeyDataBufferLen, &errCode, SC_APITimeOut);
   if(retVal != 0 || errCode != 0)
   {
       DBGF_TRACE("Sec_GetKeyData retVal %d errCode %d", retVal, errCode);
       ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_193_ERROR);
   }
   DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x ErrCode:%d",retVal, errCode);

   if((KCVKIADataLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_KVC_KIA, strlen(TAG_KVC_KIA), KCVKIAData, sizeof(KCVKIAData))) <= 0)
			ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_193_ERROR);

		if((PPIDLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
			ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_193_ERROR);

		memset(KeyDataBuffer,0,sizeof(KeyDataBuffer));

		memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
		fieldLength += PPIDLen;

		memcpy(KeyDataBuffer + fieldLength, KCVKIAData, KCVKIADataLen);
		fieldLength += KCVKIADataLen;

		fieldValue.clear();
		fieldValue.append((char*)KeyDataBuffer,fieldLength);

		printHexLog((unsigned char*)fieldValue.c_str(),fieldLength);

		return SUCCESS;
}


int AcquirerMessageData::Get001or101Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
//   DL_UINT16 fieldOffset = 0;
	  unsigned char KeyDataBuffer[MAX_BUFF] = {0};
	  u_long KeyDataBufferLen = MAX_BUFF;

	  char PPID[CC_PPID_LEN+1] = {0};
	  char PPASNData[ePPASN_LEN+1] = {0};
	  unsigned char KEKFlag = 1;
	  int PPASNDataLen = 0, PPIDLen = 0;
//   short len = 0;


   int retVal = 0;
   unsigned char errCode;
   retVal = com_verifone_seccmd::Sec_GetKeyData( SPSHostID, KeyTypeEncryptedPPASN, KEKFlag,(char*)KeyDataBuffer, &KeyDataBufferLen, &errCode, SC_APITimeOut);   if(retVal != 0 || errCode != 0)
   {
      ERROR_RETURN(ACQ_SEC_API_GET_KEY_DATA_001_101_ERROR);
   }
   DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x ErrCode:%d",retVal, errCode);

   if((PPIDLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
			ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_001_101_ERROR);

		if((PPASNDataLen = FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_eKIAn_PPASN, strlen(TAG_eKIAn_PPASN), PPASNData, sizeof(PPASNData))) <= 0)
			ERROR_RETURN(ACQ_SEC_GET_KEY_DATA_TLV_001_101_ERROR);
	
		memset(KeyDataBuffer,0,sizeof(KeyDataBuffer));

		memcpy(KeyDataBuffer + fieldLength, PPID, PPIDLen);
		fieldLength += PPIDLen;

		KeyDataBuffer[fieldLength] = KEKFlag + 0x30;
		fieldLength++;

		memcpy(KeyDataBuffer + fieldLength, PPASNData, PPASNDataLen);
		fieldLength += PPASNDataLen;
		
		fieldValue.clear();
		fieldValue.append((char*)KeyDataBuffer,fieldLength);

		printHexLog((unsigned char*)fieldValue.c_str(),fieldLength);

		return SUCCESS;
}

void AcquirerMessageData::GetField64Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldLength = 8;
	fieldValue.append(fieldLength, (char)0x0);

//	DBGF_TRACE("GetField64Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_64_TAG] = fieldValue;
}

void AcquirerMessageData::GetField70Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue = m_messageParams->NMIC;
	fieldLength = m_messageParams->NMIC.length();

//	DBGF_TRACE("GetField70Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_70_TAG] = fieldValue;
}

void AcquirerMessageData::GetField71Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	m_dataContainer->GetDataString(TAG_ACQ_M_SEQ_NUM, fieldValue);
	fieldLength = fieldValue.length();

//	DBGF_TRACE("GetField71Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_71_TAG] = fieldValue;
}

void AcquirerMessageData::GetField72Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	int length = strlen(SOFTWARE_VERSION);
	unsigned char tagLength[3] = {0};
	utility::bcd::int_to_bcd(length, tagLength, 2);

	fieldValue.append("\x01\x40", 2);
	fieldValue.append((const char *)tagLength,  2);
	fieldValue.append(SOFTWARE_VERSION);
	fieldLength = fieldValue.length();

	std::string buffers;
	m_dataContainer->GetDataBinary(TAG_TXN_DE72_BAD_TAG_DATA,buffers);
	if(buffers.length() > 0)
	{
		fieldValue.clear();
		fieldValue.append(buffers.c_str(),buffers.length());
		fieldLength=buffers.length();
//		DBGF_TRACE("GetField72Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
		std::string reset="";
		m_dataContainer->SetDataString(TAG_TXN_DE72_BAD_TAG_DATA, reset);
	}
}

void AcquirerMessageData::GetField74Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;

	Stream << std::setw(10) << std::setfill('0') << std::right << CreditsNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_74_TAG] = fieldValue;

//	DBGF_TRACE("GetField74Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void AcquirerMessageData::GetField75Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;

	Stream << std::setw(10) << std::setfill('0') << std::right << CreditsRevNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_75_TAG] = fieldValue;

//	DBGF_TRACE("GetField75Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;

}

void AcquirerMessageData::GetField76Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;

	Stream << std::setw(10) << std::setfill('0') << std::right << DebitsNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_76_TAG] = fieldValue;

//	DBGF_TRACE("GetField76Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;

}

void AcquirerMessageData::GetField77Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;
	
	Stream << std::setw(10) << std::setfill('0') << std::right << DebitsRevNumber;

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_77_TAG] = fieldValue;

//	DBGF_TRACE("GetField77Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}


void AcquirerMessageData::GetField86Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;
	Amount creditAmt(CreditsAmount);
	
	Stream << std::setw(16) << std::setfill('0') << std::right << creditAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_86_TAG] = fieldValue;
	
//	DBGF_TRACE("GetField86Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void AcquirerMessageData::GetField87Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;
    Amount creditsRevAmt(CreditsRevAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right << creditsRevAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_87_TAG] = fieldValue;
	
//	DBGF_TRACE("GetField87Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;

}

void  AcquirerMessageData::GetField88Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;
    Amount debitsAmt(DebitsAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right << debitsAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_76_TAG] = fieldValue;
	
//	DBGF_TRACE("GetField76Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void AcquirerMessageData::GetField89Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;
	Amount debitsRevAmt(DebitsRevAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right << debitsRevAmt.GetValue();

	fieldValue = Stream.str();
	fieldLength = fieldValue.length();
	RequestData[FIELD_89_TAG] = fieldValue;
	
//	DBGF_TRACE("GetField89Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void AcquirerMessageData::GetField97Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	std::stringstream Stream;
	std::string sNetSettlementAmount;
	Amount netSettleAmt(NetSettlementAmount);

	Stream << std::setw(16) << std::setfill('0') << std::right << netSettleAmt.GetValue();
	
	sNetSettlementAmount = Stream.str();

	if (NetSettlementAmount > (long long)0)
	{
		fieldValue.append("43",2);
		fieldValue.append(sNetSettlementAmount.c_str(),16);
	}
	else
	{
		fieldValue.append("44",2);
		
		int Pos = sNetSettlementAmount.find('-');
		if(Pos != std::string::npos)
			sNetSettlementAmount.replace(Pos,1,"0");
		
		fieldValue.append(sNetSettlementAmount.c_str(),16);
	}

	fieldLength = fieldValue.length();
	RequestData[FIELD_97_TAG] = fieldValue;
	
//	DBGF_TRACE("GetField97Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	return;
}

void AcquirerMessageData::GetField101Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	//m_dataContainer->GetDataString(TAG_ACQ_M_FILE_NAME, fieldValue);
//	cMgr->get(config::CONFIG_TERMINAL_CONFIG_UPDATE_TYPE,fieldValue);
	fieldLength = fieldValue.length();

//	DBGF_TRACE("GetField101Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
	RequestData[FIELD_101_TAG] = fieldValue;
}

void AcquirerMessageData::GetField109Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue.clear();
	fieldLength = 0;
	if(CreditsFeeAmount > (long long)0)
	{
	    Amount creditFeeAmt(CreditsFeeAmount);
		std::stringstream Stream;
		Stream << std::setw(16) << std::setfill('0') << std::right << creditFeeAmt.GetValue();
		
		fieldValue  = Stream.str();
		fieldLength = fieldValue.length();
	}
 
	 RequestData[FIELD_109_TAG] = fieldValue;
 }
 
void AcquirerMessageData::GetField110Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue.clear();
	fieldLength = 0;
	if(DebitsFeeAmount > (long long)0)
	{
        Amount debitFeeAmt(CreditsFeeAmount);
		std::stringstream Stream;
		Stream << std::setw(16) << std::setfill('0') << std::right << debitFeeAmt.GetValue();
		
		fieldValue  = Stream.str();
		fieldLength = fieldValue.length();
	}
 
	 RequestData[FIELD_110_TAG] = fieldValue;
}
 void AcquirerMessageData::GetField128Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength)
{
	fieldValue = "00000000";
	fieldLength = fieldValue.length();
	RequestData[FIELD_128_TAG] = fieldValue;
}

void AcquirerMessageData::SetField3Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_3_TAG] = fieldValue;

	DBGF_TRACE("SetField3Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField4Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_4_TAG] = fieldValue;

	DBGF_TRACE("SetField4Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField7Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_7_TAG] = fieldValue;

	DBGF_TRACE("SetField7Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField11Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_11_TAG] = fieldValue;

	DBGF_TRACE("SetField11Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField12Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_12_TAG] = fieldValue;

	DBGF_TRACE("SetField12Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField18Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_18_TAG] = fieldValue;

	DBGF_TRACE("SetField18Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField19Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_19_TAG] = fieldValue;

	DBGF_TRACE("SetField19Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField24Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_24_TAG] = fieldValue;
	DBGF_TRACE("SetField24Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}
void AcquirerMessageData::SetField32Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_32_TAG] = fieldValue;

	DBGF_TRACE("SetField32Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField37Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_37_TAG] = fieldValue;

	DBGF_TRACE("SetField37Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField38Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_38_TAG] = fieldValue;

	DBGF_TRACE("SetField38Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField39Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
 {
	ResponseData[FIELD_39_TAG] = fieldValue;

	DBGF_TRACE("SetField39Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
 }

void AcquirerMessageData::SetField41Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_41_TAG] = fieldValue;

	DBGF_TRACE("SetField41Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField42Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_42_TAG] = fieldValue;

	DBGF_TRACE("SetField42Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField46Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_46_TAG] = fieldValue;

	DBGF_TRACE("SetField46Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField50Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_50_TAG] = fieldValue;

	DBGF_TRACE("SetField46Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}


void AcquirerMessageData::SetField55Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_55_TAG] = fieldValue;

	DBGF_TRACE("SetField55Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField60Value(DL_UINT16 msgId, std::string fieldValue, DL_UINT16 fieldLength )
{
	DBGF_TRACE("SetField60Value - fieldLength %d  fieldValue : %s MsgId:%d", fieldLength, fieldValue.c_str(),msgId);

	ResponseData[FIELD_60_TAG].append(fieldValue.c_str(),fieldLength);

	printHexLog((unsigned char*)ResponseData[FIELD_60_TAG].c_str(),fieldLength);

	DBGF_TRACE("GetField60Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

//void AcquirerMessageData::SetField62Value(DL_UINT16 msgId, std::string fieldValue, DL_UINT16 fieldLength )
//{
//	DBGF_TRACE("SetField62Value - fieldLength %d  fieldValue : %s MsgId:%d", fieldLength, fieldValue.c_str(),msgId);
//
//	ResponseData[FIELD_62_TAG].append(fieldValue.c_str(),fieldLength);
//
//	printHexLog((unsigned char*)ResponseData[FIELD_62_TAG].c_str(),fieldLength);
//
//	DBGF_TRACE("GetField62Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
//}

void AcquirerMessageData::SetField64Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_64_TAG] = fieldValue;

	DBGF_TRACE("SetField64Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField68Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_68_TAG] = fieldValue;
	//cMgr->set(config::CONFIG_TERMINAL_CONFIG_UPDATE_STATE,fieldValue);

	DBGF_TRACE("SetField68Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField70Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_70_TAG] = fieldValue;

	DBGF_TRACE("SetField70Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField71Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_71_TAG] = fieldValue;

	DBGF_TRACE("SetField71Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField72Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_72_TAG] = fieldValue;

	printHexLog( (unsigned char *)fieldValue.c_str(), fieldLength);

	DBGF_TRACE("SetField72Value - fieldLength %d  fieldValue : %s[%d]", fieldLength, fieldValue.c_str(), fieldValue.length());
}

void AcquirerMessageData::SetField97Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_97_TAG] = fieldValue;

	printHexLog( (unsigned char *)fieldValue.c_str(), fieldLength);

	DBGF_TRACE("SetField97Value - fieldLength %d  fieldValue : %s[%d]", fieldLength, fieldValue.c_str(), fieldValue.length());
}


void AcquirerMessageData::SetField101Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_101_TAG] = fieldValue;
	//cMgr->set(config::CONFIG_TERMINAL_CONFIG_UPDATE_TYPE,fieldValue);

	DBGF_TRACE("SetField101Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

void AcquirerMessageData::SetField128Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength )
{
	ResponseData[FIELD_128_TAG] = fieldValue;
	
	printHexLog( (unsigned char *)fieldValue.c_str(), fieldLength);

	DBGF_TRACE("SetField128Value - fieldLength %d  fieldValue : %s", fieldLength, fieldValue.c_str());
}

std::string AcquirerMessageData::intToString(DL_SINT32 /*[in]*/value, size_t /*[in]*/width)
{
	std::ostringstream strm;

	if(width <= 0)
	{
		strm << value;
	}
	else
	{
		strm << std::setw(width) << std::setfill('0') << std::right << value;
	}

	return strm.str();
}

int AcquirerMessageData::CalculateHHMMValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue)
{
	outputValue = inputValue + inputOffsetValue;

	DBGF_TRACE("inputValue%d inputOffsetValue:%d inputModulus:%d outputValue:%d",inputValue, inputOffsetValue, inputModulus, outputValue);

	if (outputValue < 0)
	{
		outputValue += inputModulus;
		return -1;
	}
	else if (outputValue >= inputModulus)
	{
		outputValue -= inputModulus;
		return 1;
	}

	return 0;
}

int AcquirerMessageData::CalculateMMDDValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue)
{
	outputValue = inputValue + inputOffsetValue;

	DBGF_TRACE("inputValue%d inputOffsetValue:%d inputModulus:%d outputValue:%d",inputValue, inputOffsetValue, inputModulus, outputValue);

	if (outputValue <= 0)
	{
		outputValue += inputModulus;
		return -1;
	}
	else if (outputValue > inputModulus)
	{
		outputValue -= inputModulus;
		return 1;
	}

	return 0;
}

int AcquirerMessageData::DaysInAMonth(int month, int year)
{
	DL_UINT32 numberOfDays = 0;

	if (month == 4 || month == 6 || month == 9 || month == 11)
	{
		numberOfDays = 30;
	}
	else if (month == 2)
	{
		bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);

		if (isLeapYear)
			numberOfDays = 29;
		else
			numberOfDays = 28;
	}
	else
	  numberOfDays = 31;

	return numberOfDays;
}

void AcquirerMessageData::ConvertToUMTDate(struct tm dateAndTime, struct tm& UMTDateAndTime)
{
	int carry = 0;
	int UMTOffsetAction = 0;
	int UMTOffsetInMinutes = 0;
	int offsetHours = 0, offsetMinutes = 0;

	UMTOffsetAction = m_configParams.umtOffsetAction;
	DBGF_TRACE("UMTOffsetAction: %d", UMTOffsetAction);

	UMTOffsetInMinutes = m_configParams.umtOffsetInMinutes;
	DBGF_TRACE("UMTOffsetInMinutes: %d", UMTOffsetInMinutes);

	// Calculate offset of hours and Minutes based on host configuration
	if (UMTOffsetInMinutes > 0)
	{
		offsetHours = (UMTOffsetInMinutes / 60) % 24;
		offsetMinutes = UMTOffsetInMinutes % 60;
	}

	// Decrement offset of hours and Minutes based on host configuration
	if (UMTOffsetAction != 0x0D)
	{
		offsetHours = -offsetHours;
		offsetMinutes = -offsetMinutes;
	}

	// Calculate UMT seconds
	UMTDateAndTime.tm_sec = dateAndTime.tm_sec;

	// Calculate UMT month
	UMTDateAndTime.tm_mon = dateAndTime.tm_mon;

	// Calculate UMT minutes
	carry = CalculateHHMMValue(dateAndTime.tm_min, offsetMinutes, 60, UMTDateAndTime.tm_min);

	// Calculate UMT hours
	carry = CalculateHHMMValue(dateAndTime.tm_hour, offsetHours + carry, 24, UMTDateAndTime.tm_hour);

	if (carry != 0)
	{
		bool calculateDaysLater = false;

		// Calculate UMT days
		carry = CalculateMMDDValue(dateAndTime.tm_mday, carry, DaysInAMonth(UMTDateAndTime.tm_mon, dateAndTime.tm_year), UMTDateAndTime.tm_mday);

		if (carry == -1)
		{
			calculateDaysLater = true;
		}

		// Calculate UMT Month
		carry = CalculateMMDDValue(dateAndTime.tm_mon, carry, 12, UMTDateAndTime.tm_mon);

		// Calculate UMT month and days
		if (carry == -1)
		{
			UMTDateAndTime.tm_mon = 12;
			UMTDateAndTime.tm_mday = 31;
		}
		else if (carry == 1)
		{
			UMTDateAndTime.tm_mon = 1;
			UMTDateAndTime.tm_mday = 1;
		}

		// Re-calculate UMT days based on pre-existing condition
		if (calculateDaysLater)
		{
			UMTDateAndTime.tm_mday = DaysInAMonth(UMTDateAndTime.tm_mon, dateAndTime.tm_year);
		}
	}
	else
	{
		// Calculate Days
		UMTDateAndTime.tm_mday = dateAndTime.tm_mday;
	}

	DBGF_TRACE("ConvertToUMTDate DONE");
}
void AcquirerMessageData::Initialize(void)
{
	RequestData.clear();
	ResponseData.clear();
}
void AcquirerMessageData::GetRequestData(std::map<int, std::string> &ReqData)
{
	ReqData = RequestData;
}

void AcquirerMessageData::GetResponseData(std::map<int, std::string> &RespData)
{
	RespData = ResponseData;
}

int AcquirerMessageData::AddTLV(char* buffer, int bufferSize, unsigned int bufferUsed, const char * tag, unsigned int tagSize, const char * value, unsigned int valueSize)
{
	com_verifone_TLVLite::SafeBuffer safeBuffer(buffer, bufferSize, bufferUsed);
	safeBuffer.append(com_verifone_TLVLite::TagLenVal(com_verifone_TLVLite::ConstData_t(tag, tagSize), com_verifone_TLVLite::ConstData_t(value, valueSize)));
	return safeBuffer.getLength();
}

int AcquirerMessageData::FindTLV(const char* buffer, int bufferSize, const char * tag, unsigned int tagSize, char* value, unsigned int maxValueSize)
{
	int valueLen = 0;
	com_verifone_TLVLite::ConstData_t tlvData(buffer, bufferSize);

	com_verifone_TLVLite::ConstData tlvVal = com_verifone_TLVLite::findTagValueInPool(tlvData, com_verifone_TLVLite::ConstData_t(tag, tagSize));

	valueLen = (maxValueSize >= tlvVal.getSize()) ? tlvVal.getSize() : maxValueSize;
	memcpy(value, tlvVal.getCharBuffer(), valueLen);

	return valueLen;
}

int AcquirerMessageData::GetHostTotals()
{
#if 0
	int result;
//	BendigoHostTotals hostTotals;	
//	BendigoJournal *m_journal;
//	m_journal = (journal::BendigoJournal *)m_journalReference;

//    result = m_journal->GetTotals(hostTotals);

//	if(result != SUCCESS && result != BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)
//		ERROR_RETURN(result);

	CreditsNumber 	 	= hostTotals.GetCreditCount();
	CreditsRevNumber 	= hostTotals.GetCreditReversalCount();
	DebitsNumber 	 	= hostTotals.GetDebitCount();
	DebitsRevNumber  	= hostTotals.GetDebitReversalCount();
    CreditsAmount 	 	= hostTotals.GetCreditAmount();
    CreditsRevAmount 	= hostTotals.GetCreditReversalAmount();
    DebitsAmount 	 	= hostTotals.GetDebitAmount();
    DebitsRevAmount  	= hostTotals.GetDebitReversalAmount();
    NetSettlementAmount = hostTotals.GetNetAmount();
    CreditsFeeAmount 	= hostTotals.GetCreditFeeAmount();
    DebitsFeeAmount		= hostTotals.GetDebitFeeAmount();
	
	DBGF_TRACE("Credit count: %d", CreditsNumber);
	DBGF_TRACE("Credit reversal count: %d", CreditsRevNumber);
	DBGF_TRACE("Debit count: %d", DebitsNumber);
	DBGF_TRACE("Debit reversal count: %d",DebitsRevNumber);
    DBGF_TRACE("Credit amount: %s", CreditsAmount.GetValue().c_str());
	DBGF_TRACE("Credit reversal amount: %s", CreditsRevAmount.GetValue().c_str());
	DBGF_TRACE("Debit amount: %s", DebitsAmount.GetValue().c_str());
	DBGF_TRACE("Debit reversal amount: %s", DebitsRevAmount.GetValue().c_str());
	DBGF_TRACE("Net amount: %s", NetSettlementAmount.GetValue().c_str());
	DBGF_TRACE("Credit Fee amount: %s", CreditsFeeAmount.GetValue().c_str());
	DBGF_TRACE("Debit Fee amount: %s", DebitsFeeAmount.GetValue().c_str());

	return SUCCESS;
#endif
	return SUCCESS;
}
#endif
