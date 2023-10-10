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

#include <emv/EMV_CT_Interface.h>
#include "PIN_Encryption.h"

#include "Framework\AppComponents\AppComponents.h"//HSHM--071117--
#include "Framework/AppComponents/Config/keys_config.h"


#include <log/liblog.h>
#include <stdio.h>
#include <string>
#include <tec/tec.h>
#include <sstream>
#include <iomanip>

#include "Framework\Presentation\Controllers\StatusVC.h"
#include "EMVCTCardTransaction.h"
#include "Framework/Core/Utilities/bcd_utils.h"
#include "Framework/Core/Utilities/string_utils.h"
//#include "PlatformSpecific/PlatformDependencyOwner.h"
//#include "Screens_ViewControllers/Generic/ButtonsVC.h"
//#include "Screens_ViewControllers/Views/BaseView.h"

#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework/Presentation/UI/direct.h"
#include "Framework/Core/Card/CardTags.h"
#include "Framework/AppComponents/Card/MerchantTags.h"
#include "Framework/Core/Utilities/util.h"
#include "Framework/Core/Shared/TransactionInfo.h"
#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"
//#include "Framework/Core/Shared/AppException.h"
//#include "Framework/Core/Shared/Amount.h"
#include "Framework/AppComponents/Acquirer/AcquirerTags.h"
#include <sec/libseccmd.h>
#include "tlv-lite/TagLenVal.hpp"
#include <tlv-lite/Pool.hpp>
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "PIN_Encryption.h"
#include "html/gui.h"
#include "Framework/Presentation/Controllers/ButtonsVC.h"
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
   // m_CardContainer = new transaction::GenericDataContainer();   //EID we should use the same flow container
    m_PinParams = 0;
}

MsrCardTransaction::~MsrCardTransaction()
{
	 CloseSession();
//    if (m_CardContainer != NULL)
//    {
//        delete m_CardContainer;
//        m_CardContainer = NULL;
//    }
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
#ifdef SEE_UX
//--210518-- incase of ux only wait for card removal for MSR
	generic::AlertYesNoViewController vc;
	//vc.setTitle(params.name);
	//vc.setHeader("");
	vc.setMessage("Please remove your card then press Enter");
	vc.execute();


	int inResult;
//		inGUIInputAction(DISPLAYMESSAGE, szStatusMessage, (char *)"Don't forget your card", NULL, 0);
	do{
		//sysBeepNormal(BEEPVOLUME);
		 inResult=cts_WaitCardRemoval2(1);
		if(inResult== CTS_OK)
			break;
		else{
			if(inResult== CTS_ERROR){
				LOGF_TRACE("----------cts_WaitCardRemoval2 Error %02X", inResult);
				break;
			}
		}
	}while(inResult==CTS_TIMEOUT);
//----------------------
#endif
    MSR_TrackData msrTrackData = {0};
    MSR_DecodedData msrDecodedData = {0};
    if(MSR_DataAvailable() == 0)
    {
        ERROR_RETURN(CARD_BAD_DATA);
    }

    //res = MSR_GetData(1, &msrTrackData, &msrDecodedData);
    res = MSR_GetData(30000, &msrTrackData, &msrDecodedData);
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

    int isCarrefour =0;
	m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
	if(isCarrefour == 1){
	if (msrTrackData.t1.status == MSR_STATUS_NOERR)
	{
		std::string track1Data;
		size_t trk1Len = strlen(msrTrackData.t1.data);

		track1Data.assign(&msrTrackData.t1.data[1], trk1Len - 3); // magic number 3 is derived to strip off start sentinel, end sentinel and LRC,

		m_CardContainer->SetDataString(TAG_CARD_TRACK1_DATA, track1Data);
		m_CardContainer->SetDataInt(TAG_CARD_TRACK1_LEGNTH, track1Data.length());
	}	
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
//#ifdef _VRXEVO
//	com_verifone_seccmd::PINParams pinPara;
//	std::string txnName;
//	stringstream strm;
//	long txnInfo, totalAmount, apiTimeout = 60000;
//	int result;
//	uint8_t errCode, cmdTimeout = 0x30;
//
//    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
//    if(!(txnInfo & TXN_INFO_CVM_ONLINE_PIN))
//    	return CARD_SUCCESS;
//
//	if(m_PinParams == NULL)
//		ERROR_RETURN(CARD_INTERNAL_ERROR);
//
//
//	std::memset(&pinPara, 0x00, sizeof(pinPara));
//	m_CardContainer->GetDataLong(TAG_TXN_TOTAL_AMT, totalAmount);
//	m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);
//
//	strm << m_PinParams->CurrencySymbol.c_str();
//	strm << (totalAmount/100);
//	strm << ".";
//	strm << setfill('0') << setw(2) << (totalAmount%100);
//	strcpy((char*)pinPara.AmountText, strm.str().c_str());
//
//	strcpy((char*)pinPara.PINMessageText, (tr(UI_STR_PIN_ENTRY_HEADER)).c_str());
//	if(m_PinParams->PinBypassEnabled)
//	{
//        strcpy((char*)pinPara.AddScreenText2, (tr(UI_STR_PIN_ENTER_FOR_SIGNATURE)).c_str());
//	}
//
//	pinPara.pPinTextHtmlPath = (u_char*)"I:4/WWW/VX675/EnterPin.html";//--HSHM--050917-- set html to EnterPin.html(u_char*)"EnterPinMF.html";
//	strcpy((char*)pinPara.AddScreenText, txnName.c_str());
//
//	pinPara.PinEntryType = m_PinParams->PinBypassEnabled ?  2 : 0 ;
//	//TODO: Hard Coded for now, to avoid SEC issue with the variables.
//	pinPara.MinPINLength = 4;
//    pinPara.MaxPINLength = 8;
//
//    //Magic numbers - Hard coded pin cancel
//    pinPara.PinCancel = 0;
//
//    //TODO: Need Bypass, Timeout & Cancel check. Same to be updated in dataContainer
//    result = com_verifone_seccmd::Sec_EnterAndHoldPIN(m_PinParams->HostId,
//    		&pinPara, m_PinParams->EHPFlags, &errCode, apiTimeout );
//
//    if ((result == 0) && (errCode == RESP_CODE_SUCCESS))
//    {
//        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);
//    }
//    else if ((result == 0) && (errCode == RESP_CODE_PIN_BYPASS))
//    {
//        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_BYPASSED);
//    }
//    else if (errCode == RESP_CODE_TIMEOUT)
//    {
//        DBGF_TRACE("Sec_EnterAndHoldPIN result:%d ErrCode:%d", result, errCode);
//        ERROR_RETURN (CARD_PIN_ENTRY_TIME_OUT);
//    }
//    else
//    {
//        DBGF_TRACE("Sec_EnterAndHoldPIN result:%d ErrCode:%d", result, errCode);
//        ERROR_RETURN (CARD_PIN_ENTRY_CANCEL);
//    }
//#endif
	common::Amount totalAmount;
	m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmount);

	long txnInfo = 0L;

//    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
//    txnInfo |= TXN_INFO_CVM_ONLINE_PIN;
//    m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);

	m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

	//EID comment , all magnetic should be online PIN
	if(!(txnInfo & TXN_INFO_CVM_ONLINE_PIN))//TODO should be set according to the service code
	{
		//ahmed
		txnInfo |= (TXN_INFO_CVM_SIGNATURE);
		m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
		return CARD_SUCCESS;
	}

	string strPinBlock;
    string strPAN;//="5413330089010442";
    m_CardContainer->GetDataString(TAG_CARD_PAN, strPAN);

    int isDCC=0;
	m_CardContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
	string KSN;
	string ENCRYPTION_STATE;
    int ucResult;
	std::string defaultTrx="0";

	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX,defaultTrx);
	if (defaultTrx == "2") {
		ucResult = encrypt_pin(vss_encrypt_master_session, strPAN, strPinBlock,
				(char *) totalAmount.GetFormattedValue(
						common::Amount::PREFIX_CURR_SYMBOL).c_str(), isDCC, KSN,
				ENCRYPTION_STATE);
	}
	else
		{
		ucResult = encrypt_pin(vss_encrypt_master_session, strPAN, strPinBlock,
				(char *) totalAmount.GetFormattedValue(
						common::Amount::PREFIX_CURR_SYMBOL).c_str(), isDCC, KSN,
				ENCRYPTION_STATE);
	}
    if(/*info*/ucResult == EMV_CT_PIN_INPUT_BYPASS)
       {
    	//TODO --HSHM-- may be we need to display Alert message
    	DBGF_TRACE("online PIN EMV_CT_PIN_INPUT_BYPASS");
        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_BYPASSED);
           return CARD_SUCCESS;
       }
   //    else if(info == EMV_CT_PIN_INPUT_USER_BKSPC_KEY) // Only for Verix kernel; Not for velocity
   //    {
   //        return CARD_BACKSPC_PRESSED;
   //    }
       else if (/*info*/ ucResult== EMV_CT_PIN_INPUT_TIMEOUT)
       {
    	   //TODO --HSHM-- may be we need to display error message
    	   DBGF_TRACE("online PIN EMV_CT_PIN_INPUT_TIMEOUT");
    	   m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_TIMEDOUT);
           ERROR_RETURN(CARD_PIN_ENTRY_TIME_OUT);
       }
       else if ( /*info*/ucResult == EMV_CT_PIN_INPUT_OTHER_ERR)
       {
    	   //TODO --HSHM-- may be we need to display error message
    	   DBGF_TRACE("online PIN EMV_CT_PIN_INPUT_OTHER_ERR");
		   m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_CANCELLED);
       	ERROR_RETURN(CARD_INVALID_PIN_LENGTH);
       }
       else if (/*info*/ucResult != EMV_CT_PIN_INPUT_OKAY)
       {
    	   //TODO --HSHM-- may be we need to display error message
    	   DBGF_TRACE("online PIN EMV_CT_PIN_INPUT_OTHER_ERR");
           ERROR_RETURN(CARD_PIN_ENTRY_CANCEL);
       }
	m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);
	m_CardContainer->SetDataString(TAG_CARD_ONLINE_PIN_BLOCK, strPinBlock);//--HSHM--071117--
	m_CardContainer->SetDataString(TAG_TXN_MPGS_KSN, KSN);
	m_CardContainer->SetDataString(TAG_TXN_MPGS_ENCRYPT_STATE, ENCRYPTION_STATE);
	DBGF_TRACE("online PIN success");
    return CARD_SUCCESS;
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

    int isCarrefour =0;
	m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
	if(isCarrefour != 1){
    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();//getAcquirer();
	if (acquirer == NULL) {
		m_CardContainer->SetDataInt(TAG_TXN_IS_DCC, 0);
	}else{

		int isDCC =0;
		m_CardContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
		if(isDCC == 1){
			common::Amount txnAmount,dccAmount;
			std::string resMessage ="",margin ="",exchRate="";
			m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmount);
			m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_DCC_AMT, dccAmount);

			m_CardContainer->GetDataString(TAG_TXN_DCC_RES_MESSAGE, resMessage);
			m_CardContainer->GetDataString(TAG_TXN_DCC_CONV_FEES, margin);
			m_CardContainer->GetDataString(TAG_TXN_DCC_EXCHANGE_RATE, exchRate);
			int result = -1;
			result = acquirer->SelectCurrency(txnAmount,dccAmount,resMessage,margin,exchRate);
			if(result == 1){
				m_CardContainer->GetDataString(TAG_TXN_DCC_CONV_FEES, margin);
			}else if(result == 2){
				m_CardContainer->SetDataInt(TAG_TXN_IS_DCC, 0);
			}else{
				DBGF_TRACE("Cancel DCC");
				ERROR_RETURN(result);
			}
		}
	}		
	}
	

    return CARD_SUCCESS;
}

int MsrCardTransaction::CompleteCardTransaction()
{
	//-- check if the host approved the transaction or completed offline
//--HSHM--190418 mag card should reflect the same host decision

	long txnInfo=0;
	 m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

	if((txnInfo & TXN_INFO_HOST_APPROVED)||
			(txnInfo & TXN_INFO_COMPLETED_OFFLINE))
	{
        return CARD_SUCCESS;
	}
	else
	{
		return CARD_DECLINED;
	}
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
