/*
 * MsrCardTransaction.cpp
 *
 *  Created on: May 16, 2014
 *      Author: KasiN1
 */

#ifndef NO_CARD

#include <stdio.h>
#include <string>
#include <sstream>
#include <string.h>
#include <iomanip>
#include "msr/msr.h"
#include "MsrCardTransaction.h"
#include <time.h>
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\string_utils.h"
//#include "utility/Translation.h"
//#include "UI/UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include <log/liblog.h>
#include "CardTags.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#ifdef _VRXEVO
#include <sec/libseccmd.h>
#endif
namespace card
{
// This fn is for debug purpose only
void PrintMsrTrackData(MSR_TrackData msrTrackData)
{
    DBGF_TRACE("Track 1 Data; Status %d Data %s", msrTrackData.t1.status, msrTrackData.t1.data);
    DBGF_TRACE("Track 2 Data; Status %d Data %s", msrTrackData.t2.status, msrTrackData.t2.data);
    DBGF_TRACE("Track 3 Data; Status %d Data %s", msrTrackData.t3.status, msrTrackData.t3.data);
}

// This fn is for debug purpose only
void PrintMsrDecodedData(MSR_DecodedData msrDecodedData)
{
    // Track1
    if(msrDecodedData.t1.valid)
    {
        DBGF_TRACE("Track 1 is valid ");
        DBGF_TRACE("PAN %s Name %s", msrDecodedData.t1.pan, msrDecodedData.t1.name);
        DBGF_TRACE("Exp Data %s Service Code %s Discretionary Data %s", msrDecodedData.t1.exp_date, msrDecodedData.t1.service_code, msrDecodedData.t1.disc_data);
    }
    else
    {
        DBGF_TRACE("Track 1 is invalid ");
    }

    // Track2
    if(msrDecodedData.t2.valid)
    {
        DBGF_TRACE("Track 2 is valid ");
        DBGF_TRACE("PAN %s ", msrDecodedData.t2.pan);
        DBGF_TRACE("Exp Data %s Service Code %s Discretionary Data %s", msrDecodedData.t2.exp_date, msrDecodedData.t2.service_code, msrDecodedData.t2.disc_data);
    }
    else
    {
        DBGF_TRACE("Track 2 is invalid ");
    }
}

MsrCardTransaction::MsrCardTransaction()
{
    m_CardContainer = new transaction::GenericDataContainer();
    m_PinParams = 0;
}

MsrCardTransaction::~MsrCardTransaction()
{
    if (m_CardContainer != NULL)
    {
        delete m_CardContainer;
        m_CardContainer = NULL;
    }
}

int MsrCardTransaction::InitSession()
{
    return CARD_SUCCESS;
}

int MsrCardTransaction::CloseSession()
{
    return CARD_SUCCESS;
}

int MsrCardTransaction::StartCardTransaction()
{
    int res = MSR_OK;

    MSR_TrackData msrTrackData = {0};
    MSR_DecodedData msrDecodedData = {0};
    if(MSR_DataAvailable() == 0)
    {
        ERROR_RETURN(CARD_BAD_DATA);
    }

    res = MSR_GetData(1, &msrTrackData, &msrDecodedData);
    if(res != MSR_OK)
    {
        ERROR_RETURN(CARD_BAD_DATA);
    }

    PrintMsrTrackData(msrTrackData); // for debug
    PrintMsrDecodedData(msrDecodedData); // for debug

    res = MSR_Deactivate();
    DBGF_TRACE("MSR MSR_Deactivate %d", res);

    if (msrTrackData.t2.status == MSR_STATUS_NOERR)
    {
        std::string track2Data;
        size_t trk2Len = strlen(msrTrackData.t2.data);

        track2Data.assign(&msrTrackData.t2.data[1], trk2Len - 3); // magic number 3 is derived to strip off start sentinel, end sentinel and LRC,

        m_CardContainer->SetDataString(TAG_CARD_TRACK2_DATA, track2Data);
        m_CardContainer->SetDataInt(TAG_CARD_TRACK2_LENGTH, track2Data.length());
    }

    if(msrDecodedData.t2.valid)
    {
		// Converting Ascii to BCD : Service Code
        std::string bcdData;
        std::ostringstream strm;
        strm << std::setw(4) << std::setfill('0') << std::right << msrDecodedData.t2.service_code;
		utility::bcd::string_to_bcd(strm.str(), bcdData, 2);
        m_CardContainer->SetDataString(TAG_CARD_SERVICE_CODE, bcdData);

        m_CardContainer->SetDataString(TAG_CARD_EXPIRY_DATE, msrDecodedData.t2.exp_date);
        m_CardContainer->SetDataString(TAG_CARD_PAN, msrDecodedData.t2.pan);
    }

    if(msrDecodedData.t1.valid)
    {
        m_CardContainer->SetDataString(TAG_CARD_CARDHOLDER_NAME,msrDecodedData.t1.name);
    }
    m_CardContainer->SetDataInt(TAG_CARD_ENTRY_MODE, MSR);
    return CARD_SUCCESS;
}

int MsrCardTransaction::GetOnlinePin()
{
#ifdef _VRXEVO
	com_verifone_seccmd::PINParams pinPara;
	std::string txnName;
	stringstream strm;
	long txnInfo, totalAmount, apiTimeout = 60000;
	int result;
	uint8_t errCode, cmdTimeout = 0x30;

    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    if(!(txnInfo & TXN_INFO_CVM_ONLINE_PIN))
    	return CARD_SUCCESS;

	if(m_PinParams == NULL)
		ERROR_RETURN(CARD_INTERNAL_ERROR);


	std::memset(&pinPara, 0x00, sizeof(pinPara));
	m_CardContainer->GetDataLong(TAG_TXN_TOTAL_AMT, totalAmount);
	m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);

	strm << m_PinParams->CurrencySymbol.c_str();
	strm << (totalAmount/100);
	strm << ".";
	strm << setfill('0') << setw(2) << (totalAmount%100);
	strcpy((char*)pinPara.AmountText, strm.str().c_str());

	strcpy((char*)pinPara.PINMessageText, (tr(UI_STR_PIN_ENTRY_HEADER)).c_str());
	if(m_PinParams->PinBypassEnabled)
	{
        strcpy((char*)pinPara.AddScreenText2, (tr(UI_STR_PIN_ENTER_FOR_SIGNATURE)).c_str());
	}

	pinPara.pPinTextHtmlPath = (u_char*)"I:4/WWW/VX675/EnterPin.html";//--HSHM--050917-- set html to EnterPin.html(u_char*)"EnterPinMF.html";
	strcpy((char*)pinPara.AddScreenText, txnName.c_str());

	pinPara.PinEntryType = m_PinParams->PinBypassEnabled ?  2 : 0 ;
	//TODO: Hard Coded for now, to avoid SEC issue with the variables.
	pinPara.MinPINLength = 4;
    pinPara.MaxPINLength = 8;

    //Magic numbers - Hard coded pin cancel
    pinPara.PinCancel = 0;

    //TODO: Need Bypass, Timeout & Cancel check. Same to be updated in dataContainer
    result = com_verifone_seccmd::Sec_EnterAndHoldPIN(m_PinParams->HostId,
    		&pinPara, m_PinParams->EHPFlags, &errCode, apiTimeout );

    if ((result == 0) && (errCode == RESP_CODE_SUCCESS))
    {
        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);
    }
    else if ((result == 0) && (errCode == RESP_CODE_PIN_BYPASS))
    {
        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_BYPASSED);
    }
    else if (errCode == RESP_CODE_TIMEOUT)
    {
        DBGF_TRACE("Sec_EnterAndHoldPIN result:%d ErrCode:%d", result, errCode);
        ERROR_RETURN (CARD_PIN_ENTRY_TIME_OUT);
    }
    else
    {
        DBGF_TRACE("Sec_EnterAndHoldPIN result:%d ErrCode:%d", result, errCode);
        ERROR_RETURN (CARD_PIN_ENTRY_CANCEL);
    }
#endif

	return CARD_SUCCESS;
}

int MsrCardTransaction::ContinueCardTransaction()
{
    int result;

    if ((result = GetOnlinePin()) != CARD_SUCCESS)
    {
        DBGF_TRACE("Online PIN Entry failed");
        ERROR_RETURN(result);
    }
    return CARD_SUCCESS;
}

int MsrCardTransaction::CompleteCardTransaction()
{
    return CARD_SUCCESS;
}

int MsrCardTransaction::ExcuteCardTransaction(int transactionId, unsigned char *inData, unsigned short inDataSize, unsigned char *outData, unsigned short & outDataSize)
{
    return CARD_SUCCESS;
}

int MsrCardTransaction::CheckCard()
{
    return CARD_SUCCESS;
}

} /* namespace Card */
#endif
