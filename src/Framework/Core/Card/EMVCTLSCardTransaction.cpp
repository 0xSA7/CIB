/*
 * EMVCTLSCardTransaction.cpp
 *
 *  Created on: Jul 4, 2014
 *      Author: kasin1
 */
#ifndef NO_CONTACTLESS

#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include <log/liblog.h>
#include <stdio.h>
#include <string>
#include <string.h>
#include <sstream>
#include <cstring>
#include <iomanip>
#include "EMVCTLSCardTransaction.h"
#include "Framework/Core/Utilities/bcd_utils.h"
#include "Framework/Core/Utilities/string_utils.h"
#include "Framework/Core/Utilities/util.h"
//#include "utility/Translation.h"
//#include "UI/direct.h"
//#include "UI/UIDefines.h"
#include "Framework/Core/Shared/TransactionInfo.h"
#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"
#include "Framework/Core/Shared/AppException.h"
#include "Framework/Core/Shared/Amount.h"
#include "PIN_Encryption.h"
#include <sec/libseccmd.h>
#include "Framework\AppComponents\AppComponents.h"//HSHM--071117--
#include "Framework/AppComponents/Config/keys_config.h"
#include <emv/EMV_CT_Interface.h>
#ifdef _VRXEVO

#include <svc.h>
#endif
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
// LBR: can't find sys/types.h for vos, so hardcode the define here

#include <iostream>
#include <sstream>

#include <fstream>

#ifndef FALSE
#define FALSE 0
#endif

namespace card
{
void dumpEMV_CTLS_debugData(transaction::GenericDataContainer & aCardContainer)
{
    /*
     * TAG_5F2A_TRANS_CURCY_CODE,TAG_9B00_TSI,TAG_4F_AID,TAG_8200_APPL_INTCHG_PROFILE,
		TAG_9500_TVR,TAG_9A_TRAN_DATE,TAG_9C00_TRAN_TYPE,
		TAG_9F02_AMT_AUTH_NUM,TAG_9F03_AMT_OTHER_NUM,TAG_9F09_TERM_VER_NUM,
		TAG_9F10_ISSUER_APP_DATA,TAG_9F1A_TERM_COUNTY_CODE,
		TAG_9F26_APPL_CRYPTOGRAM,TAG_9F27_CRYPT_INFO_DATA,
		TAG_9F33_TERM_CAP,TAG_9F34_CVM_RESULTS,TAG_9F35_TERM_TYPE,
		TAG_9F36_ATC,TAG_9F37_UNPRED_NUM,TAG_5F34_APPL_PAN_SEQNUM,TAG_5A_APPL_PAN
     */
std::string debugData[]={TAG_CARD_5F2A_TRANS_CURRENCY,
		TAG_CARD_9B_1ST_GEN_TSI,
		TAG_CARD_9B_2ND_GEN_TSI,
		TAG_CARD_82_AIP,
		TAG_CARD_95_1ST_GEN_TVR,
		TAG_CARD_95_2ND_GEN_TVR,
		TAG_CARD_9A_DATE,
		TAG_CARD_9C_TRANS_TYPE,
		TAG_CARD_9F02_TXN_AMOUNT,
		TAG_CARD_9F03_TXN_ADD_AMOUNT,
		TAG_CARD_9F09_VERSION_NUMBER,
		TAG_CARD_9F10_ISS_APPL_DATA,
		TAG_CARD_9F1A_TERM_COUNTRY_CODE,
		TAG_CARD_9F26_CRYPTOGRAM,
		TAG_CARD_9F27_CID,
		TAG_CARD_9F33_TERM_CAPABILITY,
		TAG_CARD_9F34_CVM_RES,
		TAG_CARD_9F35_TERM_TYPE,
		TAG_CARD_9F36_ATC,
		TAG_CARD_9F37_RANDOM_NUMBER,
		TAG_CARD_5F34_PAN_SEQ_NO,
		TAG_CARD_5A_PAN
};

	/////////////////////////////////////////////
		  {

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
			  std::string binarydata;
			  char asciidata[100];
			  char asciitag[10];
			  binarydata.clear();
			  memset(asciidata,0,sizeof(asciidata));
			  memset(asciitag,0,sizeof(asciitag));
			  if(aCardContainer.GetDataBinary(debugData[0], binarydata) == transaction::TAG_NOTFOUND)
			  {
				  return;
			  }

			  utility::hex2asc((unsigned char *)(asciitag),(unsigned char *)debugData[0].c_str(),2);

			  utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)binarydata.c_str(),binarydata.length());
			  jsNewISOLog1+=std::string("\"msg\":[")+std::string("{\"field\":\"")+std::string(asciitag)+std::string("\",\"value\":\"")+asciidata+std::string("\"}");

			  for(int i=1;i<sizeof(debugData)/sizeof(debugData[0]);i++)
			  {
				  binarydata.clear();
				  memset(asciidata,0,sizeof(asciidata));

				  memset(asciitag,0,sizeof(asciitag));
				  if(aCardContainer.GetDataBinary(debugData[i], binarydata) == transaction::TAG_NOTFOUND)
				  {

					 continue;
				  }

				  utility::hex2asc((unsigned char *)(asciitag),(unsigned char *)debugData[i].c_str(),2);
				  utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)binarydata.c_str(),binarydata.length());

				  jsNewISOLog1+=std::string(",{\"field\":\"")+asciitag+std::string("\",\"value\":\"")+asciidata+std::string("\"}");

			  }

				jsNewISOLog1+="]";

				ss.seekp(ss.tellp()-1);
				ss<<",{"<<jsNewISOLog1<<"}"<<"]";
				outfile<<ss.str();
		  //outfile<<"[{"<<jsNewISOLog1<<"}"<<"]";
		  outfile.flush();
		  outfile.close();
		  }
}

EMVCTLSCardTransaction::EMVCTLSCardTransaction()
{
    m_ReaderId = 0;
    m_IsInitialized = false;

    m_EmvStatus = EMV_ADK_OK;
    memset(&m_xEMVStartData, 0x00, sizeof(m_xEMVStartData));
    memset(&m_xSelectRes, 0x00, sizeof(m_xSelectRes));
    memset(&m_xEMVOnlineType, 0x00, sizeof(m_xEMVOnlineType));
    memset(&m_xTrxRec, 0x00, sizeof(m_xTrxRec));

   // m_CardContainer = new transaction::GenericDataContainer();//--HSHM--071117--
    m_CardContainer =NULL;//--HSHM--071117--
    m_PinParams = 0;
}

EMVCTLSCardTransaction::~EMVCTLSCardTransaction()
{
    CloseSession();
    //--HSHM--071117-- not owned by the card
//    if (m_CardContainer != NULL)
//    {
//        delete m_CardContainer;
//        m_CardContainer = NULL;
//    }
}

void EMVCTLSCardTransaction::waitForCardPresent()
{
    EMV_CTLS_LED(CONTACTLESS_LED_ALL, CONTACTLESS_LED_OFF);
    EMV_CTLS_LED_SetMode(CONTACTLESS_LED_MODE_EMV);

    unsigned char erg = EMV_CTLS_ApplyConfiguration(CTLS_APPLY_CFG_ALL);
    DBGF_TRACE("EMV_CTLS_ApplyConfiguration %x", erg);
    if(erg != EMV_ADK_OK)
    {
        DBGF_TRACE("VFI Reader Injection failed %d", erg);
        return;
    }

//    EMV_ADK_INFO eEMVInfo;
//    eEMVInfo = EMV_CTLS_SetupTransaction(&m_xEMVStartData,      // IN:  transaction data
//            &m_xSelectRes);       // OUT:
//    DBGF_TRACE("CTLS Start Transaction: (%#.2x)", eEMVInfo);

//    unsigned int counter = 0;
//    unsigned char ret = 0;
//    while (true)
//    {
//        DBGF_TRACE("EMV_CT_SmartDetect... %d", counter);
//        platform::PlatformDependencyOwner::getStub().sleep(100);
//        // test of transparent CTLS Activate
//        unsigned char pucCardInfo[4];
//        unsigned long pnInfoLength = 4;
//
//        ret = EMV_CTLS_SmartReset(0, pucCardInfo, &pnInfoLength);
//        if(ret == EMV_ADK_SMART_STATUS_OK)
//            break;
//
//        platform::PlatformDependencyOwner::getStub().sleep(100);
//        ++counter;
//    }

    return;
}

void EMVCTLSCardTransaction::demoPinParams()
{
    pinParams.PinBypassEnabled = true;
    pinParams.PinHtmlName.append((char*)"EnterOffPin.html");
    pinParams.HostId = 1;
    pinParams.EHPFlags = 0;
//    cMgr->get(config::CONFIG_TERMINAL_CURRENCY_SIGN, pinParams.CurrencySymbol);
//    cMgr->get(config::CONFIG_TERMINAL_MIN_PIN_SIZE, pinParams.MinPINLength);
//    cMgr->get(config::CONFIG_TERMINAL_MAX_PIN_SIZE, pinParams.MaxPINLength);
//    cMgr->get(config::CONFIG_TERMINAL_PIN_ENTRY_TIMEOUT, pinParams.PinEntryTimeout);
    pinParams.CurrencySymbol = "$";
    pinParams.MinPINLength = 4;
    pinParams.MaxPINLength = 6;
    pinParams.PinEntryTimeout = 60;

    this->SetCardPinParams(&pinParams);
}

int EMVCTLSCardTransaction::InitSession()
{
    DBGF_TRACE("CTLS initSession called");

    memset(&m_xEMVStartData, 0x00, sizeof(m_xEMVStartData));
    memset(&m_xSelectRes, 0x00, sizeof(m_xSelectRes));

    int result = SetupTransaction();
    if (result == CARD_SUCCESS)
    {
        m_IsInitialized = true;
        // LED Mode switch is happening at PresentCardView::show
    }

    return result;
}

int EMVCTLSCardTransaction::CloseSession()
{
    DBGF_TRACE("EMVCTLSCardTransaction::Close session is called");
    if(m_IsInitialized)
    {
        int ledRet = EMV_CTLS_LED_SetMode(CONTACTLESS_LED_MODE_OFF);
        DBGF_TRACE("EMV_CTLS_LED_SetMode CONTACTLESS_LED_MODE_OFF [%d]", ledRet);
        EMV_CTLS_Break();    // call break of ctls polling
        EMV_CTLS_SmartPowerOff(0);
    }
    m_IsInitialized = false;
    return CARD_SUCCESS;
}

int EMVCTLSCardTransaction::StartCardTransaction()
{
    EMV_ADK_INFO info;
    int cardResult = CARD_UNKNOWN;
    long txnInfo = 0;

    DBGF_TRACE("CTLS StartCardTransaction called");

    // #EMV_ADK_ARQC, #EMV_ADK_TC, #EMV_ADK_AAC, #EMV_ADK_INTERNAL, #EMV_ADK_PARAM, #EMV_ADK_CTLS_RETAP_SAME, #EMV_ADK_TXN_CTLS_EMV_USE_OTHER_CARD,
    // #EMV_ADK_ABORT, #EMV_ADK_TXN_CTLS_MOBILE, #EMV_ADK_FALLBACK, #EMV_ADK_TXN_CTLS_L1_ERR, #EMV_ADK_CTLS_DOMESTIC_ONLY_NOT_READABLE, #EMV_ADK_2_CTLS_CARDS,
    // #EMV_ADK_CTLS_DOMESTIC_APP, #EMV_ADK_TXN_CTLS_EMPTY_LIST
    info = EMV_CTLS_ContinueOffline(&m_xTrxRec.xEMVTransRes);

    DBGF_TRACE("info %x", info);
    switch (info)
    {
        /**
         * Successful scenario
         * #EMV_ADK_ARQC, #EMV_ADK_TC, #EMV_ADK_AAC,
         */
        case EMV_ADK_OK: // Ok is added for refund transaction.
        case EMV_ADK_ARQC:
            DBGF_TRACE("1st GEN Result %d", info);
            m_EmvStatus = info;
            cardResult = CARD_SUCCESS;
            break;

        case EMV_ADK_TC:
            DBGF_TRACE("EMV_ADK_TC...");
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
            txnInfo |= (TXN_INFO_CARD_APPROVED_Y1 | TXN_INFO_COMPLETED_OFFLINE | TXN_INFO_ADVICE);
            m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
            m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
            cardResult = CARD_SUCCESS;
            m_EmvStatus = info;
            break;

        case EMV_ADK_AAC:
            DBGF_TRACE("EMV_ADK_AAC...");
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
            txnInfo |= (TXN_INFO_CARD_DECLINED_Z1 | TXN_INFO_COMPLETED_OFFLINE);
            m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
            m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

            DBGF_TRACE("1st GEN Result %d", info);
            m_EmvStatus = info;
            cardResult = CARD_DECLINED;
            break;

        /**
         * Erroneous scenario
         * EMV_ADK_FALLBACK EMV_ADK_TXN_CTLS_L1_ERR
         */
        case EMV_ADK_FALLBACK_CHIP_ONLY://added to fallback TODO need to enable chip only
		{
			DBGF_TRACE("fallback scenario");
			cardResult = CARD_CTLS_CHIP_ONLY_FALLBACK; //TODO [kasi]: change to success and handle this scenario at continueTxnOffline fn
			break;
		}

        case EMV_ADK_FALLBACK:
        case EMV_ADK_TXN_CTLS_EMPTY_LIST:
        case EMV_ADK_TXN_CTLS_EMV_USE_OTHER_CARD:
        {
            DBGF_TRACE("fallback scenario");
            cardResult = CARD_CTLS_MSR_FALLBACK; //TODO [kasi]: change to success and handle this scenario at continueTxnOffline fn
            break;
        }

        case EMV_ADK_NO_CARD:
        case EMV_ADK_CTLS_RETAP_SAME:
        case EMV_ADK_TXN_CTLS_L1_ERR:
         {
            DBGF_TRACE("Retap...");
            cardResult = CARD_CTLS_RETAP;
            break;
         }
        case EMV_ADK_TXN_CTLS_MOBILE:
		 {
			DBGF_TRACE("Retap... Mobile");
			cardResult = CARD_CTLS_RETAP_SEEPHONE;
			break;
		 }
        default:
            m_EmvStatus = info;
            DBGF_TRACE("EMV_CTLS_ContinueOffline ret %x", info);
            ERROR_RETURN(CARD_INTERNAL_ERROR);
    }

    LogTrxResults(&m_xTrxRec.xEMVTransRes);
    UpdateEmvData(m_xTrxRec.xEMVTransRes, First_Gen_AC);




    if (cardResult == CARD_SUCCESS)
    {
        SelectAccount(m_xTrxRec.xEMVTransRes);
        cardResult = UpdateCardData(m_xTrxRec.xEMVTransRes);
    }
    DBGF_TRACE("EMV_CTLS_ContinueOffline ret %x", info);

    m_CardContainer->SetDataInt(TAG_CARD_ENTRY_MODE, CTLS);
    int isCarrefour =0;
	m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
	if(isCarrefour == 1){
 unsigned long requestedTags=TAG_9F07_APP_USAGE_CONTROL;
    unsigned char tlvBuffer[100];
       memset(tlvBuffer,0,sizeof(tlvBuffer));
       unsigned short len=0;
       EMV_ADK_INFO  infOut = EMV_CTLS_fetchTxnTags(EMV_ADK_FETCHTAGS_NO_EMPTY,&requestedTags,1,tlvBuffer,sizeof(tlvBuffer),&len);
       if(infOut ==EMV_ADK_OK){

       	DBGF_TRACE("CarrefourLog Found 9F07");
       	m_CardContainer->SetDataBinary(TAG_CARD_9F07_AUC, sizeof(tlvBuffer),
                   (const char *) &tlvBuffer);
       }else{
       	DBGF_TRACE("CarrefourLog Coudn't Find  9F07");
       }


       requestedTags=TAG_50_APP_LABEL;

	   memset(tlvBuffer,' ',sizeof(tlvBuffer));
	len=0;
	  infOut = EMV_CTLS_fetchTxnTags(EMV_ADK_FETCHTAGS_NO_EMPTY,&requestedTags,1,tlvBuffer,sizeof(tlvBuffer),&len);
	  if(infOut ==EMV_ADK_OK){

		DBGF_TRACE("CarrefourLog Found 50");
		m_CardContainer->SetDataBinary(TAG_CARD_50, sizeof(tlvBuffer),
				  (const char *) &tlvBuffer);
	  }else{
		DBGF_TRACE("CarrefourLog Coudn't Find  50");
	  }
	}
    return cardResult;
//    return CARD_SUCCESS;
}

int EMVCTLSCardTransaction::ContinueCardTransaction()
{
    DBGF_TRACE("%s...", __FUNCTION__);
    DBGF_TRACE("CTLS ContinueCardTransaction called");
    int ledRet = EMV_CTLS_LED_SetMode(CONTACTLESS_LED_MODE_OFF);
    DBGF_TRACE("EMV_CTLS_LED_SetMode CONTACTLESS_LED_MODE_OFF [%d]", ledRet);

    UpdateAdditionalTags();

    long txnInfo = 0;
    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    if (txnInfo & TXN_INFO_COMPLETED_OFFLINE)
    {
        DBGF_TRACE("Card decision is taken already; Not necessary to do process online %d", txnInfo);
        return CARD_SUCCESS;
    }

    int cardResult = GetOnlinePin();
    if (cardResult != CARD_SUCCESS)
    {
        ERROR_RETURN(cardResult);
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

int EMVCTLSCardTransaction::CompleteCardTransaction()
{
    if (m_EmvStatus != EMV_ADK_ARQC)
    {
        DBGF_TRACE("Does not deserve 2nd GEN AC");
      //  ERROR_RETURN(CARD_SUCCESS);
        return ((m_EmvStatus==EMV_ADK_TC))?CARD_SUCCESS:CARD_DECLINED;
    }

    EMV_ADK_INFO info;
    memset(&m_xTrxRec, 0x00, sizeof(m_xTrxRec));
    DBGF_TRACE("CTLS CompleteCardTransaction called");
    UpdateHostResponse();

    info = EMV_CTLS_ContinueOnline(&m_xEMVOnlineType, &m_xTrxRec.xEMVTransRes);
    DBGF_TRACE("EMV_CTLS_ContinueOnline %x", info);



    UpdateEmvData(m_xTrxRec.xEMVTransRes, Second_Gen_AC);
    dumpEMV_CTLS_debugData(*m_CardContainer);
    return ((info==EMV_ADK_OK)||(info==EMV_ADK_TC))?CARD_SUCCESS:CARD_DECLINED;
}

int EMVCTLSCardTransaction::ExcuteCardTransaction(int transactionId, unsigned char *inData, unsigned short inDataSize,
        unsigned char *outData, unsigned short & outDataSize)
{
    return CARD_SUCCESS;
}

int EMVCTLSCardTransaction::CheckCard()
{
    return CARD_SUCCESS;
}

// This is for logging purchase; It will be deleted at the final stage
void EMVCTLSCardTransaction::LogTrxResults(EMV_CTLS_TRANSRES_TYPE* pxTransRes)
{
    int i;
    char buf[256];
    DBGF_TRACE("\n=== Transaction Results ===");
    if (pxTransRes->T_DF61_Info_Received_Data[0] & TRX_CTLS_9F27_CRYPTINFO)
    {
        DBGF_TRACE("CID %02X", pxTransRes->T_9F27_CryptInfo);
    }


    if(pxTransRes->T_DF61_Info_Received_Data[3] & TRX_CTLS_APPNAME)
        DBGF_TRACE("Application label: %s",pxTransRes->AppName);

    if(pxTransRes->T_DF61_Info_Received_Data[3] & TRX_CTLS_9F06_AID)
    {
        for(i=0; i<pxTransRes->T_9F06_AID.aidlen && i < sizeof(pxTransRes->T_9F06_AID.AID); i++)
            sprintf(&buf[2*i],"%02X",pxTransRes->T_9F06_AID.AID[i]);
        DBGF_TRACE("AID: %s",buf);
    }

    if(pxTransRes->T_DF61_Info_Received_Data[0] & TRX_CTLS_5A_PAN)
    {
        for(i=0; i<sizeof(pxTransRes->T_5A_PAN); i++)
            sprintf(&buf[2*i],"%02X",pxTransRes->T_5A_PAN[i]);
        DBGF_TRACE("PAN: %s",buf);
    }

    if(pxTransRes->T_DF61_Info_Received_Data[0] & TRX_CTLS_STATUSINFO)
    {
        DBGF_TRACE("StatusInfo: 0x%08x",pxTransRes->StatusInfo);
    }

    if(pxTransRes->T_DF61_Info_Received_Data[1] & TRX_CTLS_95_TVR)
    {
        for(i=0; i<sizeof(pxTransRes->T_95_TVR); i++)
            sprintf(&buf[2*i],"%02X",pxTransRes->T_95_TVR[i]);
        DBGF_TRACE("TVR : %s",buf);
    }

    if(pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_DF8104_MC_BALANCE)
    {
        for(i=0; i<sizeof(pxTransRes->T_DF8104_CL_MC_BALANCE); i++)
            sprintf(&buf[2*i],"%02X",pxTransRes->T_DF8104_CL_MC_BALANCE[i]);
        DBGF_TRACE("MasterCard PayPass3 balance before GENAC DF8104: %s",buf);
    }

    if(pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_DF8105_MC_BALANCE)
    {
        for(i=0; i<sizeof(pxTransRes->T_DF8105_CL_MC_BALANCE); i++)
            sprintf(&buf[2*i],"%02X",pxTransRes->T_DF8105_CL_MC_BALANCE[i]);
        DBGF_TRACE("MasterCard PayPass3 balance after GENAC DF8105: %s",buf);
    }

    if(pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_9F5D_VISA_AOSA)
    {
        for(i=0; i<sizeof(pxTransRes->T_9F5D_CL_VISA_AOSA); i++)
            sprintf(&buf[2*i],"%02X",pxTransRes->T_9F5D_CL_VISA_AOSA[i]);
        DBGF_TRACE("Visa Available Offline Spending Amount AOSA 9F5D: %s",buf);
    }

    if(pxTransRes->T_DF61_Info_Received_Data[7] & TRX_CTLS_9F02_AMOUNT)
    {
        for(i=0; i<sizeof(pxTransRes->T_9F02_TXNAmount); i++)
            sprintf(&buf[2*i],"%02X",pxTransRes->T_9F02_TXNAmount[i]);
        DBGF_TRACE("Transaction amount 9F02: %s",buf);
    }

    // ctls mode
    if (pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_CTLS_MODES)
    {
        DBGF_TRACE("CTLS Mode %u", pxTransRes->CL_Mode);
    }

    // 9f66 - Visa TTQ
    if (pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_9F66_TTQ)
    {
        DBGF_TRACE("TTQ");
        utility::util::printHexLog(pxTransRes->T_9F66_CL_TTQ, sizeof(pxTransRes->T_9F66_CL_TTQ));
    }

    // 9f6C - Visa CTQ
    if (pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_9F6C_VISA_CTQ)
    {
        DBGF_TRACE("CTQ");
        utility::util::printHexLog(pxTransRes->T_9F6C_CL_VISA_CTQ, sizeof(pxTransRes->T_9F6C_CL_VISA_CTQ));
    }

    // 9f5d - Visa Available offline spending amount
    if (pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_9F5D_VISA_AOSA)
    {
        DBGF_TRACE("VISA AOSA");
        utility::util::printHexLog(pxTransRes->T_9F5D_CL_VISA_AOSA, sizeof(pxTransRes->T_9F5D_CL_VISA_AOSA));
    }

    // DF8104 - MC_BALANCE before GenAC
    if (pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_DF8104_MC_BALANCE)
    {
        DBGF_TRACE("MC Balance before GEN AC");
        utility::util::printHexLog(pxTransRes->T_DF8104_CL_MC_BALANCE, sizeof(pxTransRes->T_DF8104_CL_MC_BALANCE));
    }

    // DF8105 - MC_BALANCE after GenAC
    if (pxTransRes->T_DF61_Info_Received_Data[6] & TRX_CTLS_DF8105_MC_BALANCE)
    {
        DBGF_TRACE("MC Balance after GEN AC");
        utility::util::printHexLog(pxTransRes->T_DF8105_CL_MC_BALANCE, sizeof(pxTransRes->T_DF8105_CL_MC_BALANCE));
    }

    DBGF_TRACE("=== Transaction Results end ===\n");

    // test for fetch txn tags
    {
        unsigned long reqTags[] =
        { 0x95, 0x6f, 0xff8106, 0xFFFF, 0xE300, 0xff8105, 0x5A, 0x9F39, 0x5F24, 0x9F6B };
        unsigned short cntTags = sizeof(reqTags) / sizeof(reqTags[0]);
        unsigned char buf[1024];
        unsigned short datLen;
        unsigned char ret;
        ret = EMV_CTLS_fetchTxnTags(0, reqTags, cntTags, buf, sizeof(buf), &datLen);
        if (ret == EMV_ADK_OK)
        {
            utility::util::printHexLog(buf, datLen);
        }
        else
        {
            DBGF_TRACE("Error on fetch tags: %02X\n", ret);
        }
    }

}

void EMVCTLSCardTransaction::UpdateAdditionalTags()
{
//    std::string schemeAddTag;
//    if(m_CardContainer->GetDataBinary(TAG_CARD_SCHEME_ADD_TAG, schemeAddTag) != transaction::TAG_FOUND)
//    {
//        return;
//    }
//
//    // Add "8F" tag for debug report
//    schemeAddTag.append("\x8F");
//
//    std::string tagTemp;
//    int tagCount = 0;
//    size_t i = 0;
//    unsigned long * addTagList = new unsigned long [schemeAddTag.length()];
//    if(addTagList == 0)
//    {
//        return;
//    }
//
//    DBGF_TRACE("CTLS UpdateAdditionalTags called");
//    for (; i < schemeAddTag.length(); i++)
//    {
//        unsigned char c = (unsigned char )schemeAddTag[i];
//        tagTemp.append((const char *)&c, 1);
//        if ((c & 0x1F) != 0x1F)
//        {
//            uint64_t tag;
//            utility::bcd::hex_to_int(tagTemp, tag);
//            addTagList[tagCount] = (unsigned long)tag;
//            DBGF_TRACE("Add Tag [%u]", (unsigned long)tag);
//
//            tagTemp.clear();
//            tagCount += 1;
//        }
//    }
//
//    unsigned char buf[1024] = {0};
//    unsigned short datLen = 0;
//    unsigned char ret = EMV_CTLS_fetchTxnTags(0, addTagList, tagCount, buf, sizeof(buf), &datLen);
//    if (ret != EMV_ADK_OK)
//    {
//        DBGF_TRACE("Error on fetch tags: %02X\n", ret);
//        delete[] addTagList;
//        return;
//    }
//
//    utility::util::printHexLog(buf, datLen);
//
//    // Need to parse and update tags
//    std::string tlv;
//    tagTemp.clear();
//    for (i = 0; (buf[i] != 0x00) && (i < datLen); )
//    {
//        unsigned char c = (unsigned char )buf[i++];
//        tagTemp.append((const char *)&c, 1);
//        if ((c & 0x1F) != 0x1F)
//        {
//            if (buf[i] > 0)
//            {
//                tlv.append(tagTemp);
//                tlv.append((const char *)&buf[i], 1);
//                tlv.append((const char *)&buf[i+1], buf[i]);
//                utility::util::printHexLog(&buf[i+1], buf[i]);
//
//                m_CardContainer->SetDataBinary(tagTemp, buf[i], (const char *)&buf[i+1]);
//            }
//
//            utility::util::printHexLog((unsigned char *)tagTemp.c_str(), tagTemp.length());
//
//            i += (1 + buf[i]);
//            tagTemp.clear();
//        }
//    }
//
//    if (tlv.length())
//    {
//        utility::util::printHexLog((unsigned char *)tlv.c_str(), tlv.length());
//        m_CardContainer->SetDataBinary(TAG_CARD_SCHEME_ADD_TLV, tlv.length(), (const char *)tlv.c_str());
//    }
//
//    delete[] addTagList;
//    return;
}

void EMVCTLSCardTransaction::UpdateHostResponse()
{

    std::string hostResponseCode;
    DBGF_TRACE("Updating the host response");

    if (m_CardContainer->GetDataBinary(TAG_CARD_8A_RESP_CODE, hostResponseCode) == transaction::TAG_FOUND)
    {
        m_xEMVOnlineType.OnlineResult = 1;
        memcpy(m_xEMVOnlineType.AuthResp, hostResponseCode.c_str(), 2);
        m_xEMVOnlineType.Info_Included_Data[0] |= (INPUT_CTLS_ONL_ONLINE_RESP | INPUT_CTLS_ONL_AUTH_RESP);
    }
    else
    {
        m_xEMVOnlineType.OnlineResult = 0;
        m_xEMVOnlineType.Info_Included_Data[0] |= INPUT_CTLS_ONL_ONLINE_RESP;
    }
}

void EMVCTLSCardTransaction::UpdateTxnType()
{
    int txnType = common::UNDEFINED;
    m_CardContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
    switch (txnType)
    {
        case common::REFUND:
        case common::MPGS_REFUND:

            m_xEMVStartData.TransType = EMV_ADK_TRAN_TYPE_REFUND;
            m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_TTYPE;  //raise the flag
            break;

        case common::PURCHASE:
        default:
            m_xEMVStartData.TransType = EMV_ADK_TRAN_TYPE_GOODS_SERVICE;
            m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_TTYPE;  //raise the flag
            break;
    }
}

int EMVCTLSCardTransaction::SetupTransaction()
{
    time_t t = time(0);
    struct tm *dateTime = ::localtime(&t);
    m_CardContainer->SetDateTime(TAG_TXN_DATE_TIME, *dateTime);

    EMV_ADK_INFO erg;

    DBGF_TRACE("Setup transaction");
    memset(&m_xEMVStartData, 0, sizeof(EMV_CTLS_START_TYPE));
    memset(&m_xSelectRes, 0, sizeof(EMV_CTLS_STARTRES_TYPE));


    // prepare the EMV CTLS transaction
    // You should add all the EMV Selection parameters
    // For each parameter, please raise the flag that valid data is in the field. If not raised, a default value will be used instead.

    /* Byte 1 */
    // #define  INPUT_CTLS_SEL_AMOUNT              0x01  ///< B1b1: @c txn amount
    // #define  INPUT_CTLS_SEL_AMOUNT_CURRENCY     0x02  ///< B1b2: @c currency of txn
    // #define  INPUT_CTLS_SEL_CUREXPONENT         0x04  ///< B1b3: @c currency exponent of txn
    // #define  INPUT_CTLS_SEL_DATE                0x08  ///< B1b4: @c date of txn
    // #define  INPUT_CTLS_SEL_TIME                0x10  ///< B1b5: @c time of txn
    // #define  INPUT_CTLS_SEL_TTYPE               0x20  ///< B1b6: @c transaction type of txn
    // #define  INPUT_CTLS_SEL_EXCLUDE AID         0x40  ///< B1b7: @c AIDs to exclude for this transaction
    // #define  INPUT_CTLS_SEL_FORCE_ONLINE        0x80  ///< B1b8: @c force it online (suspicious, EMVCo)
    /* Byte 2 */
    // #define  INPUT_CTLS_SEL_ONLINE_SWITCH       0x01  ///< B2b1: @c force it online (domestic need)
    // #define  INPUT_CTLS_SEL_TXN_COUNTER         0x02  ///< B2b2: @c transaction counter
    // #define  INPUT_CTLS_SEL_CB_AMOUNT           0x04  ///< B2b3: @c cashback amount
    // #define  INPUT_CTLS_SEL_ACCOUNT_TYPE        0x08  ///< B2b4: @c account type
    // #define  INPUT_CTLS_SEL_TXN_OPTIONS         0x10  ///< B2b5: @c transaction options
    // #define  INPUT_CTLS_SEL_POLL_TIMEOUT        0x20  ///< B2b6: @c server poll timeout

    // transaction type
    UpdateTxnType();
    DBGF_TRACE("Transaction Type: (%#.2x)", m_xEMVStartData.TransType);

    // set amount
    stringstream strm;
    common::Amount autheriseAmt;
    std::string bcdAmt;
    m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, autheriseAmt);
    strm << setfill('0') << setw(12) << autheriseAmt.GetValue();
    DBGF_TRACE("TTL Amount %s", autheriseAmt.GetValue().c_str());
    utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);
    memcpy((unsigned char*)m_xEMVStartData.TXN_Data.Amount, bcdAmt.c_str(), 6);  // amount
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_AMOUNT;  //raise the flag

    // Calculating Other Amount
    common::Amount otherAmt;
    strm.str(string());
    bcdAmt.clear();
    m_CardContainer->GetDataAmount(TAG_TXN_CASHBACK_AMT, otherAmt);
    strm << setfill('0') << setw(12) << otherAmt.GetValue();
    DBGF_TRACE("CB Amount %s", otherAmt.GetValue().c_str());
    utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);
    //280919
//    memcpy((unsigned char*) m_xEMVStartData.TXN_Data.Cashback_Amount, bcdAmt.c_str(), 6);  // cashback amount
//    m_xEMVStartData.Info_Included_Data[1] |= INPUT_CTLS_SEL_CB_AMOUNT;  //raise the flag
//
//    m_xEMVStartData.TXN_Data.Online_Switch = FALSE;
//    m_xEMVStartData.Info_Included_Data[0] |=  0;
//    m_xEMVStartData.Info_Included_Data[1] |=  INPUT_CTLS_SEL_ONLINE_SWITCH; //raise the flags

    m_xEMVStartData.TxnOptions[0] |= CLTRXOP_PP_TORNTXN_RESET;
    //m_xEMVStartData.TxnOptions[1] |= CLTRXOP_CANDLIST_CALLBACK;
    //m_xEMVStartData.TxnOptions[1] |= CLTRXOP_RND_CALLBACK;
    m_xEMVStartData.TxnOptions[1] |= CLTRXOP_NO_BUL12;
//    m_xEMVStartData.TxnOptions[1] |= CLTRXOP_SPURIOUS_CARD_DETECT; //280919

    //m_xEMVStartData.TxnOptions[1] |= CLTRXOP_MULTIPLE_MATCH_AID;
    //m_xEMVStartData.TxnOptions[1] |= CLTRXOP_APPSELECTED_CALLBACK;
    m_xEMVStartData.Info_Included_Data[1] |=  INPUT_CTLS_SEL_TXN_OPTIONS; //raise the flag

    // temporary try to hardcode the date
//    memcpy(m_xEMVStartData.TXN_Data.Date, "\x14\x01\x01", 3);
//    memcpy(m_xEMVStartData.TXN_Data.Time, "\x12\x00\x00", 3);
//    m_xEMVStartData.Info_Included_Data[0] |=  INPUT_CTLS_SEL_DATE | INPUT_CTLS_SEL_TIME; //raise the flag
    //fixed date and time for testing (you should fetch from OS or synchronize with host in real life)
    struct tm txndateTime = {0};
    unsigned long date = 0L;
    std::string bcdData;

    int isCarrefour =0;
	m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
	if(isCarrefour == 1){
		 std::string sDate ="", sTime="";
    m_CardContainer->GetDataString(TAG_TXN_DATE, sDate);
      m_CardContainer->GetDataString(TAG_TXN_TIME, sTime);


  // m_CardContainer->GetDateTime(TAG_TXN_DATE_TIME, txndateTime);
    //date = (txndateTime.tm_year % 100) * 10000 + (txndateTime.tm_mon + 1) * 100 + txndateTime.tm_mday;
    //utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);
	utility::bcd::string_to_bcd(sDate, bcdData, 3);
    memcpy(m_xEMVStartData.TXN_Data.Date, bcdData.c_str(), 3);
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_DATE;  //raise the flag

    bcdData.clear();
    //date = (txndateTime.tm_hour % 100) * 10000 + (txndateTime.tm_min + 1) * 100 + txndateTime.tm_sec;
    //utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);

    utility::bcd::string_to_bcd(sTime, bcdData, 3);
    memcpy(m_xEMVStartData.TXN_Data.Time, bcdData.c_str(), 3);
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_TIME;  //raise the flag

	}else{
	m_CardContainer->GetDateTime(TAG_TXN_DATE_TIME, txndateTime);
    date = (txndateTime.tm_year % 100) * 10000 + (txndateTime.tm_mon + 1) * 100 + txndateTime.tm_mday;
    utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);
    memcpy(m_xEMVStartData.TXN_Data.Date, bcdData.c_str(), 3);
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_DATE;  //raise the flag

    bcdData.clear();
    date = (txndateTime.tm_hour % 100) * 10000 + (txndateTime.tm_min + 1) * 100 + txndateTime.tm_sec;
    utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);
    memcpy(m_xEMVStartData.TXN_Data.Time, bcdData.c_str(), 3);
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_TIME;  //raise the flag
	}
    

    // test: exclude AIDs
    //exclude
//    memcpy(m_xEMVStartData.SEL_Data.ExcludeEmvAIDs[0].AID, "\xA1\x00\x00\x00\x03\x10\x10", 7);
//    m_xEMVStartData.SEL_Data.ExcludeEmvAIDs[0].aidlen = 7;
//    m_xEMVStartData.Info_Included_Data[0] |=  INPUT_CTLS_SEL_EXCLUDE_AID; //raise the flag

    // server polling
    //m_xEMVStartData.ServerPollTimeout = 10;
    m_xEMVStartData.ServerPollTimeout = 0;
    m_xEMVStartData.Info_Included_Data[1] |= INPUT_CTLS_SEL_POLL_TIMEOUT;

    // enable PASSThrough, return always
    //m_xEMVStartData.passthroughCardTypes = CLTRX_PASSTHROUGH_ALL;
    m_xEMVStartData.passthroughCardTypes = CLTRX_PASSTHROUGH_OFF;
    m_xEMVStartData.Info_Included_Data[1] |= INPUT_CTLS_SEL_PASSTHROUGH;

    /*
     * 124 CAD Canadian Dollars
     * 840 USD US Dollars
     * 826 GBP British Pounds
     * 978 EUR Euro
     * 36 AUD Australian Dollars
     * 756 CHF Swiss Francs
     * 392 JPY Japanese Yen
     */
    std::string hexValue = "348";// code for $(USD)
    if (m_CardContainer->GetDataBinary(TAG_CARD_5F2A_TRANS_CURRENCY, hexValue) == transaction::TAG_FOUND)
    {
        memcpy(m_xEMVStartData.TXN_Data.CurrencyTrans, (unsigned char *)hexValue.c_str(), hexValue.length());
        m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_AMOUNT_CURRENCY;
    }

    int currencyExpo = 2;
    if (m_CardContainer->GetDataInt(TAG_CARD_5F36_TXN_CURRENCY_EXPO, currencyExpo) == transaction::TAG_FOUND)
    {
        m_xEMVStartData.TXN_Data.ExpTrans = currencyExpo;
        m_xEMVStartData.Info_Included_Data[0] |= INPUT_CTLS_SEL_CUREXPONENT;    //raise the flag
    }
//HSHM need to change terminal data currency code and exponent to the values from configuration (mainly for multi-applications with multi currencies)
    EMV_CTLS_TERMDATA_TYPE 	pxTermData;
    erg = EMV_CTLS_GetTermData	(&pxTermData	)	;
    DBGF_TRACE("EMV_CTLS_GetTermData %x", erg);
     if(erg != EMV_ADK_OK)
     {
         DBGF_TRACE("Failed to get CTLS terminal data %d", erg);
         return CARD_INTERNAL_ERROR;
     }
    memcpy( pxTermData.CurrencyTrans, (unsigned char *)hexValue.c_str(), hexValue.length());
    pxTermData.ExpTrans = currencyExpo;

    //need to set terminal data
    erg = EMV_CTLS_SetTermData	(&pxTermData	)	;
    DBGF_TRACE("EMV_CTLS_SetTermData %x", erg);
     if(erg != EMV_ADK_OK)
     {
         DBGF_TRACE("Failed to set CTLS terminal data %d", erg);
         return CARD_INTERNAL_ERROR;
     }
    //

     //aelshal to change CTLS LIMIT per Paramaeter

	EMV_ADK_READAPPLI_TYPE eReadAppliType = EMV_ADK_READ_FIRST;
	EMV_CTLS_APPLI_KERNEL_TYPE pxAID;
	EMV_CTLS_APPLIDATA_SCHEME_SPECIFIC_TYPE pxAppliData ;
	DBGF_TRACE("EMV_CTLS_GetAppliDataSchemeSpecific Start");

	std::string ctlsCVMLimit ="", ctlsLimit ="";
	stringstream ctlsStrm;
	bool getSuccess = false;
	getSuccess = AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CTLSCVM,ctlsCVMLimit);
	if(!getSuccess){
		ctlsCVMLimit = "30000";
	}
	ctlsStrm << setfill('0') << setw(12) << std::right << ctlsCVMLimit;
	ctlsCVMLimit = ctlsStrm.str();


	getSuccess = false;
	getSuccess = AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CTLS_LIMIT,ctlsLimit);
	if(!getSuccess){
		ctlsLimit = "50000000";
	}
	stringstream ctlsLimitStrm;
	ctlsLimitStrm << setfill('0') << setw(12) << std::right << ctlsLimit;
	ctlsLimit = ctlsLimitStrm.str();

	char ascii[13];
	while(EMV_CTLS_GetAppliDataSchemeSpecific(eReadAppliType,&pxAID,&pxAppliData) == EMV_ADK_OK){
		eReadAppliType = EMV_ADK_READ_NEXT;
		DBGF_TRACE("AID:  %s",pxAID.AID);
		DBGF_TRACE("NAME:  %s",pxAppliData.DefaultApplicationName_DFAB22);

		if(!strcmp(pxAppliData.DefaultApplicationName_DFAB22,"VISA")){
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.VK.ContactlessCVMRequiredLimit_DFAB42,6);
			DBGF_TRACE("VISA LIMIT:  %s",ascii);

			utility::ascii2bin(pxAppliData.Scheme.VK.ContactlessCVMRequiredLimit_DFAB42,(unsigned char *)ctlsCVMLimit.c_str(),12);

			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.VK.ContactlessCVMRequiredLimit_DFAB42,6);
			DBGF_TRACE("VISA LIMIT:  %s",ascii);


			utility::ascii2bin(pxAppliData.Scheme.VK.ContactlessTransactionLimit_DFAB41,(unsigned char *)ctlsLimit.c_str(),12);

		}else if(!strcmp(pxAppliData.DefaultApplicationName_DFAB22,"Mastercard")){
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.MK.CVMRequiredLimit_DF8126,6);
			DBGF_TRACE("MASTERCARD LIMIT:  %s",ascii);
			utility::ascii2bin(pxAppliData.Scheme.MK.CVMRequiredLimit_DF8126,(unsigned char *)ctlsCVMLimit.c_str(),12);

			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.MK.CVMRequiredLimit_DF8126,6);
			DBGF_TRACE("MASTERCARD LIMIT:  %s",ascii);

			//
			utility::ascii2bin(pxAppliData.Scheme.MK.TransactionLimitOnDevice_DF8125,(unsigned char *)ctlsLimit.c_str(),12);
			utility::ascii2bin(pxAppliData.Scheme.MK.TransactionLimitNoOnDevice_DF8124,(unsigned char *)ctlsLimit.c_str(),12);
			//
		}else if(!strcmp(pxAppliData.DefaultApplicationName_DFAB22,"JCB")){
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.JK.ContactlessCVMRequiredLimit_DFAB42,6);
			DBGF_TRACE("JCB CVM LIMI before:  %s",ascii);
			utility::ascii2bin(pxAppliData.Scheme.JK.ContactlessCVMRequiredLimit_DFAB42,(unsigned char *)ctlsCVMLimit.c_str(),12);
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.JK.ContactlessCVMRequiredLimit_DFAB42,6);
			DBGF_TRACE("JCB CVM LIMIT after:  %s",ascii);
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.JK.ContactlessTransactionLimit_DFAB41,6);
			DBGF_TRACE("JCB CTLS LIMIT before:  %s",ascii);
			utility::ascii2bin(pxAppliData.Scheme.JK.ContactlessTransactionLimit_DFAB41,(unsigned char *)ctlsLimit.c_str(),12);
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.JK.ContactlessTransactionLimit_DFAB41,6);
			DBGF_TRACE("JCB LIMIT after:  %s",ascii);
			//b_appUpdated=true;
		}else if(!strcmp(pxAppliData.DefaultApplicationName_DFAB22,"AMEX")){
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.AK.ContactlessCVMRequiredLimit_DFAB42,6);
			DBGF_TRACE("AMEX CVM LIMI before:  %s",ascii);
			utility::ascii2bin(pxAppliData.Scheme.AK.ContactlessCVMRequiredLimit_DFAB42,(unsigned char *)ctlsCVMLimit.c_str(),12);
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.AK.ContactlessCVMRequiredLimit_DFAB42,6);
			DBGF_TRACE("AMEX CVM LIMIT after:  %s",ascii);
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.AK.ContactlessTransactionLimit_DFAB41,6);
			DBGF_TRACE("AMEX CTLS LIMIT before:  %s",ascii);
			utility::ascii2bin(pxAppliData.Scheme.AK.ContactlessTransactionLimit_DFAB41,(unsigned char *)ctlsLimit.c_str(),12);
			memset(ascii,0,sizeof(ascii));
			utility::hex2asc((unsigned char *)(ascii),(unsigned char *)pxAppliData.Scheme.AK.ContactlessTransactionLimit_DFAB41,6);
			DBGF_TRACE("AMEX LIMIT after:  %s",ascii);
			//b_appUpdated=true;
		}
		EMV_ADK_HANDLE_RECORD_TYPE eHandleAppliType = EMV_ADK_SET_ONE_RECORD;
		erg = EMV_CTLS_SetAppliDataSchemeSpecific(eHandleAppliType,&pxAID,&pxAppliData);
		DBGF_TRACE("EMV_CTLS_SetAppliDataSchemeSpecific %x", erg);
		if(erg != EMV_ADK_OK){
			DBGF_TRACE("Failed to set EMV_CTLS_SetAppliDataSchemeSpecific data %d", erg);
			return CARD_INTERNAL_ERROR;
		}
	}

     // end aelshal



//   int reTap = 0;
//   m_CardContainer->GetDataInt(TAG_CARD_CTLS_RETAP, reTap);
//   DBGF_TRACE("Retap %d", reTap);
//   if (reTap == 1)
//   {
//       m_CardContainer->SetDataInt(TAG_CARD_CTLS_RETAP, 0);
//       m_xEMVStartData.TxnOptions[0] |= CLTRXOP_REPEAT_L1;
//       m_xEMVStartData.TxnOptions[0] &= ~CLTRXOP_PP_TORNTXN_RESET;
//       m_xEMVStartData.Info_Included_Data[1] |= INPUT_CTLS_SEL_TXN_OPTIONS;    //raise the flag
//   }
//

    erg = EMV_CTLS_ApplyConfiguration(CTLS_APPLY_CFG_ALL);
    DBGF_TRACE("EMV_CTLS_ApplyConfiguration %x", erg);
    if(erg != EMV_ADK_OK)
    {
        DBGF_TRACE("VFI Reader Injection failed %d", erg);
        return CARD_INTERNAL_ERROR;
    }

    erg = EMV_CTLS_SetupTransaction(&m_xEMVStartData, &m_xSelectRes);
    DBGF_TRACE("EMV_CTLS_SetupTransaction returned [%#.2x]", erg);

    if (erg == EMV_ADK_CEILING_LIMIT)
    {
       DBGF_TRACE("Amount is exiting the ceiling limit");
       utility::util::printHexLog(m_xEMVStartData.TXN_Data.Amount, sizeof(m_xEMVStartData.TXN_Data.Amount));
       utility::util::printHexLog(m_xEMVStartData.TXN_Data.Cashback_Amount, sizeof(m_xEMVStartData.TXN_Data.Cashback_Amount));
       return CARD_CEILING_LIMIT_EXECEED;
    }
    else if (erg != EMV_ADK_OK)
    {
       utility::util::printHexLog(m_xSelectRes.TxnInformation, sizeof(m_xSelectRes.TxnInformation));
       utility::util::printHexLog(m_xSelectRes.T_DF61_Info_Received_Data, sizeof(m_xSelectRes.T_DF61_Info_Received_Data));
       return CARD_INTERNAL_ERROR;
    }

    EMV_CTLS_LED(CONTACTLESS_LED_ALL, CONTACTLESS_LED_OFF);
    EMV_CTLS_LED_SetMode(CONTACTLESS_LED_MODE_EMV);

    return CARD_SUCCESS;
}

int EMVCTLSCardTransaction::SelectAccount(EMV_CTLS_TRANSRES_TYPE & transResult)
{
    DBGF_TRACE("%s...", __FUNCTION__);
    if (transResult.T_9F06_AID.aidlen <= 0)
    {
        return CARD_SUCCESS;
    }

    if (std::memcmp(RID_EPAL, transResult.T_9F06_AID.AID, 5) == 0)
    {
        uint64_t acctType = 0;
        utility::bcd::bcd_to_int(&transResult.T_9F06_AID.AID[5], 1, acctType);
        DBGF_TRACE("Account type [%d]", (unsigned char)acctType);
        m_CardContainer->SetDataChar(TAG_TXN_ACCOUNT_TYPE, (unsigned char)acctType);
    }

    return CARD_SUCCESS;
}


// Retrieves the track detail and update the data container
int EMVCTLSCardTransaction::UpdateCardData(EMV_CTLS_TRANSRES_TYPE & transResult)
{
    std::string panNumber;
    std::string expiryDate;
    std::string serviceCode;
    std::string trk2;
    std::string::size_type trk2Len;
    bool trk2Valid = false;

    if (transResult.T_57_DataTrack2.tr2len > 0)
    {
        trk2 = utility::bytes_to_hex(transResult.T_57_DataTrack2.tr2data, transResult.T_57_DataTrack2.tr2len);
        trk2Len = trk2.length();
    }
    else if(transResult.T_DF5D_CL_MAGSTRIPE_T2.tr2len > 0)
    {
        trk2 = utility::bytes_to_hex(transResult.T_DF5D_CL_MAGSTRIPE_T2.tr2data, transResult.T_DF5D_CL_MAGSTRIPE_T2.tr2len);
        trk2Len = trk2.length();
    }
    else if(transResult.T_57_DataTrack2.tr2len <= 0)
    {
        // In case CTLS_MSD, track2 data will be read via EMV_CTLS_fetchTxnTags()
        unsigned long reqTags = 0x9F6B;
        unsigned char buf[1024];
        unsigned short datLen;
        unsigned char ret;
        ret = EMV_CTLS_fetchTxnTags(0, &reqTags, 1, buf, sizeof(buf), &datLen);
        if (ret == EMV_ADK_OK)
        {
            trk2 = utility::bytes_to_hex(&buf[3], buf[2]);
            trk2Len = buf[2];
        }
        else
        {
            DBGF_TRACE("Error on fetch tags: %02X\n", ret);
            ERROR_RETURN(CARD_BAD_TRACK2);
        }
    }
    else
    {
        ERROR_RETURN(CARD_MANDATE_DATA_MISSING);
    }

    DBGF_TRACE("Track2 [%s] [%d]", trk2.c_str(), trk2Len);
    std::string::size_type trk2SepIndex = trk2.find('D');
    if(trk2SepIndex != std::string::npos)
    {
        trk2[trk2SepIndex] = '=';
    }

    std::string::size_type padderIndex = trk2.find('F');
    if(padderIndex != std::string::npos)
    {
         trk2.replace(padderIndex, trk2Len - padderIndex, "");
    }

    DBGF_TRACE("Track2 Data %s", trk2.c_str());
    if((trk2SepIndex > 0) && (trk2Len - trk2SepIndex) > 7)
    {
        DBGF_TRACE("pan %s ExpiryDate %s", panNumber.c_str(), expiryDate.c_str() );
        panNumber = trk2.substr(0, trk2SepIndex);
        expiryDate = trk2.substr(trk2SepIndex+1, 4);
        trk2Valid = true;
    }


    if (!trk2Valid)
    {
        ERROR_RETURN(CARD_BAD_TRACK2);
    }

    std::string track2Data;
    track2Data.assign((const char *)transResult.T_57_DataTrack2.tr2data, transResult.T_57_DataTrack2.tr2len);
    m_CardContainer->SetDataString(TAG_CARD_EXPIRY_DATE, expiryDate);
    m_CardContainer->SetDataString(TAG_CARD_PAN, panNumber);
    m_CardContainer->SetDataString(TAG_CARD_TRACK2_DATA, trk2);
    m_CardContainer->SetDataInt(TAG_CARD_TRACK2_LENGTH, trk2.length());
    serviceCode.assign((const char *)transResult.T_5F30_ServiceCode, 2);
    DBGF_TRACE("Service code [%02d%02d]", transResult.T_5F30_ServiceCode[0], transResult.T_5F30_ServiceCode[1]);
    m_CardContainer->SetDataString(TAG_CARD_SERVICE_CODE, serviceCode);

    return CARD_SUCCESS;
}


void EMVCTLSCardTransaction::UpdateEmvData(EMV_CTLS_TRANSRES_TYPE & transResult, GenACProcessingType genACType)
{
    std::string data;

    // Status Info
    DBGF_TRACE("Status Info");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_STATUSINFO)
    {
        if (transResult.StatusInfo & EMV_ADK_SI_ONLINE_PIN_REQUIRED)
        {
            int txnStatus = common::UNKNOWN;
            m_CardContainer->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
            if (txnStatus != common::DECLINED)
            {
                long txnInfo = 0L;
                m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
                txnInfo |= TXN_INFO_CVM_ONLINE_PIN;
                m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
            }
            DBGF_TRACE("Online PIN required");
        }

        if (transResult.StatusInfo & EMV_ADK_SI_SIGNATURE_REQUIRED)
        {
            int txnStatus = common::UNKNOWN;
            m_CardContainer->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
            if (txnStatus != common::DECLINED)
            {
                long txnInfo = 0L;
                m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
                txnInfo |= TXN_INFO_CVM_SIGNATURE;
                m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
            }
            DBGF_TRACE("Signature required");
        }

        if ((transResult.StatusInfo & EMV_ADK_SI_CONTACTLESS_MSR ) && !(transResult.StatusInfo & EMV_ADK_SI_ONLINE_PIN_REQUIRED))
        {
            long txnInfo = 0L;
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
            txnInfo &= ~(TXN_INFO_CVM_SIGNATURE | TXN_INFO_CVM_ONLINE_PIN);
            txnInfo |= (TXN_INFO_CTLS_MSD | TXN_INFO_CVM_SIGNATURE /*TXN_INFO_CVM_ONLINE_PIN*/);
			m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
            DBGF_TRACE("CTLS MSD based transaction");
        }
    }

    unsigned long  lTag9f6e=0x9F6E;
    unsigned char tlvBuffer[50+1];
    unsigned short        tlvDataLength;
    memset(tlvBuffer,0,sizeof(tlvBuffer));
    if((EMV_ADK_OK==EMV_CTLS_fetchTxnTags(EMV_ADK_FETCHTAGS_NO_EMPTY,&lTag9f6e,1,tlvBuffer,50,&tlvDataLength))&&(tlvDataLength>3))
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F6E_THIRD_PARTY_DATA, tlvDataLength-3,
                       (const char *) &tlvBuffer[3]);
    }

    // 9F27 - CID
//    DBGF_TRACE("9F27 - CID");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_9F27_CRYPTINFO)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F27_CID, sizeof(transResult.T_9F27_CryptInfo),
                (const char *) &transResult.T_9F27_CryptInfo);
    }

    // 9F36 - ATC
//    DBGF_TRACE("9F36 - ATC");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_9F36_ATC)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F36_ATC, sizeof(transResult.T_9F36_ATC),
                (const char *) transResult.T_9F36_ATC);
    }

    // 9F26 - Cryptogramm
//    DBGF_TRACE("9F26 - Cryptogramm");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_9F26_CRYPTOGRAMM)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F26_CRYPTOGRAM, sizeof(transResult.T_9F26_Cryptogramm),
                (const char *) transResult.T_9F26_Cryptogramm);
    }

    // 5A - PAN
//    DBGF_TRACE("5A - PAN");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_5A_PAN)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5A_PAN, sizeof(transResult.T_5A_PAN),
                (const char *) transResult.T_5A_PAN);
    }

    // 9f39 - pos entry mode
//    DBGF_TRACE("9f39 - pos entry mode");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_9F39_POS_ENTRY_MODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F39_POS_ENTRY_MODE, sizeof(transResult.T_9F39_POSEntryMode),
                (const char *) &transResult.T_9F39_POSEntryMode);
    }

    // 5f24 - Application expiry date
//    DBGF_TRACE("5f24 - Application expiry date");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_5F24_APPEXPDATE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F24_APPL_EXPIRY_DATE, sizeof(transResult.T_5F24_AppExpDate),
                (const char *) transResult.T_5F24_AppExpDate);
    }

    // 9f41 - Transaction count
//    DBGF_TRACE("9f41 - Transaction count");
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_CTLS_9F41_TRANSCOUNT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F41_TRANS_COUNT, sizeof(transResult.T_9F41_TransCount),
                (const char *) transResult.T_9F41_TransCount);
    }

    // 5f34 - pan seq no
//    DBGF_TRACE("5f34 - pan seq no");
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_CTLS_5F34_PAN_SEQ_NUMBER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F34_PAN_SEQ_NO, sizeof(transResult.T_5F34_PANSequenceNo),
                (const char *) transResult.T_5F34_PANSequenceNo);
    }

    // 9f10 - Issuer Application data
//    DBGF_TRACE("9f10 - Issuer Application data");
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_CTLS_9F10_DATAISSUER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F10_ISS_APPL_DATA, transResult.T_9F10_DataIssuer.issDataLen,
                (const char *) transResult.T_9F10_DataIssuer.issData);
    }

    // 9f37 - Random number
//    DBGF_TRACE("9f37 - Random number");
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_CTLS_9F37_RANDOM_NUMBER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F37_RANDOM_NUMBER, sizeof(transResult.T_9F37_RandomNumber),
                (const char *) transResult.T_9F37_RandomNumber);
    }

    // TVR - 95
//    DBGF_TRACE("TVR - 95");
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_CTLS_95_TVR)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_95_TVR, sizeof(transResult.T_95_TVR),
                (const char *) transResult.T_95_TVR);

        switch(genACType)
        {
            case First_Gen_AC:
                m_CardContainer->SetDataBinary(TAG_CARD_95_1ST_GEN_TVR, sizeof(transResult.T_95_TVR), (const char *) transResult.T_95_TVR);
                break;

            case Second_Gen_AC:
                m_CardContainer->SetDataBinary(TAG_CARD_95_2ND_GEN_TVR, sizeof(transResult.T_95_TVR), (const char *) transResult.T_95_TVR);
                break;
        }
    }

    // 9a - Date
//    DBGF_TRACE("9a - Date");
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_CTLS_9A_DATE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9A_DATE, sizeof(transResult.T_9A_Date),
                (const char *) transResult.T_9A_Date);
    }

    // 9f21 - time
//    DBGF_TRACE("9f21 - time");
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_CTLS_9F21_TIME)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F21_TIME, sizeof(transResult.T_9F21_Time),
                (const char *) transResult.T_9F21_Time);
    }

    // 9c - trans type
//    DBGF_TRACE("9c - trans type");
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_CTLS_9C_TRANSTYPE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9C_TRANS_TYPE, sizeof(transResult.T_9C_TransType),
                (const char *) &transResult.T_9C_TransType);
    }

    // 5f2a - trans currency code
//    DBGF_TRACE("5f2a - trans currency code");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_5F2A_TRANS_CURRENCY)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F2A_TRANS_CURRENCY, sizeof(transResult.T_5F2A_CurrencyTrans),
                (const char *) transResult.T_5F2A_CurrencyTrans);
    }

    // 82 - AIP
//    DBGF_TRACE("82 - AIP");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_82_AIP)
    {
    	DBGF_TRACE("CarrefourLog TAG_CARD_82_AIP");
        m_CardContainer->SetDataBinary(TAG_CARD_82_AIP, sizeof(transResult.T_82_AIP),
                (const char *) transResult.T_82_AIP);
    }

    // 9f1a - Term Country code
//    DBGF_TRACE("9f1a - Term Country code");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_9F1A_TERM_COUNTRY_CODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F1A_TERM_COUNTRY_CODE, sizeof(transResult.T_9F1A_TermCountryCode),
                (const char *) transResult.T_9F1A_TermCountryCode);
    }

    // 9f34 - CVM Result
//    DBGF_TRACE("9f34 - CVM Result");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_9F34_CVM_RES)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F34_CVM_RES, sizeof(transResult.T_9F34_CVM_Res),
                (const char *) transResult.T_9F34_CVM_Res);

        if ((transResult.T_9F34_CVM_Res[0] & 0x3F) != 0x3F) //3F is meant for this value is not available
        {
            long txnInfo = 0L;
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

            char cvmMethod = transResult.T_9F34_CVM_Res[0] & 0x0F;
            switch (cvmMethod)
            {
                case 0x0F:// No CVM
                    DBGF_TRACE("+ TXN_INFO_CVM_NO_CVM");
                    txnInfo |= TXN_INFO_CVM_NO_CVM;
                    break;

                case 0x0E: // Signature
                    DBGF_TRACE("+ TXN_INFO_CVM_SIGNATURE");
                    txnInfo |= TXN_INFO_CVM_SIGNATURE;
                    break;

                case 0x01: // Offline plain PIN
                case 0x04: // Offline enciphered PIN
                    DBGF_TRACE("+ TXN_INFO_CVM_OFFLINE_PIN");
                    txnInfo |= TXN_INFO_CVM_OFFLINE_PIN;
                    break;

                case 0x02: // Online PIN
                    DBGF_TRACE("+ TXN_INFO_CVM_ONLINE_PIN");
                    txnInfo |= TXN_INFO_CVM_ONLINE_PIN;
                    break;

                case 0x03: // Offline plain PIN + Signature
                case 0x05: // Offline enciphered PIN + signature
                    DBGF_TRACE("+ TXN_INFO_CVM_ONLINE_PIN + TXN_INFO_CVM_SIGNATURE");
                    txnInfo |= TXN_INFO_CVM_ONLINE_PIN | TXN_INFO_CVM_SIGNATURE;
                    break;

                default:
                    break;
            }
            m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
        }
    }

    // 9f33 - Terminal capability
//    DBGF_TRACE("9f33 - Terminal capability");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_9F33_TERMCAP)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F33_TERM_CAPABILITY, sizeof(transResult.T_9F33_TermCap),
                (const char *) transResult.T_9F33_TermCap);
    }

    // 9f35 - Terminal type
//    DBGF_TRACE("9f35 - Terminal type");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_9F35_TERMTYP)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F35_TERM_TYPE, sizeof(transResult.T_9F35_TermTyp),
                (const char *) &transResult.T_9F35_TermTyp);
    }

    // 9f1e - Interface device serial number
//    DBGF_TRACE("9f1e - Interface device serial number");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_9F1E_IFDSERIALNUMBER)
    {
#ifdef _VRXEVO
        // IFD should not have special characters and SPS host is not liking the data. Bendigo 3.0 is using PTID for this tag
        char ptid[10] = {0};
        SVC_INFO_PTID (ptid);
        m_CardContainer->SetDataBinary(TAG_CARD_9F1E_IFD_NUMBER, 8, (const char *) &ptid[1]);
#else
        m_CardContainer->SetDataBinary(TAG_CARD_9F1E_IFD_NUMBER, sizeof(transResult.T_9F1E_IFDSerialNumber),
                (const char *) transResult.T_9F1E_IFDSerialNumber);
#endif
    }

    // 84 - Dedicated File(DF) Name
//    DBGF_TRACE("84 - Dedicated File(DF) Name");
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_CTLS_84_DFNAME)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_84_DEDICATED_FILE_NAME, transResult.T_84_DFName.aidlen, (const char *) transResult.T_84_DFName.AID);
    }

    // 9f09 - Terminal Application version number
//    DBGF_TRACE("9f09 - Terminal Application version number");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_9F09_VERNUM)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F09_VERSION_NUMBER, sizeof(transResult.T_9F09_VerNum),
                (const char *) transResult.T_9F09_VerNum);
    }

    // 9b - TSI
//    DBGF_TRACE("9b - TSI");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_9B_TSI)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9B_TSI, sizeof(transResult.T_9B_TSI),
                (const char *) transResult.T_9B_TSI);

        switch(genACType)
        {
            case First_Gen_AC:
                m_CardContainer->SetDataBinary(TAG_CARD_9B_1ST_GEN_TSI, sizeof(transResult.T_9B_TSI), (const char *) transResult.T_9B_TSI);
                break;

            case Second_Gen_AC:
                m_CardContainer->SetDataBinary(TAG_CARD_9B_2ND_GEN_TSI, sizeof(transResult.T_9B_TSI), (const char *) transResult.T_9B_TSI);
                break;
        }
    }

    // 9f06 - AID
//    DBGF_TRACE("9f06 - AID");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_9F06_AID)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F06_AID, transResult.T_9F06_AID.aidlen,
                (const char *) transResult.T_9F06_AID.AID);
    }

    // df29 - Add tags
//    DBGF_TRACE("df29 - Add tags");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_ADDITIONAL_TAGS)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF29_ADD_TAGS, sizeof(transResult.Add_TXN_Tags),
                (const char *) transResult.Add_TXN_Tags);
    }

    // Appl Name
//    DBGF_TRACE("Appl Name");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_APPNAME)
    {
        m_CardContainer->SetDataString(TAG_CARD_APPL_NAME, (const char *) transResult.AppName);
    }

    // 5f25 - Appl Eff Date
//    DBGF_TRACE("5f25 - Appl Eff Date");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_5F25_APPEFFDATE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F25_APP_EFFECT_DATE, sizeof(transResult.T_5F25_AppEffDate),
                (const char *) transResult.T_5F25_AppEffDate);
    }

    // 5f28 - Issuer Country Code
//    DBGF_TRACE("5f28 - Issuer Country Code");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_5F28_ISSCOUNTRYCODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F28_ISS_COUNTRY_CODE, sizeof(transResult.T_5F28_IssCountryCode),
                (const char *) transResult.T_5F28_IssCountryCode);
    }

    // 9f45 - Data Auth Code
//    DBGF_TRACE("9f45 - Data Auth Code");
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_CTLS_9F45_DATAAUTHCODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F45_DATA_AUTH_CODE, sizeof(transResult.T_9F45_DataAuthCode),
                (const char *) transResult.T_9F45_DataAuthCode);
    }

    // 9f4c - ICC dynamic no.
//    DBGF_TRACE("9f4c - ICC dynamic no.");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_9F4C_ICCDYNNUMBER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F4C_ICC_DYNAMIC_NO, transResult.T_9F4C_ICCDynNumber.iccRNDLen,
                (const char *) transResult.T_9F4C_ICCDynNumber.iccRND);
    }

    // df21 - TAC denial
//    DBGF_TRACE("df21 - TAC denial");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_TAC_DENIAL)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF21_TAC_DENIAL, sizeof(transResult.TACDenial),
                (const char *) transResult.TACDenial);
    }

    // df22 - TAC Online
//    DBGF_TRACE("df22 - TAC Online");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_TAC_ONLINE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF22_TAC_ONLINE, sizeof(transResult.TACOnline),
                (const char *) transResult.TACOnline);
    }

    // df23 - TAC default
//    DBGF_TRACE("df23 - TAC default");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_TAC_DEFAULT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF23_TAC_DEFAULT, sizeof(transResult.TACDefault),
                (const char *) transResult.TACDefault);
    }

    // 9F0E - IAC denial
//    DBGF_TRACE("9F0E - IAC denial");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_9F0E_IAC_DENIAL)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F0E_IAC_DENIAL, sizeof(transResult.T_9F0E_IACDenial),
                (const char *) transResult.T_9F0E_IACDenial);
    }

    // 9F0F - IAC Online
//    DBGF_TRACE("9F0F - IAC Online");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_9F0F_IAC_ONLINE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F0F_IAC_ONLINE, sizeof(transResult.T_9F0F_IACOnline),
                (const char *) transResult.T_9F0F_IACOnline);
    }

    // 9F0D - IAC default
//    DBGF_TRACE("9F0D - IAC default");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_9F0D_IAC_DEFAULT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F0D_IAC_DEFAULT, sizeof(transResult.T_9F0D_IACDefault),
                (const char *) transResult.T_9F0D_IACDefault);
    }

    // 9F40 - Add Term Capability
//    DBGF_TRACE("9F40 - Add Term Capability");
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_CTLS_9F40_TERMCAP)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F40_ADD_TERM_CAPAB, sizeof(transResult.T_9F40_AddTermCap),
                (const char *) transResult.T_9F40_AddTermCap);
    }

    // 9f16 - Merchant ID
//    DBGF_TRACE("9f16 - Merchant ID");
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_CTLS_9F16_MERCHANT_ID)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F16_MER_ID, sizeof(transResult.T_9F16_MerchIdent),
                (const char *) transResult.T_9F16_MerchIdent);
    }

    // 5F20 - Card holder name
//    DBGF_TRACE("5F20 - Card holder name");
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_CTLS_5F20_CARDHOLDER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F20_CARD_HOLDER_NAME, transResult.T_5F20_Cardholder.crdNameLen,
                (const char *) transResult.T_5F20_Cardholder.crdName);
    }

    // 9f08 - ICC application version no.
//    DBGF_TRACE("9f08 - ICC application version no.");
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_CTLS_9F08_ICC_APPLI_VERS_NO)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F08_ICC_APPL_VER, sizeof(transResult.T_9F08_ICC_Appli_Vers_No),
                (const char *) transResult.T_9F08_ICC_Appli_Vers_No);
    }

    // 5f36 - Currency Expo
    DBGF_TRACE("5f36 - Currency Expo. skip");
//    if (transResult.T_DF61_Info_Received_Data[5] & TRX_CTLS_5F36_TRX_CURRENCY_EXPO)
//    {
//        m_CardContainer->SetDataBinary(TAG_CARD_5F36_TXN_CURRENCY_EXPO, sizeof(transResult.T_5F36_Trx_Currency_Exp),
//                (const char *) transResult.T_5F36_Trx_Currency_Exp);
//    }

    // ctls mode
//    DBGF_TRACE("ctls mode");
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_CTLS_CTLS_MODES)
    {
        m_CardContainer->SetDataLong(TAG_CARD_CTLS_MODE, transResult.CL_Mode);
    }

    // 9f66 - Visa TTQ
//    DBGF_TRACE("9f66 - Visa TTQ");
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_CTLS_9F66_TTQ)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F66_VISA_TTQ, sizeof(transResult.T_9F66_CL_TTQ),
                (const char *) transResult.T_9F66_CL_TTQ);
    }

    // 9f6C - Visa CTQ
//    DBGF_TRACE("9f6C - Visa CTQ");
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_CTLS_9F6C_VISA_CTQ)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F6C_VISA_CTQ, sizeof(transResult.T_9F6C_CL_VISA_CTQ),
                (const char *) transResult.T_9F6C_CL_VISA_CTQ);
    }

    // 9f5d - Visa Available offline spending amount
//    DBGF_TRACE("9f5d - Visa Available offline spending amount");
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_CTLS_9F5D_VISA_AOSA)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F5D_VISA_AOSA, sizeof(transResult.T_9F5D_CL_VISA_AOSA),
                (const char *) transResult.T_9F5D_CL_VISA_AOSA);
    }

    // DF8104 - MC_BALANCE before GenAC
//    DBGF_TRACE("DF8104 - MC_BALANCE before GenAC");
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_CTLS_DF8104_MC_BALANCE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF8104_MC_BALANCE, sizeof(transResult.T_9F5D_CL_VISA_AOSA),
                (const char *) transResult.T_DF8104_CL_MC_BALANCE);
    }

    // DF8105 - MC_BALANCE after GenAC
//    DBGF_TRACE("DF8105 - MC_BALANCE after GenAC");
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_CTLS_DF8105_MC_BALANCE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF8105_MC_BALANCE, sizeof(transResult.T_DF8105_CL_MC_BALANCE),
                (const char *) transResult.T_DF8105_CL_MC_BALANCE);
    }

    // 9f02 - Txn Amount
//    DBGF_TRACE("9f02 - Txn Amount");
    if (transResult.T_DF61_Info_Received_Data[7] & TRX_CTLS_9F02_AMOUNT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F02_TXN_AMOUNT, sizeof(transResult.T_9F02_TXNAmount),
                (const char *) transResult.T_9F02_TXNAmount);
    }

    // 9f03 - Txn Add amount
//    DBGF_TRACE("9f03 - Txn Add amount");
    if (transResult.T_DF61_Info_Received_Data[7] & TRX_CTLS_9F03_CB_AMOUNT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F03_TXN_ADD_AMOUNT, sizeof(transResult.T_9F03_TXNAdditionalAmount),
                (const char *) transResult.T_9F03_TXNAdditionalAmount);
    }

    // 9f53 - Merchant Category Code
//    DBGF_TRACE("9f53 - Merchant Category Code");
    if (transResult.T_DF61_Info_Received_Data[7] & TRX_CTLS_9F53_MC_CATCODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F53_MER_CATECORY_CODE, sizeof(transResult.T_9F53_MC_CatCode),
                (const char *) transResult.T_9F53_MC_CatCode);
    }

    // ctls type
//    DBGF_TRACE("ctls type");
    if (transResult.T_DF61_Info_Received_Data[7] & TRX_CTLS_CARDTYPE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_CTLS_TYPE, sizeof(transResult.ctlsCardType),
                (const char *) transResult.ctlsCardType);
    }

//    DBGF_TRACE("print Hex Log...");
    utility::util::printHexLog(transResult.T_DF61_Info_Received_Data, sizeof(transResult.T_DF61_Info_Received_Data));
    return;
}

int EMVCTLSCardTransaction::GetOnlinePin()
{
    DBGF_TRACE("%s...", __FUNCTION__);
    long txnInfo = 0L;
    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

    if (!(txnInfo & TXN_INFO_CVM_ONLINE_PIN))
    {
        DBGF_TRACE("EMVCTLSCardTransaction:Skipping PIN Entry [%08X]", txnInfo);

        std::string ctlsCVMLimit ="";

		bool getSuccess = false;
		getSuccess = AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CTLSCVM,ctlsCVMLimit);
		if(!getSuccess){
			ctlsCVMLimit = "30000";
		}
		 common::Amount totalAmt;
		m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);
		long long int amt = 0;
		totalAmt.GetValue(amt);
		long long int cmvLimit = atoll(ctlsCVMLimit.c_str());
		if(amt < cmvLimit)
		{
			txnInfo |= (TXN_INFO_CVM_SIGNATURE );
			m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
		}
		/*else{

			   DBGF_TRACE("amount greater than cvm limit and the card didn't ask for the pin");
			   generic::AlertMessageViewController::displayError("", "Please Use CHIP",3);
			   ERROR_RETURN(CARD_PIN_ENTRY_CANCEL);
		}*/



        return CARD_SUCCESS;
    }
//
//    if (m_PinParams == 0)
//    {
//        DBGF_TRACE("PIN Param is null");
//        ERROR_RETURN(CARD_INTERNAL_ERROR);
//    }
//
//	com_verifone_seccmd::PINParams_v2 pinPara;
//	std::string PinMsg, AmtMsg, AddMsg;
//    std::string txnName;
//    long apiTimeout = 60000;
//    int result;
//    uint8_t errCode, cmdTimeout = 0x30;
//
//    std::memset(&pinPara, 0x00, sizeof(pinPara));
//    common::Amount totalAmt;
//    m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);
//    m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);
//
//    AmtMsg = totalAmt.GetFormattedValue();
//
//    PinMsg = tr(UI_STR_PIN_ENTRY_HEADER);
//    if(m_PinParams->PinBypassEnabled)
//    {
//    	AddMsg = tr(UI_STR_PIN_ENTER_FOR_SIGNATURE);
//    }
//
//	pinPara.AmountText = (unsigned char*)AmtMsg.c_str();
//	pinPara.PINMessageText = (unsigned char*)PinMsg.c_str();
//	pinPara.AddScreenText2 = (unsigned char*)AddMsg.c_str();
//
//    pinPara.pPinTextHtmlPath = (u_char*)"EnterPin.html";
//    pinPara.AddScreenText = (unsigned char*)txnName.c_str();
//
//    pinPara.PinEntryType = m_PinParams->PinBypassEnabled ?  2 : 0 ;
//    pinPara.MinPINLength = m_PinParams->MinPINLength;
//    pinPara.MaxPINLength = m_PinParams->MaxPINLength;
//    apiTimeout = m_PinParams->PinEntryTimeout * 1000;
//    //Magic numbers - Hard coded pin cancel
//    pinPara.PinCancel = 0;
//
//    DBGF_TRACE("Sec_EnterAndHoldPIN...");
//    result = com_verifone_seccmd::Sec_EnterAndHoldPIN(m_PinParams->HostId,
//            &pinPara, m_PinParams->EHPFlags, &errCode, apiTimeout);
//    DBGF_TRACE("Sec_EnterAndHoldPIN res %d err %d", result, errCode);
//
//    if ((result == 0) && (errCode == RESP_CODE_SUCCESS))
//    {
//        DBGF_TRACE("PIN entered");
//        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);
//    }
//    else if ((result == 0) && (errCode == RESP_CODE_PIN_BYPASS))
//    {
//        DBGF_TRACE("PIN bypassed");
//        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_BYPASSED);
//    }
//    else if (errCode == RESP_CODE_TIMEOUT)
//    {
//        DBGF_TRACE("timed out");
//        ERROR_RETURN (CARD_PIN_ENTRY_TIME_OUT);
//    }
//    else if (errCode == RESP_CODE_INVAL)
//    {
//        DBGF_TRACE("PIN is invalid");
//        ERROR_RETURN (CARD_INVALID_PIN_LENGTH);
//    }
//    else
//    {
//        DBGF_TRACE("PIN canceled");
//        ERROR_RETURN (CARD_PIN_ENTRY_CANCEL);
//    }

    common::Amount totalAmt;
	m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);

    memset(m_PinResult, 0x00, sizeof(m_PinResult));
    string strPinBlock;
    string KSN;
    string strPAN;//="5413330089010442";
    string ENCRYPTION_STATE;

    m_CardContainer->GetDataString(TAG_CARD_PAN, strPAN);
	int isDCC=0;
	m_CardContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
	std::string defaultTrx="0";
	int ucResult;
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX,defaultTrx);
			if(defaultTrx =="2")
			{
				 ucResult = encrypt_pin(vss_encrypt_dukpt, strPAN,
				strPinBlock,(char *) totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL).c_str(), isDCC,KSN,ENCRYPTION_STATE);
			}
			else
			{
				ucResult = encrypt_pin(vss_encrypt_master_session, strPAN,
				strPinBlock,(char *) totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL).c_str(), isDCC,KSN,ENCRYPTION_STATE);
			}
    if(/*info*/ucResult == EMV_CT_PIN_INPUT_BYPASS)
       {
    	//TODO --HSHM-- may be we need to display Alert message
    	DBGF_TRACE("online PIN EMV_CT_PIN_INPUT_BYPASS");
        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_BYPASSED);

        ERROR_RETURN(CARD_INVALID_PIN_LENGTH);
        /*m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
        txnInfo |= (TXN_INFO_CVM_SIGNATURE );
        m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
        return CARD_SUCCESS;*/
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
}

} /* namespace card */

#endif /* NO_CONTACTLESS */
