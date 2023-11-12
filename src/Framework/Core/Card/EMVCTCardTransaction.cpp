/*
 * EMVCTCardTransaction.cpp
 *
 *  Created on: May 22, 2014
 *      Author: kasin1
 */




#ifndef NO_CONTACT

#ifdef _VRXEVO
#include <svc_net.h>
#endif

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
#include "Framework\AppComponents\AppComponents.h"//HSHM--071117--
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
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
#include "Framework/AppComponents/Config/keys_config.h"

#include <iostream>
#include <sstream>
#include "Framework/AppComponents/Cashier/Cashier.h"
#include <fstream>
#ifndef FALSE
#define FALSE 0
#endif



namespace card
{
//--HSHM--100917-- added for ADK-GUI pin entry
#define DISPLAYTIME 3
#define ENTER_PIN_MESSAGE "Enter offline PIN"
#define GENERALTIMEOUT 15

typedef unsigned char (*guiCallbackT)(void);
guiCallbackT guiCb = NULL;
typedef std::map<std::string, std::string> UIParams;

bool guiCallback(void *data) {

  if (guiCb != NULL) {
    return guiCb() == 0 ? true : false;
  }
  return true;
}
unsigned char PINinputCallback(void)
{
  if(EMV_CT_SmartDetect(0) != EMV_ADK_SMART_STATUS_OK){
	  LOGF_TRACE("----------CARD NOT PRESENT...");
     return(true);
  }
  return(false);
}
typedef struct {
  unsigned char  ucPinAlgo;
  unsigned char  ucAutoEnter;
  unsigned char  ucClearAll;
  unsigned long  ulEchoChar;
  unsigned long  ulBypassKey;
  long           lTimeoutMs;
  guiCallbackT	 callback;
  char           *amount;
  char           *currency;
} guiPinParam;
//===========================================================================================================
int inGUIPINInputAction(const char *szTitle, char *szAux, char *szResult, int inLength, int isDCC)
{
	int hasTouch;
	int displayHeight;
	int inResult = 0;
	vector<string> value(1);
	int prev_timeout = 0;

	uiGetPropertyInt(vfigui::UI_DEVICE_SUPPORTS_TOUCH, &hasTouch);
	uiGetPropertyInt(vfigui::UI_DEVICE_HEIGHT, &displayHeight);

	//switch(inOption) {
	//case PININPUTOPTION:{
		UIParams values;
		map<string,string>::iterator i;
		int digits=0;

		values.clear();
		values["msgPIN"] = szTitle;
		//values["amount"] = szAux;
		values["extra2"] = szAux;
		if(isDCC ==1){
			values["extra3"] = "Then Select Currency";
		}
		while ((inResult = vfigui::uiInvokeURL(values, "EnterOffPin.html", &guiCallback, NULL)) == vfigui::UI_ERR_PERMISSION){


			  LOGF_TRACE("----------inGUIPINInputAction: %s","UI_ERR_PERMISSION");
		   // usleep(10000);
			 platform::PlatformDependencyOwner::getStub().sleep(10000);
		}

		  LOGF_TRACE("----------inGUIPINInputAction: %s","EnterOffPin:displayed");
		switch (inResult) {
			case vfigui::UI_ERR_OK:
				for (i = values.begin(); i != values.end(); ++i) {
					if (!strcmp(i->first.c_str(), "pin")) {
						break;
					}
		        }
		        if (i == values.end()) {
		        	return EMV_CT_PIN_INPUT_OTHER_ERR;
		        }
		        if (sscanf(i->second.c_str(), "%d", &digits) == 1) {
		        	return EMV_CT_PIN_INPUT_OKAY;
		        }
		        if (!strcmp(i->second.c_str(), "bypass")) {
		        	return EMV_CT_PIN_INPUT_BYPASS;
		        }
		        if (!strcmp(i->second.c_str(), "cancel")) {
		        	return EMV_CT_PIN_INPUT_ABORT;
		        }
		        return EMV_CT_PIN_INPUT_OTHER_ERR;
			case vfigui::UI_ERR_TIMEOUT:
				return EMV_CT_PIN_INPUT_TIMEOUT;
		    case vfigui::UI_ERR_ABORT:
		    case vfigui::UI_ERR_CANCELLED:
		        return EMV_CT_PIN_INPUT_ABORT;
		    default:
		        return EMV_CT_PIN_INPUT_OTHER_ERR;
		}
	//}
	//}
	return 0;
}
int inGUIONLINEPINInputAction(const char *szTitle, char *szAux, char *szResult, int inLength)
{
	int hasTouch;
	int displayHeight;
	int inResult = 0;
	vector<string> value(1);
	int prev_timeout = 0;

	uiGetPropertyInt(vfigui::UI_DEVICE_SUPPORTS_TOUCH, &hasTouch);
	uiGetPropertyInt(vfigui::UI_DEVICE_HEIGHT, &displayHeight);

	//switch(inOption) {
	//case PININPUTOPTION:{
		UIParams values;
		map<string,string>::iterator i;
		int digits=0;

		values.clear();
		values["msgPIN"] = szTitle;
		//values["amount"] = szAux;

		values["extra2"] = szAux;
		while ((inResult = vfigui::uiInvokeURL(values, "EnterPin.html", &guiCallback, NULL)) == vfigui::UI_ERR_PERMISSION){


			  LOGF_TRACE("----------inGUIONLINEPINInputAction: %s","UI_ERR_PERMISSION");
		   // usleep(10000);
			  platform::PlatformDependencyOwner::getStub().sleep(10000);
		}

		  LOGF_TRACE("----------inGUIONLINEPINInputAction: %s","EnterOffPin:displayed");
		switch (inResult) {
			case vfigui::UI_ERR_OK:
				for (i = values.begin(); i != values.end(); ++i) {
					if (!strcmp(i->first.c_str(), "pin")) {
						break;
					}
		        }
		        if (i == values.end()) {
		        	return EMV_CT_PIN_INPUT_OTHER_ERR;
		        }
		        if (sscanf(i->second.c_str(), "%d", &digits) == 1) {
		        	return EMV_CT_PIN_INPUT_OKAY;
		        }
		        if (!strcmp(i->second.c_str(), "bypass")) {
		        	return EMV_CT_PIN_INPUT_BYPASS;
		        }
		        if (!strcmp(i->second.c_str(), "cancel")) {
		        	return EMV_CT_PIN_INPUT_ABORT;
		        }
		        return EMV_CT_PIN_INPUT_OTHER_ERR;
			case vfigui::UI_ERR_TIMEOUT:
				return EMV_CT_PIN_INPUT_TIMEOUT;
		    case vfigui::UI_ERR_ABORT:
		    case vfigui::UI_ERR_CANCELLED:
		        return EMV_CT_PIN_INPUT_ABORT;
		    default:
		        return EMV_CT_PIN_INPUT_OTHER_ERR;
		}
	//}
	//}
	return 0;
}
enum GUIOptions {DISPLAYMESSAGE=1, DISPLAYMESSAGEWITHIMAGE, AMOUNTINUTOPTION, PININPUTOPTION, CONFIRMAMOUNTOPTION, LISTSELECTION};
int inGUIInputAction(int inOption, const char *szTitle, char *szAux, char *szResult, int inLength)
{
	int hasTouch;
	int displayHeight;
	int inResult = 0;
	vector<string> value(1);
	int prev_timeout = 0;

	vfigui::uiGetPropertyInt(vfigui::UI_DEVICE_SUPPORTS_TOUCH, &hasTouch);
	vfigui::uiGetPropertyInt(vfigui::UI_DEVICE_HEIGHT, &displayHeight);

	switch(inOption) {
	case DISPLAYMESSAGE:
		if (szAux !=NULL)
			vfigui::uiDisplay(string("<p align='center' style='background-color:white;color:black'>" + string(szTitle) + "<br/><br/></p><p align='center' style='background-color:blue;color:white'>" + string(szAux) + "<br><span style='color:#ff0000'></center></p>"));
		else
			vfigui::uiDisplay(string("<p align='center' style='background-color:blue;color:white'>" + string(szTitle) + "</p>"));
		break;

	case AMOUNTINUTOPTION:
		vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR,".");		// set some properties for formatted display.  Note that this can be done just once.
		vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR,",");
		value[0]="0";
		do{ //This input for Amount uses 'nocaret' just to show how to remove the cursor from the input type.
			inResult = vfigui::uiInput("input",value, "<p align='center' style='background-color:blue;color:white'>" + string(szTitle) + "</p><p align='center' style='background-color:white;color:black'><br/><br/><center><input type='number' nocaret precision='2' prefix='LE'></center></p>");
		}while(atol(value[0].c_str())==0);
		if (inResult==0){
			memset(szResult,0,inLength);
			memcpy(szResult, value[0].c_str(), strlen(value[0].c_str()));
		}
		else
			return -1;
		break;
//
//	case PININPUTOPTION:{
//		UIParams values;
//		map<string,string>::iterator i;
//		int digits=0;
//
//		values.clear();
//		values["msgPIN"] = szTitle;
//		values["amount"] = szAux;
//		while ((inResult = vfigui::uiInvokeURL(values, "helper_pin.html", &guiCallback, NULL)) == vfigui::UI_ERR_PERMISSION){
//		    usleep(10000);
//		}
//
//		switch (inResult) {
//			casevfigui:: UI_ERR_OK:
//				for (i = values.begin(); i != values.end(); ++i) {
//					if (!strcmp(i->first.c_str(), "pin")) {
//						break;
//					}
//		        }
//		        if (i == values.end()) {
//		        	return EMV_CT_PIN_INPUT_OTHER_ERR;
//		        }
//		        if (sscanf(i->second.c_str(), "%d", &digits) == 1) {
//		        	return EMV_CT_PIN_INPUT_OKAY;
//		        }
//		        if (!strcmp(i->second.c_str(), "bypass")) {
//		        	return EMV_CT_PIN_INPUT_BYPASS;
//		        }
//		        if (!strcmp(i->second.c_str(), "cancel")) {
//		        	return EMV_CT_PIN_INPUT_ABORT;
//		        }
//		        return EMV_CT_PIN_INPUT_OTHER_ERR;
//			case UI_ERR_TIMEOUT:
//				return EMV_CT_PIN_INPUT_TIMEOUT;
//		    case UI_ERR_ABORT:
//		    case UI_ERR_CANCELLED:
//		        return EMV_CT_PIN_INPUT_ABORT;
//		    default:
//		        return EMV_CT_PIN_INPUT_OTHER_ERR;
//		}
//	}
	case CONFIRMAMOUNTOPTION:{
		UIParams values;

		values.clear();
		values["title"] = szTitle;
		values["text"] = szAux;
		vfigui::uiGetPropertyInt(vfigui::UI_PROP_TIMEOUT, &prev_timeout);
		vfigui::uiSetPropertyInt(vfigui::UI_PROP_TIMEOUT, GENERALTIMEOUT * 1000);
		while ((inResult = vfigui::uiInvokeURL(values, "helper_message_ok_cancel.html")) == vfigui::UI_ERR_PERMISSION){
			//usleep(10000);
			platform::PlatformDependencyOwner::getStub().sleep(10000);
		}
		vfigui::uiSetPropertyInt(vfigui::UI_PROP_TIMEOUT, prev_timeout);
		return inResult;
		}
	}
	return 0;
}

void vdEndTransaction(const char *szStatusMessage, unsigned char ucReader, int inExitWithError)
{
	int inResult;

	//if (inExitWithError)
	//sysBeepError(BEEPVOLUME);
	LOGF_TRACE("----------Ending EMV CT Transaction result:%d",EMV_CT_EndTransaction(0));
	//cts_StopSelection();
	EMV_CT_SmartPowerOff(ucReader);
	if (EMV_CT_SmartDetect(0) == EMV_ADK_SMART_STATUS_OK){
		/*generic::StatusVC::displayAlertStatus("Alert","Please Remove Card",generic::EXCLAMATION_ICON);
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
		}while(inResult==CTS_TIMEOUT);*/
	}
	else{
		inGUIInputAction(DISPLAYMESSAGE, szStatusMessage, (char*)NULL, NULL, 0);
		//sleep(DISPLAYTIME);
		platform::PlatformDependencyOwner::getStub().sleep(DISPLAYMESSAGE);
	}
}

// ====================================================================================================================
unsigned char UIEnterPin(guiPinParam *pinParam, int isDCC)
{
  int inResult;
  //UIParams values;
  map<string,string>::iterator i;
  char pchPINResult[9];

  char amount[20];
  memset(amount,0,sizeof(amount));
  strcpy(amount,pinParam->amount);

  guiCb = pinParam->callback;
  // set properties
  uiSetPropertyInt(vfigui::UI_PROP_PIN_ALGORITHM, (int) pinParam->ucPinAlgo);
  uiSetPropertyInt(vfigui::UI_PROP_PASSWORD_CHAR, (int) pinParam->ulEchoChar);
  uiSetPropertyInt(vfigui::UI_PROP_PIN_AUTO_ENTER, (int) pinParam->ucAutoEnter);
  uiSetPropertyInt(vfigui::UI_PROP_PIN_BYPASS_KEY, (int) pinParam->ulBypassKey);
  uiSetPropertyInt(vfigui::UI_PROP_PIN_CLEAR_ALL, (int) pinParam->ucClearAll);
  uiSetPropertyInt(vfigui::UI_PROP_TIMEOUT, (int) pinParam->lTimeoutMs);

  unsigned long TAGR = 0x84;
  unsigned char Buffer[32];
  unsigned short TAGL;

  EMV_CT_fetchTxnTags(0, &TAGR, 1, Buffer, sizeof(Buffer), &TAGL);
  if(TAGL > 0){
	  LOGF_TRACE("----------AID Value: (%#.2x %#.2x %#.2x %#.2x %#.2x)",Buffer[2],Buffer[3],Buffer[4],Buffer[5],Buffer[6]);
  }
  TAGR = 0x8F;
  memset(Buffer,0,sizeof(Buffer));

  EMV_CT_fetchTxnTags(0, &TAGR, 1, Buffer, sizeof(Buffer), &TAGL);
   if(TAGL > 0){
 	  LOGF_TRACE("----------CAPK index: (%#.2x)",Buffer);
   }
  memset(pchPINResult, 0, sizeof(pchPINResult));

  inResult=inGUIPINInputAction(ENTER_PIN_MESSAGE, amount, NULL, 0,isDCC);
  LOGF_TRACE("----------inGUIInputAction: %d",inResult);
  return inResult;
}


bool CheckSupportedAID(
	    const EMV_CT_APPLI_TYPE* aid, unsigned char ASI,
	    const unsigned char* defaultLabel)
{
	EMV_CT_CandListType ll_EMV_CT_CandList[EMV_CT_COMMON_CANDS];
	unsigned char lCandidateCount=0;
	unsigned short lsw12;
	unsigned char adtCardTagList[200];
	memset ((void*)ll_EMV_CT_CandList,0,sizeof(ll_EMV_CT_CandList));
	memset(adtCardTagList,0,sizeof(adtCardTagList));
	int lcheckres=0;
	int lValidCandIndx=0;
	lCandidateCount=0;
	lsw12=0;
	memset ((void*)ll_EMV_CT_CandList,0,sizeof(ll_EMV_CT_CandList));
	memset(adtCardTagList,0,sizeof(adtCardTagList));
	lcheckres=0;
	lcheckres=EMV_CT_CheckSupportedAID(aid,ASI,defaultLabel,
										ll_EMV_CT_CandList,
										EMV_CT_COMMON_CANDS,
										&lCandidateCount,
										&lsw12,
										adtCardTagList);



	DBGF_TRACE("--> EMV_CT_CheckSupportedAID res:%d count:%d",lcheckres,lCandidateCount);
	if((lCandidateCount>0)&&(EMV_ADK_OK==lcheckres)){
		DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[0].aid.aidlen, ll_EMV_CT_CandList[0].aid.AID[0],  ll_EMV_CT_CandList[0].aid.AID[1],  ll_EMV_CT_CandList[0].aid.AID[2],  ll_EMV_CT_CandList[0].aid.AID[3],  ll_EMV_CT_CandList[0].aid.AID[4],  ll_EMV_CT_CandList[0].aid.AID[5],  ll_EMV_CT_CandList[0].aid.AID[6]);
		DBGF_TRACE( (char*)ll_EMV_CT_CandList[0].aid.AID);
		DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[1].aid.aidlen, ll_EMV_CT_CandList[1].aid.AID[0],  ll_EMV_CT_CandList[1].aid.AID[1],  ll_EMV_CT_CandList[1].aid.AID[2],  ll_EMV_CT_CandList[1].aid.AID[3],  ll_EMV_CT_CandList[1].aid.AID[4],  ll_EMV_CT_CandList[1].aid.AID[5],  ll_EMV_CT_CandList[1].aid.AID[6]);
		DBGF_TRACE( (char*)ll_EMV_CT_CandList[1].aid.AID);
		DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[2].aid.aidlen, ll_EMV_CT_CandList[2].aid.AID[0],  ll_EMV_CT_CandList[2].aid.AID[1],  ll_EMV_CT_CandList[2].aid.AID[2],  ll_EMV_CT_CandList[2].aid.AID[3],  ll_EMV_CT_CandList[2].aid.AID[4],  ll_EMV_CT_CandList[2].aid.AID[5],  ll_EMV_CT_CandList[2].aid.AID[6]);
		DBGF_TRACE( (char*)ll_EMV_CT_CandList[2].aid.AID);
		DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[3].aid.aidlen, ll_EMV_CT_CandList[3].aid.AID[0],  ll_EMV_CT_CandList[3].aid.AID[1],  ll_EMV_CT_CandList[3].aid.AID[2],  ll_EMV_CT_CandList[3].aid.AID[3],  ll_EMV_CT_CandList[3].aid.AID[4],  ll_EMV_CT_CandList[3].aid.AID[5],  ll_EMV_CT_CandList[3].aid.AID[6]);
		DBGF_TRACE( (char*)ll_EMV_CT_CandList[3].aid.AID);
		DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[4].aid.aidlen, ll_EMV_CT_CandList[4].aid.AID[0],  ll_EMV_CT_CandList[4].aid.AID[1],  ll_EMV_CT_CandList[4].aid.AID[2],  ll_EMV_CT_CandList[4].aid.AID[3],  ll_EMV_CT_CandList[4].aid.AID[4],  ll_EMV_CT_CandList[4].aid.AID[5],  ll_EMV_CT_CandList[4].aid.AID[6]);
		DBGF_TRACE( (char*)ll_EMV_CT_CandList[4].aid.AID);
		DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[5].aid.aidlen, ll_EMV_CT_CandList[5].aid.AID[0],  ll_EMV_CT_CandList[5].aid.AID[1],  ll_EMV_CT_CandList[5].aid.AID[2],  ll_EMV_CT_CandList[5].aid.AID[3],  ll_EMV_CT_CandList[5].aid.AID[5],  ll_EMV_CT_CandList[5].aid.AID[5],  ll_EMV_CT_CandList[5].aid.AID[6]);
		DBGF_TRACE( (char*)ll_EMV_CT_CandList[5].aid.AID);

		utility::util::printHexLog((unsigned char *)adtCardTagList,adtCardTagList[0]);
		return true;
	}
	return false;
}
void dumpEMVdebugData(transaction::GenericDataContainer & aCardContainer)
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
							  return;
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
///////////////////////////////////////////////////////
EMVCTCardTransaction::EMVCTCardTransaction()
{
    m_ReaderId = 0;
    m_IsInitialized = false;
    tag71 = "";
    tag72 = "";
    tag91 = "";

    m_EmvStatus = EMV_ADK_OK;
    memset(m_PinResult, 0x00, sizeof(m_PinResult));
    memset(&m_xEMVStartData, 0x00, sizeof(m_xEMVStartData));
    memset(&m_xSelectRes, 0x00, sizeof(m_xSelectRes));
    memset(&m_xEMVTransType, 0x00, sizeof(m_xEMVTransType));
    memset(&m_xEMVOnlineType, 0x00, sizeof(m_xEMVOnlineType));

    memset(&m_xTrxRec, 0x00, sizeof(m_xTrxRec));
    memset(&m_xTerminalConfig, 0x00, sizeof(m_xTerminalConfig));
    memset(&m_xAppliData, 0x00, sizeof(m_xAppliData));

//    m_CardContainer = new transaction::GenericDataContainer();//--HSHM--071117--
    m_CardContainer =NULL;//--HSHM--071117--
    m_PinParams = 0;
    aidCandidateList = std::vector<std::string>();
}

EMVCTCardTransaction::~EMVCTCardTransaction()
{
    CloseSession();
    //--HSHM--071117-- not owned by the card
//    if (m_CardContainer != NULL)
//    {
//        delete m_CardContainer;
//        m_CardContainer = NULL;
//    }
}

void EMVCTCardTransaction::waitForCardPresent()
{
    unsigned int counter = 0;
    unsigned char ret = 0;
    while (true)
    {
        DBGF_TRACE("EMV_CT_SmartDetect...");
        platform::PlatformDependencyOwner::getStub().sleep(100);
        ret = EMV_CT_SmartDetect(m_ReaderId);
        DBGF_TRACE("%d EMV_CT_SmartDetect returned %d", counter, ret);

        if (ret == EMV_ADK_SMART_STATUS_OK)
            break;

        platform::PlatformDependencyOwner::getStub().sleep(100);
        ++counter;
    }

    return;
}

void EMVCTCardTransaction::demoPinParams()
{
    pinParams.PinBypassEnabled = true;
    pinParams.PinHtmlName.append((char*)"EnterOffPin.html");
    pinParams.HostId = 1;
    pinParams.EHPFlags = 0;
//    cMgr->get(config::CONFIG_TERMINAL_CURRENCY_SIGN, pinParams.CurrencySymbol);
//    cMgr->get(config::CONFIG_TERMINAL_MIN_PIN_SIZE, pinParams.MinPINLength);
//    cMgr->get(config::CONFIG_TERMINAL_MAX_PIN_SIZE, pinParams.MaxPINLength);
//    cMgr->get(config::CONFIG_TERMINAL_PIN_ENTRY_TIMEOUT, pinParams.PinEntryTimeout);
    pinParams.CurrencySymbol = "LE";
    pinParams.MinPINLength = 4;
    pinParams.MaxPINLength = 6;
    pinParams.PinEntryTimeout = 60;

    this->SetCardPinParams(&pinParams);
}

int EMVCTCardTransaction::InitSession()
{
    memset(m_PinResult, 0x00, sizeof(m_PinResult));
    memset(&m_xEMVStartData, 0x00, sizeof(m_xEMVStartData));
    memset(&m_xSelectRes, 0x00, sizeof(m_xSelectRes));
    memset(&m_xTrxRec, 0x00, sizeof(m_xTrxRec));
    memset(&m_xAppliData, 0x00, sizeof(m_xAppliData));

    m_IsInitialized = true;
    return CARD_SUCCESS;
}

int EMVCTCardTransaction::CloseSession()
{
    DBGF_TRACE("Close Session is called");

    m_IsInitialized = false;
    return CARD_SUCCESS;
}

int EMVCTCardTransaction::StartCardTransaction()
{
    EMV_ADK_INFO info = EMV_ADK_OK;

    m_EmvStatus = EMV_ADK_CONTINUE;
    DBGF_TRACE("startCardTransaction called");

    /**
     * Do validation before starting the transaction
     */

    // Ensure session is initialized
    if (!m_IsInitialized)
    {
        DBGF_TRACE("EMV Framework is not initialized");
        ERROR_RETURN(CARD_CT_FRAMEWORK_INIT_FAILED);
    }
    //--HSHM--071117-- make sure that the container is already set
    if(m_CardContainer==NULL)
    {
    	DBGF_TRACE("EMV m_CardContainer is not initialized");
    	ERROR_RETURN(CARD_CT_FRAMEWORK_INIT_FAILED);
    }

    // Ensure card is available in the card slot
    if (EMV_CT_SmartDetect(m_ReaderId) != EMV_ADK_SMART_STATUS_OK)
    {
        DBGF_TRACE("Card is not inserted");
        ERROR_RETURN(CARD_REMOVED_ERROR);
    }

    // ATR - Answer To Reset
    unsigned char ATR[40] = { 0 };
    unsigned long ATR_length = 0;

    if ((info = EMV_CT_SmartReset(m_ReaderId, ATR, &ATR_length)) != EMV_ADK_SMART_STATUS_OK)
    {
        DBGF_TRACE("Card ATR Failed");
        ERROR_RETURN(CARD_CHIP_NOT_INITIALIZED);
    }

    // ******************************************************************************************
    /* Step 1: Application Selection CT */
    // ******************************************************************************************

    memset(&m_xEMVStartData, 0x00, sizeof(m_xEMVStartData));
    memset(&m_xSelectRes, 0x00, sizeof(m_xSelectRes));

    SetupTransaction();

    // Call EMV_CT_StartTransaction
    // do the transaction in several substeps
    m_xEMVStartData.TxnSteps[0] = RETURN_CANDIDATE_LIST;
    m_xEMVStartData.TxnSteps[1] = RETURN_CAND_LIST_PREPROC;//0; // AP //reset as we don't need cand list modification
    m_xEMVStartData.TxnSteps[2] = MS_RETURN_CALLBACKS;  // all callbacks disabled
    m_xEMVStartData.Info_Included_Data[2] |= INPUT_SEL_TXN_STEPS;  //raise the flag

    int cardResult = CARD_UNKNOWN;

    // AP the code is similar to the EMV_Reentrance_CT_Select
    // After this loop, only successful scenarios are handled
    do
    {
        // call kernel: select application from terminal- and card-/list
        info = EMV_CT_StartTransaction(&m_xEMVStartData, &m_xSelectRes);
        DBGF_TRACE("EMV_CT_StartTransaction ret %d", info);



        switch (info)
        {
        case EMV_ADK_APP_REQ_APPS_PREPROC:
            {
                DBGF_TRACE("==> REENTRANCE FOR CAND LIST MODIFICATION");

                int lValid_Candidate_list[EMV_CT_COMMON_CANDS];

                //HSHM for real world use  EMV_CT_CheckSupportedAID to filter the candidates list
                // AP this copied from Demo
                unsigned char ii;
                // for demo: automatically skip candidate 2 if there are more than 2 candidates available + sort candidate 3 to position No 1
                // You should of course evaluate xSelectRes->T_BF04_Candidates and do modifications according to your needs
//                EMV_CT_CandListType ll_EMV_CT_CandList[EMV_CT_COMMON_CANDS];
//                unsigned char lCandidateCount=0;
//                unsigned short lsw12;
//                unsigned char adtCardTagList[200];
//                memset ((void*)ll_EMV_CT_CandList,0,sizeof(ll_EMV_CT_CandList));
//                memset(adtCardTagList,0,sizeof(adtCardTagList));
//                int lcheckres=0;
                memset ((void*)lValid_Candidate_list,0,sizeof(lValid_Candidate_list));
                int lValidCandIndx=0;
                for(ii=0; ii<EMV_CT_COMMON_CANDS; ii++)
                {
                  if(m_xSelectRes.T_BF04_Candidates[ii].candidate.aidlen == 0)
                    break;

                  if(strlen((char*)m_xSelectRes.T_BF04_Candidates[ii].name) == 0)
                    break;

//                  lCandidateCount=0;
//				  lsw12=0;
//				  memset ((void*)ll_EMV_CT_CandList,0,sizeof(ll_EMV_CT_CandList));
//				  memset(adtCardTagList,0,sizeof(adtCardTagList));
//				  lcheckres=0;
//                  lcheckres=EMV_CT_CheckSupportedAID(&(m_xSelectRes.T_BF04_Candidates[ii].candidate),
//                		                                0,
//														m_xSelectRes.T_BF04_Candidates[ii].name,
//														ll_EMV_CT_CandList,
//														EMV_CT_COMMON_CANDS,
//														&lCandidateCount,
//														&lsw12,
//														adtCardTagList);
//
//
//
//                  DBGF_TRACE("--> EMV_CT_CheckSupportedAID res:%d count:%d",lcheckres,lCandidateCount);
//                  if((lCandidateCount>0)&&(EMV_ADK_OK==lcheckres)){
//						DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[0].aid.aidlen, ll_EMV_CT_CandList[0].aid.AID[0],  ll_EMV_CT_CandList[0].aid.AID[1],  ll_EMV_CT_CandList[0].aid.AID[2],  ll_EMV_CT_CandList[0].aid.AID[3],  ll_EMV_CT_CandList[0].aid.AID[4],  ll_EMV_CT_CandList[0].aid.AID[5],  ll_EMV_CT_CandList[0].aid.AID[6]);
//						DBGF_TRACE( (char*)ll_EMV_CT_CandList[0].aid.AID);
//						DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[1].aid.aidlen, ll_EMV_CT_CandList[1].aid.AID[0],  ll_EMV_CT_CandList[1].aid.AID[1],  ll_EMV_CT_CandList[1].aid.AID[2],  ll_EMV_CT_CandList[1].aid.AID[3],  ll_EMV_CT_CandList[1].aid.AID[4],  ll_EMV_CT_CandList[1].aid.AID[5],  ll_EMV_CT_CandList[1].aid.AID[6]);
//						DBGF_TRACE( (char*)ll_EMV_CT_CandList[1].aid.AID);
//						DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[2].aid.aidlen, ll_EMV_CT_CandList[2].aid.AID[0],  ll_EMV_CT_CandList[2].aid.AID[1],  ll_EMV_CT_CandList[2].aid.AID[2],  ll_EMV_CT_CandList[2].aid.AID[3],  ll_EMV_CT_CandList[2].aid.AID[4],  ll_EMV_CT_CandList[2].aid.AID[5],  ll_EMV_CT_CandList[2].aid.AID[6]);
//						DBGF_TRACE( (char*)ll_EMV_CT_CandList[2].aid.AID);
//						DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[3].aid.aidlen, ll_EMV_CT_CandList[3].aid.AID[0],  ll_EMV_CT_CandList[3].aid.AID[1],  ll_EMV_CT_CandList[3].aid.AID[2],  ll_EMV_CT_CandList[3].aid.AID[3],  ll_EMV_CT_CandList[3].aid.AID[4],  ll_EMV_CT_CandList[3].aid.AID[5],  ll_EMV_CT_CandList[3].aid.AID[6]);
//						DBGF_TRACE( (char*)ll_EMV_CT_CandList[3].aid.AID);
//						DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[4].aid.aidlen, ll_EMV_CT_CandList[4].aid.AID[0],  ll_EMV_CT_CandList[4].aid.AID[1],  ll_EMV_CT_CandList[4].aid.AID[2],  ll_EMV_CT_CandList[4].aid.AID[3],  ll_EMV_CT_CandList[4].aid.AID[4],  ll_EMV_CT_CandList[4].aid.AID[5],  ll_EMV_CT_CandList[4].aid.AID[6]);
//						DBGF_TRACE( (char*)ll_EMV_CT_CandList[4].aid.AID);
//						DBGF_TRACE("SupportedAID: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", ll_EMV_CT_CandList[5].aid.aidlen, ll_EMV_CT_CandList[5].aid.AID[0],  ll_EMV_CT_CandList[5].aid.AID[1],  ll_EMV_CT_CandList[5].aid.AID[2],  ll_EMV_CT_CandList[5].aid.AID[3],  ll_EMV_CT_CandList[5].aid.AID[5],  ll_EMV_CT_CandList[5].aid.AID[5],  ll_EMV_CT_CandList[5].aid.AID[6]);
//						DBGF_TRACE( (char*)ll_EMV_CT_CandList[5].aid.AID);
//
//						utility::util::printHexLog((unsigned char *)adtCardTagList,adtCardTagList[0]);
//						lValid_Candidate_list[lValidCandIndx]=ii;
//						lValidCandIndx++;
//                  }
                  if(CheckSupportedAID(&(m_xSelectRes.T_BF04_Candidates[ii].candidate),0,m_xSelectRes.T_BF04_Candidates[ii].name)||CheckSupportedAID(&(m_xSelectRes.T_BF04_Candidates[ii].candidate),1,m_xSelectRes.T_BF04_Candidates[ii].name))//try exact and partial
                  {
                	  lValid_Candidate_list[lValidCandIndx]=ii;
                	  lValidCandIndx++;
                  }

                }


                DBGF_TRACE("--> CANDIDATE LIST (%#.2x): (%#.2x)", ii);
                DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[0].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[0].candidate.AID[0],  m_xSelectRes.T_BF04_Candidates[0].candidate.AID[1],  m_xSelectRes.T_BF04_Candidates[0].candidate.AID[2],  m_xSelectRes.T_BF04_Candidates[0].candidate.AID[3],  m_xSelectRes.T_BF04_Candidates[0].candidate.AID[4],  m_xSelectRes.T_BF04_Candidates[0].candidate.AID[5],  m_xSelectRes.T_BF04_Candidates[0].candidate.AID[6]);
                DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[0].name);
                DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[1].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[1].candidate.AID[0],  m_xSelectRes.T_BF04_Candidates[1].candidate.AID[1],  m_xSelectRes.T_BF04_Candidates[1].candidate.AID[2],  m_xSelectRes.T_BF04_Candidates[1].candidate.AID[3],  m_xSelectRes.T_BF04_Candidates[1].candidate.AID[4],  m_xSelectRes.T_BF04_Candidates[1].candidate.AID[5],  m_xSelectRes.T_BF04_Candidates[1].candidate.AID[6]);
                DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[1].name);
                DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[2].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[2].candidate.AID[0],  m_xSelectRes.T_BF04_Candidates[2].candidate.AID[1],  m_xSelectRes.T_BF04_Candidates[2].candidate.AID[2],  m_xSelectRes.T_BF04_Candidates[2].candidate.AID[3],  m_xSelectRes.T_BF04_Candidates[2].candidate.AID[4],  m_xSelectRes.T_BF04_Candidates[2].candidate.AID[5],  m_xSelectRes.T_BF04_Candidates[2].candidate.AID[6]);
                DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[2].name);
                DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[3].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[3].candidate.AID[0],  m_xSelectRes.T_BF04_Candidates[3].candidate.AID[1],  m_xSelectRes.T_BF04_Candidates[3].candidate.AID[2],  m_xSelectRes.T_BF04_Candidates[3].candidate.AID[3],  m_xSelectRes.T_BF04_Candidates[3].candidate.AID[4],  m_xSelectRes.T_BF04_Candidates[3].candidate.AID[5],  m_xSelectRes.T_BF04_Candidates[3].candidate.AID[6]);
                DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[3].name);
                DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[4].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[4].candidate.AID[0],  m_xSelectRes.T_BF04_Candidates[4].candidate.AID[1],  m_xSelectRes.T_BF04_Candidates[4].candidate.AID[2],  m_xSelectRes.T_BF04_Candidates[4].candidate.AID[3],  m_xSelectRes.T_BF04_Candidates[4].candidate.AID[4],  m_xSelectRes.T_BF04_Candidates[4].candidate.AID[5],  m_xSelectRes.T_BF04_Candidates[4].candidate.AID[6]);
                DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[4].name);
                DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[5].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[5].candidate.AID[0],  m_xSelectRes.T_BF04_Candidates[5].candidate.AID[1],  m_xSelectRes.T_BF04_Candidates[5].candidate.AID[2],  m_xSelectRes.T_BF04_Candidates[5].candidate.AID[3],  m_xSelectRes.T_BF04_Candidates[5].candidate.AID[5],  m_xSelectRes.T_BF04_Candidates[5].candidate.AID[5],  m_xSelectRes.T_BF04_Candidates[5].candidate.AID[6]);
                DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[5].name);

                if(lValidCandIndx>0)
                {
                    // start modifying the list
                	m_xEMVStartData.SEL_Data.countCommonCands = lValidCandIndx;
					  for(int jj=0; jj < lValidCandIndx; jj++)
					  {
						  m_xEMVStartData.SEL_Data.ModifiedCandidates[jj] = lValid_Candidate_list[jj];
					  }
					  m_xEMVStartData.Info_Included_Data[2] |=  INPUT_SEL_MOD_CANDLIST; //raise the flag
                }
                else if (0==lValidCandIndx)
                {
                	//no valid candidate ??
                	m_xEMVStartData.SEL_Data.countCommonCands = lValidCandIndx;

					  m_xEMVStartData.Info_Included_Data[2] |=  INPUT_SEL_MOD_CANDLIST; //raise the flag
                }
//HSHM the below is made for the demo described above so comment it as we don't need to modify the list
//                if(ii > 2)
//                {
//                  DBGF_TRACE("==> CAND LIST NOW MODIFIED");
//
//                  if(ii > 7)
//                  {
//                      m_xEMVStartData.SEL_Data.countCommonCands = 1;
//                      m_xEMVStartData.SEL_Data.ModifiedCandidates[0] = 5;
//                  }
//                  else
//                  {
//                    // start modifying the list --> Remove cand 2 and bring cand 3 to top (example)
//                      m_xEMVStartData.SEL_Data.countCommonCands = ii-1;
//                      m_xEMVStartData.SEL_Data.ModifiedCandidates[0] = 2;
//                      m_xEMVStartData.SEL_Data.ModifiedCandidates[1] = 0; // candidate 1 is skipped
//
//                    for(ii=2; ii < m_xEMVStartData.SEL_Data.countCommonCands; ii++)
//                        m_xEMVStartData.SEL_Data.ModifiedCandidates[ii] = ii+1;
//                  }
//
//                  m_xEMVStartData.Info_Included_Data[2] |=  INPUT_SEL_MOD_CANDLIST; //raise the flag
//                }
//                else
//                {
//                    m_xEMVStartData.SEL_Data.countCommonCands = ii;
//                    m_xEMVStartData.SEL_Data.ModifiedCandidates[0] = 0;
//                    m_xEMVStartData.SEL_Data.ModifiedCandidates[1] = 1;
//                }


            }
            break;
        case EMV_ADK_APP_REQ_CANDIDATE:
            DBGF_TRACE("==> REENTRANCE FOR APPLICATION SELECTION");
            // AP this copied from DEMO
              // for demo: automatically choose candidate No. 1 of the presented list
              // You should of course evaluate xSelectRes->T_BF04_Candidates, present the candidates to the customer
              // and let the customer do its selection (if the customer aborts simply do no re-enter)
              DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[0].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[0].candidate.AID[0], m_xSelectRes.T_BF04_Candidates[0].candidate.AID[1], m_xSelectRes.T_BF04_Candidates[0].candidate.AID[2], m_xSelectRes.T_BF04_Candidates[0].candidate.AID[3], m_xSelectRes.T_BF04_Candidates[0].candidate.AID[4], m_xSelectRes.T_BF04_Candidates[0].candidate.AID[5], m_xSelectRes.T_BF04_Candidates[0].candidate.AID[6]);
              DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[0].name);
              DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[1].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[1].candidate.AID[0], m_xSelectRes.T_BF04_Candidates[1].candidate.AID[1], m_xSelectRes.T_BF04_Candidates[1].candidate.AID[2], m_xSelectRes.T_BF04_Candidates[1].candidate.AID[3], m_xSelectRes.T_BF04_Candidates[1].candidate.AID[4], m_xSelectRes.T_BF04_Candidates[1].candidate.AID[5], m_xSelectRes.T_BF04_Candidates[1].candidate.AID[6]);
              DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[1].name);
              DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[2].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[2].candidate.AID[0], m_xSelectRes.T_BF04_Candidates[2].candidate.AID[1], m_xSelectRes.T_BF04_Candidates[2].candidate.AID[2], m_xSelectRes.T_BF04_Candidates[2].candidate.AID[3], m_xSelectRes.T_BF04_Candidates[2].candidate.AID[4], m_xSelectRes.T_BF04_Candidates[2].candidate.AID[5], m_xSelectRes.T_BF04_Candidates[2].candidate.AID[6]);
              DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[2].name);
              DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[3].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[3].candidate.AID[0], m_xSelectRes.T_BF04_Candidates[3].candidate.AID[1], m_xSelectRes.T_BF04_Candidates[3].candidate.AID[2], m_xSelectRes.T_BF04_Candidates[3].candidate.AID[3], m_xSelectRes.T_BF04_Candidates[3].candidate.AID[4], m_xSelectRes.T_BF04_Candidates[3].candidate.AID[5], m_xSelectRes.T_BF04_Candidates[3].candidate.AID[6]);
              DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[3].name);
              DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[4].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[4].candidate.AID[0], m_xSelectRes.T_BF04_Candidates[4].candidate.AID[1], m_xSelectRes.T_BF04_Candidates[4].candidate.AID[2], m_xSelectRes.T_BF04_Candidates[4].candidate.AID[3], m_xSelectRes.T_BF04_Candidates[4].candidate.AID[4], m_xSelectRes.T_BF04_Candidates[4].candidate.AID[5], m_xSelectRes.T_BF04_Candidates[4].candidate.AID[6]);
              DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[4].name);
              DBGF_TRACE("Candidate: Len: (%#.2x) AID: (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x) (%#.2x)", m_xSelectRes.T_BF04_Candidates[5].candidate.aidlen, m_xSelectRes.T_BF04_Candidates[5].candidate.AID[0], m_xSelectRes.T_BF04_Candidates[5].candidate.AID[1], m_xSelectRes.T_BF04_Candidates[5].candidate.AID[2], m_xSelectRes.T_BF04_Candidates[5].candidate.AID[3], m_xSelectRes.T_BF04_Candidates[5].candidate.AID[5], m_xSelectRes.T_BF04_Candidates[5].candidate.AID[5], m_xSelectRes.T_BF04_Candidates[5].candidate.AID[6]);
              DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[5].name);
            if ((cardResult = SelectApplication()) != CARD_SUCCESS)
            {
                ERROR_RETURN(cardResult);
            }
            cardResult = CARD_UNKNOWN; // To loop back, card result is reset with CARD_UNKNOWN
            break;

        case EMV_ADK_BADAPP:
            DBGF_TRACE("==> REENTRANCE WITH EMV_ADK_BADAPP");
            m_xEMVStartData.InitTXN_Buildlist = REUSE_LIST_REMOVE_AID;
            m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_BUILDLIST;  //raise the flag
            break;

        case EMV_ADK_OK:
            DBGF_TRACE("==> REENTRANCE WITH EMV_ADK_OK");
            cardResult = CARD_SUCCESS;
            break;

        case EMV_ADK_FALLBACK:
            DBGF_TRACE("==> REENTRANCE WITH EMV_ADK_FALLBACK");
            // AP in all negative cases the FinishTRX is called
            return CARD_CHIP_MSR_FALLBACK;

        case EMV_ADK_ABORT:
            DBGF_TRACE("==> REENTRANCE WITH EMV_ADK_ABORT");
            return CARD_INTERNAL_ERROR;

        case EMV_ADK_NOAPP:
            DBGF_TRACE("==> REENTRANCE WITH EMV_ADK_NOAPP");
            ERROR_RETURN(CARD_CHIP_NO_APPLICATION);

        case EMV_ADK_APP_BLOCKED:
            DBGF_TRACE("==> REENTRANCE WITH EMV_ADK_APP_BLOCKED");
            ERROR_RETURN(CARD_CHIP_APPLICATION_BLOCKED);

        case EMV_ADK_CARD_BLOCKED:
            DBGF_TRACE("==> REENTRANCE WITH EMV_ADK_CARD_BLOCKED");
        	ERROR_RETURN(CARD_BLOCKED);

        default:
            DBGF_TRACE("==> REENTRANCE WITH other %d", info);
            if (EMV_CT_SmartDetect(m_ReaderId) != EMV_ADK_SMART_STATUS_OK)
            {
                DBGF_TRACE("Card is not inserted");
                ERROR_RETURN(CARD_REMOVED_ERROR);
            }

            cardResult = CARD_INTERNAL_ERROR;
            ERROR_RETURN(cardResult);
        }
    } while (cardResult == CARD_UNKNOWN);

    if (cardResult != CARD_SUCCESS)
    {
        DBGF_TRACE("CardResult fail [%d]", cardResult);
        ERROR_RETURN(cardResult);
    }

    // ******************************************************************************************
    /* Step 2: Performing EMV transaction */
    // ******************************************************************************************

    // AP here EMV_Setup_TXN_CT_Data called and some fields in xEMVTransRes are getting updated
    // but we are doing it in continue transaction

    // Retrieve Application Details
    EMV_CT_GetAppliData(EMV_ADK_READ_AID, &m_xSelectRes.T_DF04_Aidselected, &m_xAppliData);
//    m_xAppliData.App_FlowCap[0] |= FORCE_ACCEPTANCE;    // additionally activate "Force Risk management" for this AID in this transaction (legacy parameter, it is mandatory in EMV specs in the meantime anyhow)
//
//    //xAppliData.App_FlowCap[2] |= AMOUNT_CONFIRM_ON_SIGNATURE; // amount confirm on signature
//    m_xAppliData.Info_Included_Data[2] |= EMV_CT_INPUT_APL_FLOW_CAPS;    // set flag that this parameter is changed (if more flags are raised, all the other params will be rest as well, not necessary, even it will not do any harm here because we just read the current config a couple of lines above ...)
//
//    m_xAppliData.App_TermTyp=EMV_ADK_TT_ATTENDED_OFFL_ONLY;
//
//    m_xAppliData.Info_Included_Data[3] |= EMV_CT_INPUT_APL_TRM_TYPE;
//	EMV_ADK_INFO res= EMV_CT_SetAppliData(EMV_ADK_TEMP_UPDATE, NULL, (EMV_CT_APPLIDATA_TYPE*) &m_xAppliData);
//	DBGF_TRACE("before continue offline EMV_CT_SetAppliData ret [%d]", res);
    // Account Selection
    cardResult = SelectAccount();
    if (cardResult)
    {
        DBGF_TRACE("Select Account CardResult fail [%d]", cardResult);
        ERROR_RETURN(cardResult);
    }

    /**
     * Read records
     */
    // Read Application record using EMV_CT_ContinueOffline

    DBGF_TRACE("Reading Record");

    // start EMV-payment
    // do the transaction in several substeps
    m_xEMVTransType.TxnSteps[0] = RETURN_AFTER_READ_RECORD | RETURN_AFTER_DATA_AUTH | RETURN_FOR_CVM_FINISH | RETURN_FOR_CVM_PROCESS | RETURN_AFTER_RISK_MANGEMENT;
    m_xEMVTransType.TxnSteps[1] = 0;
    m_xEMVTransType.TxnSteps[2] = MS_RETURN_CALLBACKS;  // all callbacks disabled
    m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;  //raise the flag


// AP - we dont have merchants yet. lets keep it away yet
//    // Merchant Category Code
//    std::string data;
//    if (m_CardContainer->GetDataString(TAG_MER_CATEGORY_CODE, data) == transaction::TAG_FOUND)
//    {
//        stringstream strm;
//        std::string bcdStr;
//
//        strm << std::setw(4) << std::setfill('0') << std::right << data;
//        utility::bcd::string_to_bcd(strm.str(), bcdStr, 2);
//        std::memcpy(m_xAppliData.BrKey, bcdStr.c_str(), 2);
//        m_xAppliData.Info_Included_Data[0] |= EMV_CT_INPUT_APL_MERCHANT_CATCODE;
//
//        DBGF_TRACE("Merchant Category Code [%s]", data.c_str());
//        EMV_CT_SetAppliData(EMV_ADK_TEMP_UPDATE, NULL, (EMV_CT_APPLIDATA_TYPE*) &m_xAppliData);
//    }


    info = EMV_CT_ContinueOffline(&m_xEMVTransType, &m_xTrxRec.xEMVTransRes);

    m_xTrxRec.eEMVInfo = info;
    DBGF_TRACE("ReadRecord ret %d", info);

    switch (info)
    {
    case EMV_ADK_APP_REQ_READREC:
        if ((cardResult = ReadApplicationData()) != CARD_SUCCESS)
        {
            DBGF_TRACE("Read Application Data failed");
            ERROR_RETURN(cardResult);
        }
        break;

    case EMV_ADK_FALLBACK:
        return CARD_CHIP_MSR_FALLBACK;

    default:
        ERROR_RETURN(CARD_INTERNAL_ERROR);
    }
    UpdateEmvData(m_xTrxRec.xEMVTransRes); //DCC
    m_CardContainer->SetDataInt(TAG_CARD_ENTRY_MODE, CONTACT);







    //Carrefour

    int isCarrefour =0;
    m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
	if(isCarrefour == 1){
		unsigned long requestedTags=TAG_9F07_APP_USAGE_CONTROL;
		unsigned char tlvBuffer[100];
		memset(tlvBuffer,0,sizeof(tlvBuffer));
		unsigned short len=0;
		EMV_ADK_INFO  infOut = EMV_CT_fetchTxnTags(EMV_ADK_FETCHTAGS_NO_EMPTY,&requestedTags,1,tlvBuffer,sizeof(tlvBuffer),&len);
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
		infOut = EMV_CT_fetchTxnTags(EMV_ADK_FETCHTAGS_NO_EMPTY,&requestedTags,1,tlvBuffer,sizeof(tlvBuffer),&len);
	    if(infOut ==EMV_ADK_OK){

		DBGF_TRACE("CarrefourLog Found 50");
		utility::util::printHexLog(tlvBuffer,sizeof(tlvBuffer));
		m_CardContainer->SetDataBinary(TAG_CARD_50, sizeof(tlvBuffer),
				  (const char *) &tlvBuffer);
	  }else{
		DBGF_TRACE("CarrefourLog Coudn't Find  50");
	  }
	}
    //////////////////////////////////////


    return CARD_SUCCESS;
}

int EMVCTCardTransaction::ContinueCardTransaction()
{
	demoPinParams();//--HSHM--
    EMV_ADK_INFO info = EMV_ADK_OK;
    long txnInfo = 0;
    DBGF_TRACE("continueCardTransaction called");

    if (!m_IsInitialized)
    {
        DBGF_TRACE("EMV Framework is not initialized");
        ERROR_RETURN(CARD_CT_FRAMEWORK_INIT_FAILED);
    }

    //--HSHM--071117-- make sure that the container is already set
	if(m_CardContainer==NULL)
	{
	DBGF_TRACE("EMV m_CardContainer is not initialized");
	ERROR_RETURN(CARD_CT_FRAMEWORK_INIT_FAILED);
	}
    if ((info = EMV_CT_SmartDetect(m_ReaderId)) != EMV_ADK_SMART_STATUS_OK)
    {
        DBGF_TRACE("Card is not inserted");
        ERROR_RETURN(CARD_REMOVED_ERROR);
    }

    // lets comment as for now. Sample seems not having it
    SetupContinueCTData();

    info = EMV_ADK_OK;

    // start EMV-payment
    // do the transaction in several substeps

    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    if(txnInfo&TXN_INFO_COMPLETED_OFFLINE)
    {
    	m_xEMVTransType.TxnSteps[0] &=~( RETURN_AFTER_READ_RECORD | RETURN_AFTER_DATA_AUTH | RETURN_FOR_CVM_FINISH | RETURN_FOR_CVM_PROCESS /*| RETURN_AFTER_RISK_MANGEMENT*/);

    }else
    {
        m_xEMVTransType.TxnSteps[0] = RETURN_AFTER_READ_RECORD | RETURN_AFTER_DATA_AUTH | RETURN_FOR_CVM_FINISH | RETURN_FOR_CVM_PROCESS | RETURN_AFTER_RISK_MANGEMENT;
    }
    m_xEMVTransType.TxnSteps[1] = 0;
    m_xEMVTransType.TxnSteps[2] |= MS_RETURN_CALLBACKS;  // all callbacks disabled
    m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;  //raise the flag




    int cardResult = CARD_UNKNOWN;

    do
    {
        info = EMV_CT_ContinueOffline(&m_xEMVTransType, &m_xTrxRec.xEMVTransRes);
        DBGF_TRACE("EMV_CT_ContinueOffline ret [%d]", info);

        switch (info)
        {

        case EMV_ADK_APP_REQ_READREC:
            DBGF_TRACE("==> REENTRANCE READ RECORDS");
            break;
        case EMV_ADK_APP_REQ_DATAAUTH:
            DBGF_TRACE("==> REENTRANCE DATA AUTH");
            // you may change parameters here, e.g. xEMVTransType or even AID data (see EMV_CT_SetAppliData(TEMP_UPDATE, NULL, (EMV_CT_APPLIDATA_TYPE*)&xAppliData) above)
            // do not forget to set the flags accordingly
            break;

        case EMV_ADK_APP_REQ_CVM_END:
            DBGF_TRACE("==> REENTRANCE CVM");
			// you may change parameters here, e.g. xEMVTransType or even AID data (see EMV_CT_SetAppliData(TEMP_UPDATE, NULL, (EMV_CT_APPLIDATA_TYPE*)&xAppliData) above)
            // do not forget to set the flags accordingly
            break;

        case EMV_ADK_APP_REQ_RISK_MAN:
        {
            DBGF_TRACE("==> REENTRANCE RISK MANAGEMENT");
            // you may change parameters here, e.g. xEMVTransType or even AID data (see EMV_CT_SetAppliData(TEMP_UPDATE, NULL, (EMV_CT_APPLIDATA_TYPE*)&xAppliData) above)
            // do not forget to set the flags accordingly

            int isDCC =0;
		    m_CardContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);

		    int isCarrefour =0;
		    m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
		    if(isCarrefour == 1){
				 if(isDCC ==1)
				{

					stringstream strm;
					std::string bcdAmt;
					common::Amount autheriseAmt;

					m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, autheriseAmt);
					strm << setfill('0') << setw(12) << autheriseAmt.GetValue();
					utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);

					memcpy((unsigned char*)m_xEMVTransType.TXN_Data.Amount, bcdAmt.c_str(), 6);  // amount
					m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_AMOUNT;  //raise the flag


					stringstream sstream;
					std::string cCode;
					std::string currencyCode = "";
					m_CardContainer->GetDataString(TAG_TXN_DCC_CURRENCY_CODE, currencyCode);

					sstream << setfill('0') << setw(4) <<currencyCode;
					//utility::ascii2bin((unsigned char*)cCode.c_str(),(unsigned char*)sstream.str().c_str(),3);
					utility::bcd::string_to_bcd(sstream.str(), cCode, 4);
					memcpy((unsigned char*)m_xEMVTransType.TXN_Data.CurrencyTrans, cCode.c_str(), 2);  // Currency Code

					unsigned char tlvBuffer[5];
					memset(tlvBuffer,0,sizeof(tlvBuffer));

					tlvBuffer[0]= 0x5F;
					tlvBuffer[1]= 0x2A;
					tlvBuffer[2]= 0x02;
					tlvBuffer[3]= m_xEMVTransType.TXN_Data.CurrencyTrans[0];
					tlvBuffer[4]= m_xEMVTransType.TXN_Data.CurrencyTrans[1];

					EMV_CT_updateTxnTags(TAG_5F2A_TRANS_CURRENCY,tlvBuffer,sizeof(tlvBuffer));

					m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_AMOUNT_CURRENCY;  //raise the flag
				}

			}else{

	            if(isDCC ==1){
	            	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();//getAcquirer();
					if (acquirer == NULL) {
						m_CardContainer->SetDataInt(TAG_TXN_IS_DCC, 0);
					}else{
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
							stringstream strm;
							std::string bcdAmt;
							strm << setfill('0') << setw(12) << dccAmount.GetValue();
							utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);
							memcpy((unsigned char*)m_xEMVTransType.TXN_Data.Amount, bcdAmt.c_str(), 6);  // amount
							m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_AMOUNT;  //raise the flag



							stringstream sstream;
							std::string cCode;
							std::string currencyCode = "";
							m_CardContainer->GetDataString(TAG_TXN_DCC_CURRENCY_CODE, currencyCode);

							sstream << setfill('0') << setw(4) <<currencyCode;
							//utility::ascii2bin((unsigned char*)cCode.c_str(),(unsigned char*)sstream.str().c_str(),3);
							utility::bcd::string_to_bcd(sstream.str(), cCode, 4);
							memcpy((unsigned char*)m_xEMVTransType.TXN_Data.CurrencyTrans, cCode.c_str(), 2);  // Currency Code

							unsigned char tlvBuffer[5];
							memset(tlvBuffer,0,sizeof(tlvBuffer));

							tlvBuffer[0]= 0x5F;
							tlvBuffer[1]= 0x2A;
							tlvBuffer[2]= 0x02;
							tlvBuffer[3]= m_xEMVTransType.TXN_Data.CurrencyTrans[0];
							tlvBuffer[4]= m_xEMVTransType.TXN_Data.CurrencyTrans[1];

							EMV_CT_updateTxnTags(TAG_5F2A_TRANS_CURRENCY,tlvBuffer,sizeof(tlvBuffer));

							m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_AMOUNT_CURRENCY;  //raise the flag

							std::string decimal="",decimalBCD="";
							m_CardContainer->GetDataString(TAG_TXN_DCC_DECIMAL, decimal);

							m_xEMVTransType.TXN_Data.ExpTrans = std::stoi(decimal);
							unsigned char tlvBuffer2[4];
							memset(tlvBuffer2,0,sizeof(tlvBuffer2));

							tlvBuffer2[0]= 0x5F;
							tlvBuffer2[1]= 0x36;
							tlvBuffer2[2]= 0x01;
							tlvBuffer2[3]= m_xEMVTransType.TXN_Data.ExpTrans;

							EMV_CT_updateTxnTags(TAG_5F36_TRANS_CURRENCY_EXP,tlvBuffer2,sizeof(tlvBuffer2));

							m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_CUREXPONENT;  //raise the flag

						}else if(result== 2){
							m_CardContainer->SetDataInt(TAG_TXN_IS_DCC, 0);
							isDCC =0;
						}else{
							 DBGF_TRACE("Cancel DCC");
							 ERROR_RETURN(CARD_REMOVED_ERROR);
						}
					}
	            }

	            if(isDCC ==0)
	            {
					stringstream sstream;
					std::string cCode;
					std::string currencyCode = "";

					AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_CODE,currencyCode);
					sstream << setfill('0') << setw(4) <<currencyCode;

					utility::bcd::string_to_bcd(sstream.str(), cCode, 4);
					memcpy((unsigned char*)m_xEMVTransType.TXN_Data.CurrencyTrans, cCode.c_str(), 2);  // Currency Code

					unsigned char tlvBuffer[5];
					memset(tlvBuffer,0,sizeof(tlvBuffer));

					tlvBuffer[0]= 0x5F;
					tlvBuffer[1]= 0x2A;
					tlvBuffer[2]= 0x02;
					tlvBuffer[3]= m_xEMVTransType.TXN_Data.CurrencyTrans[0];
					tlvBuffer[4]= m_xEMVTransType.TXN_Data.CurrencyTrans[1];

					EMV_CT_updateTxnTags(TAG_5F2A_TRANS_CURRENCY,tlvBuffer,sizeof(tlvBuffer));

					m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_AMOUNT_CURRENCY;  //raise the flag

					std::string decimal="",decimalBCD="";
					AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_DECIMALS,decimal);

					m_xEMVTransType.TXN_Data.ExpTrans = std::stoi(decimal);
					unsigned char tlvBuffer2[4];
					memset(tlvBuffer2,0,sizeof(tlvBuffer2));

					tlvBuffer2[0]= 0x5F;
					tlvBuffer2[1]= 0x36;
					tlvBuffer2[2]= 0x01;
					tlvBuffer2[3]= m_xEMVTransType.TXN_Data.ExpTrans;

					EMV_CT_updateTxnTags(TAG_5F36_TRANS_CURRENCY_EXP,tlvBuffer2,sizeof(tlvBuffer2));

					m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_CUREXPONENT;  //raise the flag
				}
			}
        }
            break;
        /**
         * Re-Entrant Points
         * EMV_ADK_APP_REQ_ONL_PIN
         * EMV_ADK_APP_REQ_OFL_PIN
         * EMV_ADK_APP_REQ_PLAIN_PIN
         */
        case EMV_ADK_APP_REQ_ONL_PIN:
            DBGF_TRACE("==> REENTRANCE ONLINE PIN");
            if ((cardResult = GetOnlinePin()) != CARD_SUCCESS)
            {
                DBGF_TRACE("Online PIN Entry failed");
                ERROR_RETURN(cardResult);
            }
            cardResult = CARD_UNKNOWN; // To loop back, card result is reset with CARD_UNKNOWN
            break;

        case EMV_ADK_APP_REQ_CUST_CVM:
            DBGF_TRACE("==> REENTRANCE CUSTOM CVM");
            ERROR_RETURN(CARD_INTERNAL_ERROR);
            break;
        case EMV_ADK_APP_REQ_OFL_PIN:
            DBGF_TRACE("==> REENTRANCE OFFLINE PIN");
            if ((cardResult = GetOfflinePin()) != CARD_SUCCESS)
            {
                DBGF_TRACE("Enciphered Offline PIN Entry failed");
              //  ERROR_RETURN(cardResult);//--HSHM--110917-- comment as it should proceed with the next methods in CVM
            }
            cardResult = CARD_UNKNOWN; // To loop back, card result is reset with CARD_UNKNOWN
            break;

        case EMV_ADK_APP_REQ_PLAIN_PIN:
            DBGF_TRACE("==> REENTRANCE PLAIN PIN");
            if ((cardResult = GetOfflinePin()) != CARD_SUCCESS)
            {
                DBGF_TRACE("Plain Offline PIN Entry failed");
                //ERROR_RETURN(cardResult);//--HSHM--110917-- comment as it should proceed with the next methods in CVM
            }
            cardResult = CARD_UNKNOWN; // To loop back, card result is reset with CARD_UNKNOWN
            break;

        /**
         * Successful scenario
         * EMV_ADK_ARQC EMV_ADK_TC
         * EMV_ADK_OK
         */
        case EMV_ADK_TC:
        {
            DBGF_TRACE("==> REENTRANCE EMV_ADK_TC");
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
           // txnInfo |= (TXN_INFO_CARD_APPROVED_Y1 | TXN_INFO_COMPLETED_OFFLINE | TXN_INFO_ADVICE);
            m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
           // m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
            m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
            cardResult = CARD_DECLINED;//CARD_SUCCESS;
            m_EmvStatus = info;
            break;
        }
        case EMV_ADK_ARQC:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_ARQC");

        case EMV_ADK_OK:
        {
            DBGF_TRACE("==> REENTRANCE EMV_ADK_OK");
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
            if (txnInfo & TXN_INFO_EARLY_EMV)
            {
            	 DBGF_TRACE("txnInfo & TXN_INFO_EARLY_EMV");
                if ((txnInfo & TXN_INFO_CVM_ONLINE_PIN) && (cardResult = GetOnlinePin()) != CARD_SUCCESS)
                {
                    DBGF_TRACE("Online PIN Entry failed");
                    ERROR_RETURN(cardResult);
                }
                // ADK will populate the CVM bit irrespective of GEN AC result; As a temp fix, CVM bits are reset
                // For early EMV, Ignoring the CVM bits
                m_xTrxRec.xEMVTransRes.StatusInfo &= ~(EMV_ADK_SI_SIGNATURE_REQUIRED | EMV_ADK_SI_ONLINE_PIN_REQUIRED);
            }

            m_EmvStatus = info;
            cardResult = CARD_SUCCESS;
            break;
        }

        /**
         * Erroneous scenario
         */
        case EMV_ADK_FALLBACK:  // perform fallback to magstripe
        {
            DBGF_TRACE("==> REENTRANCE EMV_ADK_FALLBACK");
            cardResult = CARD_CHIP_MSR_FALLBACK; //TODO [kasi]: change to success and handle this scenario at continueTxnOffline fn
            break;
        }

        //case EMV_ADK_AAC, #EMV_ADK_AAR, #EMV_ADK_INTERNAL, #EMV_ADK_PARAM, #EMV_ADK_CARDERR, #EMV_ADK_BADAPP, #EMV_ADK_ABORT, #EMV_ADK_CVM
        case EMV_ADK_AAC:
        {
            DBGF_TRACE("==> REENTRANCE EMV_ADK_AAC");
            long appSuggestion = 0L;

            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
            m_CardContainer->GetDataLong(TAG_TXN_APPL_SUGGESTION, appSuggestion);

            if (appSuggestion & TXN_INFO_REQUEST_AAC)
            {
                if ((txnInfo & TXN_INFO_CVM_ONLINE_PIN) && (cardResult = GetOnlinePin()) != CARD_SUCCESS)
                {
                    DBGF_TRACE("Online PIN Entry failed");
                    ERROR_RETURN(cardResult);
                }

                // ADK will populate the CVM bit irrespective of GEN AC result; As a temp fix, CVM bits are reset
                // For early EMV, Ignoring the CVM bits
                m_xTrxRec.xEMVTransRes.StatusInfo &= ~(EMV_ADK_SI_SIGNATURE_REQUIRED | EMV_ADK_SI_ONLINE_PIN_REQUIRED);
            }
            else
            {
            		std::string strTVR;
            		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
            		std::string strPrintVal;

            		std::string strTSI;

					tagStat = m_CardContainer->GetDataString(TAG_CARD_9B_TSI, strTSI);
					if(tagStat == transaction::TAG_FOUND)
					{
						DBGF_TRACE("Printing TSI ");
						strPrintVal = utility::bytes_to_hex((const unsigned char *)strTSI.c_str(), strTSI.length());
						utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());

					}

            		tagStat = m_CardContainer->GetDataString(TAG_CARD_95_TVR, strTVR);
            		if(tagStat == transaction::TAG_FOUND)
            		{
            			DBGF_TRACE("Printing TVR ");
            			strPrintVal = utility::bytes_to_hex((const unsigned char *)strTVR.c_str(), strTVR.length());
            			utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());
            		}

                txnInfo |= (TXN_INFO_CARD_DECLINED_Z1 | TXN_INFO_COMPLETED_OFFLINE);
                m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);

                m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
                ERROR_RETURN(CARD_DECLINED);//--HSHM--130917--
            }

            DBGF_TRACE("1st GEN Result :%d txnInfo:%d", info,txnInfo);
            m_EmvStatus = info;
            cardResult = CARD_SUCCESS;
            break;
        }

        case EMV_ADK_AAR:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_AAR");
        case EMV_ADK_INTERNAL:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_INTERNAL");
        case EMV_ADK_PARAM:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_PARAM");
        case EMV_ADK_CARDERR:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_CARDERR");
        case EMV_ADK_BADAPP:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_BADAPP");
        case EMV_ADK_ABORT:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_BADAPP");
        case EMV_ADK_CVM:
            DBGF_TRACE("==> REENTRANCE EMV_ADK_CVM");
        case EMV_ADK_CARDERR_FORMAT:
        {
            DBGF_TRACE("==> REENTRANCE EMV_ADK_CARDERR_FORMAT");
            if(EMV_CT_SmartDetect(m_ReaderId) != EMV_ADK_SMART_STATUS_OK)
                ERROR_RETURN(CARD_REMOVED_ERROR);
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
            txnInfo |= (TXN_INFO_CARD_INTERNAL_ERROR | TXN_INFO_COMPLETED_OFFLINE);
            m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
            m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

            DBGF_TRACE("Internal Error %d", info);
            m_EmvStatus = info;
            ERROR_RETURN(CARD_INTERNAL_ERROR);
        }

        default:
            DBGF_TRACE("==> REENTRANCE default");
            if(EMV_CT_SmartDetect(m_ReaderId) != EMV_ADK_SMART_STATUS_OK)
                ERROR_RETURN(CARD_REMOVED_ERROR);
            if ((info >= EMV_ADK_APP_REQ_START) && (info <= EMV_ADK_APP_REQ_END))
            {
                DBGF_TRACE("Unhandled state %d", info);
                break;
            }
            else
            {
                DBGF_TRACE("Unhandled Error %d", info);
                ERROR_RETURN(CARD_INTERNAL_ERROR);
            }

        }
    } while (cardResult == CARD_UNKNOWN);

    UpdateEmvData(m_xTrxRec.xEMVTransRes, First_Gen_AC);
    return cardResult;
}

int EMVCTCardTransaction::CompleteCardTransaction()
{
    EMV_ADK_INFO info = EMV_ADK_OK;
    long txnInfo = 0;
    DBGF_TRACE("completeCardTransaction called");

    if (!m_IsInitialized)
    {
        DBGF_TRACE("EMV Framework is not initialized");
        m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::UNKNOWN);

        m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

        if(txnInfo & TXN_INFO_HOST_APPROVED)
        {
        	txnInfo |=  TXN_INFO_REVERSAL;
        	m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
        	//m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

        	std::string statusAdditionalText=tr2(UI_STR_RCPT_CARD_DECLINED_Z3);//"Z3- Offline Declined";

			m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,statusAdditionalText);//aelshal to
			m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,statusAdditionalText);
			m_CardContainer->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
        }


        vdEndTransaction("END transaction", 0, true);
        ERROR_RETURN(CARD_CT_FRAMEWORK_INIT_FAILED);
        // TODO SET REVERSAL
    }

    //--HSHM--071117-- make sure that the container is already set
	if(m_CardContainer==NULL)
	{
		DBGF_TRACE("EMV m_CardContainer is not initialized");
		vdEndTransaction("END transaction", 0, true);
		ERROR_RETURN(CARD_CT_FRAMEWORK_INIT_FAILED);
	}
    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    if (txnInfo & TXN_INFO_EARLY_EMV)
    {
        DBGF_TRACE("Card decision is taken already; For Early EMV it is declined [%u]", txnInfo);
        vdEndTransaction("END transaction", 0, true);
        return CARD_SUCCESS;
    }

    if ((info = EMV_CT_SmartDetect(m_ReaderId)) != EMV_ADK_SMART_STATUS_OK)
    {

    	// TODO SET REVERSAL
        DBGF_TRACE("Card is not inserted");
        m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::UNKNOWN);

        m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

		if(txnInfo & TXN_INFO_HOST_APPROVED)
		{
			txnInfo |=  TXN_INFO_REVERSAL;
			m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
			//m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

			std::string statusAdditionalText=tr2(UI_STR_RCPT_CARD_DECLINED_Z3);//"Z3- Offline Declined";

			m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,statusAdditionalText);//aelshal to
			m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,statusAdditionalText);
			m_CardContainer->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		}


        vdEndTransaction("END transaction", 0, true);


		//std::string statusAdditionalText=tr2(UI_STR_RCPT_CARD_DECLINED_Z3);//"Z3- Offline Declined";

		//m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,statusAdditionalText);
		//m_CardContainer->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
//-- moved to financialTransactionreceipt class
//		   std::string ReceiptStatusTXT=tr(UI_STR_TRAN_DECLINED);
//		   Translation::setLocale(1);
//		   ReceiptStatusTXT+="\r\n";
//		   ReceiptStatusTXT+=tr(UI_STR_TRAN_DECLINED);
//		   Translation::setLocale(0);
//		  m_CardContainer->SetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, ReceiptStatusTXT);
        ERROR_RETURN(CARD_REMOVED_ERROR);
    }

    if (m_EmvStatus != EMV_ADK_ARQC)
    {
        DBGF_TRACE("Does not deserve 2nd GEN AC");
        vdEndTransaction("END transaction", 0, true);
        ERROR_RETURN(CARD_SUCCESS);
    }

    UpdateHostResponse();

    info = EMV_ADK_OK;
    DBGF_TRACE("Calling EMV_CT_ContinueOnline");

    memset((void*) &m_xTrxRec.xEMVTransRes, 0, sizeof(m_xTrxRec.xEMVTransRes));

    info = EMV_CT_ContinueOnline(&m_xEMVOnlineType, &m_xTrxRec.xEMVTransRes);

    m_EmvStatus = info;
    int cardResult = CARD_UNKNOWN;
    switch (info)
    {
    // #EMV_ADK_TC, #EMV_ADK_AAC, #EMV_ADK_ABORT, #EMV_ADK_ONLINE_PIN_RETRY, #EMV_ADK_CVM, #EMV_ADK_INTERNAL, #EMV_ADK_PARAM, #EMV_ADK_CARDERR, #EMV_ADK_BADAPP
    /**
     * Successful scenario
     */
    case EMV_ADK_TC:
      //  DBGF_TRACE("Txn Approved");
        m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
        //txnInfo |= TXN_INFO_CARD_APPROVED_Y3;

        //Eid --> checking if host declined txn
        if(txnInfo & TXN_INFO_HOST_DECLINED)
        {
        	txnInfo |= TXN_INFO_CARD_DECLINED_Z3;
            m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
            cardResult = CARD_DECLINED;

        }
        else
        {
        	txnInfo |= TXN_INFO_CARD_APPROVED_Y3;
        	 m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
        	 cardResult = CARD_SUCCESS;
        }

        m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
        //cardResult = CARD_SUCCESS;
        break;

    /**
     * Erroneous scenario
     */
    case EMV_ADK_AAC:
        DBGF_TRACE("Txn Declined %d", m_xTrxRec.xEMVTransRes.T_DF63_DisplayText);

        m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

        if(txnInfo & TXN_INFO_HOST_APPROVED)
        {
            txnInfo |=  TXN_INFO_REVERSAL;

    		std::string statusAdditionalText=tr2(UI_STR_RCPT_CARD_DECLINED_Z3);//"Z3- Offline Declined";

    		m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,statusAdditionalText);//aelshal to
    		m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,statusAdditionalText);
    		m_CardContainer->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
    		//-- moved to financialTransactionreceipt class
// 		   std::string ReceiptStatusTXT=tr(UI_STR_TRAN_DECLINED);
// 		   Translation::setLocale(1);
// 		   ReceiptStatusTXT+="\r\n";
// 		   ReceiptStatusTXT+=tr(UI_STR_TRAN_DECLINED);
// 		   Translation::setLocale(0);
// 		  m_CardContainer->SetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, ReceiptStatusTXT);
        }
        txnInfo |= TXN_INFO_CARD_DECLINED_Z3;
        m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
        m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
        cardResult = CARD_DECLINED;
        break;

    case EMV_ADK_ABORT:
    case EMV_ADK_CVM:
    case EMV_ADK_INTERNAL:
    case EMV_ADK_PARAM:
    case EMV_ADK_CARDERR:
    case EMV_ADK_BADAPP:
    default:
        if(EMV_CT_SmartDetect(m_ReaderId) != EMV_ADK_SMART_STATUS_OK)
        {
        	// TODO SET REVERSAL
            m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::UNKNOWN);

            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

			if(txnInfo & TXN_INFO_HOST_APPROVED)
			{
				txnInfo |=  TXN_INFO_REVERSAL;
				m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
				//m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

				std::string statusAdditionalText=tr2(UI_STR_RCPT_CARD_DECLINED_Z3);//"Z3- Offline Declined";

				m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,statusAdditionalText);//aelshal to
				m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,statusAdditionalText);
				m_CardContainer->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
			}



            ERROR_RETURN(CARD_REMOVED_ERROR);
        }
        // TODO SET REVERSAL
        DBGF_TRACE("Internal Error %d - %d", info, m_xTrxRec.xEMVTransRes.T_DF63_DisplayText);
        m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

        if(txnInfo & TXN_INFO_HOST_APPROVED)
		{
			txnInfo |=  TXN_INFO_REVERSAL;
			m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
			//m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

			std::string statusAdditionalText=tr2(UI_STR_RCPT_CARD_DECLINED_Z3);//"Z3- Offline Declined";

			m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,statusAdditionalText);//aelshal to
			m_CardContainer->SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,statusAdditionalText);
			m_CardContainer->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		}


        txnInfo |= (TXN_INFO_CARD_INTERNAL_ERROR);
        m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
        m_CardContainer->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

        vdEndTransaction("Transaction done", 0, true);
        ERROR_RETURN(CARD_INTERNAL_ERROR);
    }


    UpdateEmvData(m_xTrxRec.xEMVTransRes, Second_Gen_AC);
    //dump emv dedug data
    /*
     * TAG_5F2A_TRANS_CURCY_CODE,TAG_9B00_TSI,TAG_4F_AID,TAG_8200_APPL_INTCHG_PROFILE,
		TAG_9500_TVR,TAG_9A_TRAN_DATE,TAG_9C00_TRAN_TYPE,
		TAG_9F02_AMT_AUTH_NUM,TAG_9F03_AMT_OTHER_NUM,TAG_9F09_TERM_VER_NUM,
		TAG_9F10_ISSUER_APP_DATA,TAG_9F1A_TERM_COUNTY_CODE,
		TAG_9F26_APPL_CRYPTOGRAM,TAG_9F27_CRYPT_INFO_DATA,
		TAG_9F33_TERM_CAP,TAG_9F34_CVM_RESULTS,TAG_9F35_TERM_TYPE,
		TAG_9F36_ATC,TAG_9F37_UNPRED_NUM,TAG_5F34_APPL_PAN_SEQNUM,TAG_5A_APPL_PAN
     */
    dumpEMVdebugData(*m_CardContainer);
	vdEndTransaction("Transaction done", 0, FALSE);
    return cardResult;
}

int EMVCTCardTransaction::ExcuteCardTransaction(int transactionId, unsigned char *inData,
        unsigned short inDataSize, unsigned char *outData, unsigned short & outDataSize)
{
    return CARD_SUCCESS;
}

int EMVCTCardTransaction::CheckCard()
{
    if (EMV_CT_SmartDetect(m_ReaderId) != EMV_ADK_SMART_STATUS_REMOVED)
    {
        return CARD_FOUND;
    }
    return CARD_SUCCESS;
}

int EMVCTCardTransaction::PromptAccount()
{
    EMV_ADK_INFO info;
//    generic::ButtonsVC accountSelectVC;

    std::string txnName = "";
    m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);

//    accountSelectVC.setStyle(generic::LIMITED_LIST_STYLE);
//    accountSelectVC.setMessage(tr(UI_STR_SELECT_ACC_TO_USE));
//
//    accountSelectVC.setTitle(txnName);
//    accountSelectVC.setHeader(tr(UI_STR_ACCOUNT_SELECT));
//
//    accountSelectVC.addButton(generic::Button(tr(UI_STR_ACCOUNT_SAVING), common::SAVINGS));
//    accountSelectVC.addButton(generic::Button(tr(UI_STR_ACCOUNT_CHEQUE), common::CHEQUE));
//    accountSelectVC.addButton(generic::Button(tr(UI_STR_ACCOUNT_CREDIT), common::CREDIT));
//
//    accountSelectVC.execute();

    // Process returns
//    if (accountSelectVC.getReturnType() != VC_EVT_RET_VALUE)
//    {
//        ERROR_RETURN(CARD_USER_ABORT);
//    }

//    generic::Button button = accountSelectVC.getSelectedButton();
    m_CardContainer->SetDataChar(TAG_TXN_ACCOUNT_TYPE, (unsigned char) /*button.Retcode*/ common::CHEQUE);
    DBGF_TRACE("BendigoFinancialFlow::execute selected account is %d", /*button.Retcode*/common::CHEQUE);
    switch (/*button.Retcode*/common::CHEQUE)
    {
        case common::SAVINGS:
            m_xEMVTransType.TXN_Data.uc_AccountType = 0x10;
            break;

        case common::CHEQUE:
            m_xEMVTransType.TXN_Data.uc_AccountType = 0x20;
            break;

        case common::CREDIT:
        default:
            m_xEMVTransType.TXN_Data.uc_AccountType = 0x30;
            break;
    }
    m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_ACCOUNT_TYPE;  //raise the flag

    return CARD_SUCCESS;
}

int EMVCTCardTransaction::SelectApplication()
{
    int i = 0;
    EMV_ADK_INFO info;
    generic::ButtonsVC applSelectVC(generic::SCROLL_LIST_STYLE);

    std::string txnName = "";
    m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);

    applSelectVC.setHeader(tr(UI_STR_SELECT_APPLICATION));
    applSelectVC.setTitle(txnName);
    //applSelectVC.setStyle(generic::PAGINATED_LIST_STYLE);
    applSelectVC.setMessage(tr(UI_STR_SELECT_APP_TO_USE));

    aidCandidateList.clear();
    for (i = 0; m_xSelectRes.T_BF04_Candidates[i].candidate.aidlen > 0; i++)
    {
        std::string applName((const char *)m_xSelectRes.T_BF04_Candidates[i].name);
        DBGF_TRACE( (char*)m_xSelectRes.T_BF04_Candidates[i].name);
        applSelectVC.addButton(generic::Button(applName, (i+1)));
        DBGF_TRACE("Available appl: %s", applName.c_str());
        aidCandidateList.push_back( std::string((const char *)m_xSelectRes.T_BF04_Candidates[i].candidate.AID, m_xSelectRes.T_BF04_Candidates[i].candidate.aidlen));
    }

    DBGF_TRACE("No of Applications %d", i);
    if(i == 0)
    {
        ERROR_RETURN(CARD_CHIP_NO_APPLICATION);
    }

    applSelectVC.execute();

    // Process returns
    if (applSelectVC.getReturnType() != VC_EVT_RET_VALUE)
    {
        DBGF_TRACE("Appl Selection failed %d", applSelectVC.getReturnType());
        if(applSelectVC.getReturnType() == VC_EVT_RET_BACK_BUTTON)
        {
            return CARD_BACKSPC_PRESSED;
        }
        else
        {
            ERROR_RETURN(CARD_USER_ABORT);
        }
    }

    generic::Button item = applSelectVC.getSelectedButton();
    DBGF_TRACE("EMVCTCardTransaction::selectCard selected application is %d", item.Retcode );

    m_xEMVStartData.InitTXN_Buildlist = REUSE_EXISTING_LIST_SEL_0 + item.Retcode - 1;
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_BUILDLIST;  //raise the flag
    return CARD_SUCCESS;
}

int EMVCTCardTransaction::ReadApplicationData()
{
    EMV_CT_TRANSRES_TYPE applData = m_xTrxRec.xEMVTransRes;
    std::string panNumber;
    std::string expiryDate;
    std::string serviceCode;
    std::string trk2;
    bool trk2Valid = false;

    if(applData.T_57_DataTrack2.tr2len > 0)
    {
        trk2 = utility::bytes_to_hex(applData.T_57_DataTrack2.tr2data, applData.T_57_DataTrack2.tr2len);
        std::string::size_type trk2Len = trk2.length();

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

    }
    if (!trk2Valid)
    {
        ERROR_RETURN(CARD_BAD_TRACK2);
    }

    std::string track2Data;
    track2Data.assign((const char *)applData.T_57_DataTrack2.tr2data, applData.T_57_DataTrack2.tr2len);
    m_CardContainer->SetDataString(TAG_CARD_EXPIRY_DATE, expiryDate);
    m_CardContainer->SetDataString(TAG_CARD_PAN, panNumber);
    m_CardContainer->SetDataString(TAG_CARD_TRACK2_DATA, trk2);
    m_CardContainer->SetDataInt(TAG_CARD_TRACK2_LENGTH, trk2.length());
    serviceCode.assign((const char *)applData.T_5F30_ServiceCode, 2);
    DBGF_TRACE("Service code [%02d%02d]", applData.T_5F30_ServiceCode[0], applData.T_5F30_ServiceCode[1]);
    m_CardContainer->SetDataString(TAG_CARD_SERVICE_CODE, serviceCode);

    return CARD_SUCCESS;
}

void EMVCTCardTransaction::UpdateEmvData(EMV_CT_TRANSRES_TYPE & transResult, GenACProcessingType genACType)
{
    std::string data;

    // Status info
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_STATUSINFO)
    {
        DBGF_TRACE("Status Info %u", transResult.StatusInfo);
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
        }
    }

    // 9F27 - CID
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_9F27_CRYPTINFO)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F27_CID, sizeof(transResult.T_9F27_CryptInfo),
                (const char *) &transResult.T_9F27_CryptInfo);
    }

    // 9F36 - ATC
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_9F36_ATC)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F36_ATC, sizeof(transResult.T_9F36_ATC),
                (const char *) transResult.T_9F36_ATC);
    }

    // 9F26 - Cryptogramm
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_9F26_CRYPTOGRAMM)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F26_CRYPTOGRAM, sizeof(transResult.T_9F26_Cryptogramm),
                (const char *) transResult.T_9F26_Cryptogramm);
    }

    // 5A - PAN
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_5A_PAN)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5A_PAN, sizeof(transResult.T_5A_PAN),
                (const char *) transResult.T_5A_PAN);
    }

    // 9f39 - pos entry mode
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_9F39_POS_ENTRY_MODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F39_POS_ENTRY_MODE, sizeof(transResult.T_9F39_POSEntryMode),
                (const char *) &transResult.T_9F39_POSEntryMode);
    }

    // 5f24 - Application expiry date
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_5F24_APPEXPDATE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F24_APPL_EXPIRY_DATE, sizeof(transResult.T_5F24_AppExpDate),
                (const char *) transResult.T_5F24_AppExpDate);
    }

    // 9f41 - Transaction count
    if (transResult.T_DF61_Info_Received_Data[0] & TRX_9F41_TRANSCOUNT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F41_TRANS_COUNT, sizeof(transResult.T_9F41_TransCount),
                (const char *) transResult.T_9F41_TransCount);
    }

    // 5f34 - pan seq no
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_5F34_PAN_SEQ_NUMBER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F34_PAN_SEQ_NO, sizeof(transResult.T_5F34_PANSequenceNo),
                (const char *) transResult.T_5F34_PANSequenceNo);
    }

    // 9f10 - Issuer Application data
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_9F10_DATAISSUER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F10_ISS_APPL_DATA, transResult.T_9F10_DataIssuer.issDataLen,
                (const char *) transResult.T_9F10_DataIssuer.issData);
    }

    // 9f37 - Random number
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_9F37_RANDOM_NUMBER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F37_RANDOM_NUMBER, sizeof(transResult.T_9F37_RandomNumber),
                (const char *) transResult.T_9F37_RandomNumber);
    }

    // TVR - 95
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_95_TVR)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_95_TVR, sizeof(transResult.T_95_TVR),
                (const char *) transResult.T_95_TVR);

        std::string strTVR;
               std::string strPrintVal;
               transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
       		tagStat = m_CardContainer->GetDataString(TAG_CARD_95_TVR, strTVR);
       		if(tagStat == transaction::TAG_FOUND)
       		{
       			DBGF_TRACE("Printing TVR SHAL");
       			strPrintVal = utility::bytes_to_hex((const unsigned char *)strTVR.c_str(), strTVR.length());
       			utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());
       			DBGF_TRACE(strPrintVal.c_str());
       		}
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
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_9A_DATE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9A_DATE, sizeof(transResult.T_9A_Date),
                (const char *) transResult.T_9A_Date);
    }

    // 9f21 - time
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_9F21_TIME)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F21_TIME, sizeof(transResult.T_9F21_Time),
                (const char *) transResult.T_9F21_Time);
    }

    // 9c - trans type
    if (transResult.T_DF61_Info_Received_Data[1] & TRX_9C_TRANSTYPE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9C_TRANS_TYPE, sizeof(transResult.T_9C_TransType),
                (const char *) &transResult.T_9C_TransType);
    }

    // 5f2a - trans currency code //DCC
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_5F2A_TRX_CURRENCY)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F2A_TRANS_CURRENCY, sizeof(transResult.T_5F2A_CurrencyTrans),
                (const char *) transResult.T_5F2A_CurrencyTrans);
    }

    // 82 - AIP
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_82_AIP)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_82_AIP, sizeof(transResult.T_82_AIP),
                (const char *) transResult.T_82_AIP);
    }

    // 9f1a - Term Country code
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_9F1A_TERM_COUNTRY_CODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F1A_TERM_COUNTRY_CODE, sizeof(transResult.T_9F1A_TermCountryCode),
                (const char *) transResult.T_9F1A_TermCountryCode);
    }

    // 9f34 - CVM Result
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_9F34_CVM_RES)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F34_CVM_RES, sizeof(transResult.T_9F34_CVM_Res),
                (const char *) transResult.T_9F34_CVM_Res);

        if ((transResult.T_9F34_CVM_Res[0] & 0x3F) != 0x3F) // 3F is meant for this value is not available. 3f - cvm is not performed; 1F - No CVM is performed
        {
            long txnInfo = 0L;
            m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

            char cvmMethod = transResult.T_9F34_CVM_Res[0] & 0x0F;
            switch (cvmMethod)
            {
                case 0x0F:// No CVM
                    txnInfo |= TXN_INFO_CVM_NO_CVM;
                    break;

                case 0x0E: // Signature
                    txnInfo |= TXN_INFO_CVM_SIGNATURE;
                    break;

                case 0x01: // Offline plain PIN
                case 0x04: // Offline enciphered PIN
                    txnInfo |= TXN_INFO_CVM_OFFLINE_PIN;
                    break;

                case 0x02: // Online PIN
                    txnInfo |= TXN_INFO_CVM_ONLINE_PIN;
                    break;

                case 0x03: // Offline plain PIN + Signature
                case 0x05: // Offline enciphered PIN + signature
                	//--HSHM-- pin verified by ICC -> offline pin change from TXN_INFO_CVM_ONLINE_PIN | TXN_INFO_CVM_SIGNATURE to TXN_INFO_CVM_OFFLINE_PIN | TXN_INFO_CVM_SIGNATURE
                    txnInfo |= TXN_INFO_CVM_OFFLINE_PIN | TXN_INFO_CVM_SIGNATURE;
                    break;

                default:
                    break;
            }
            m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
        }
    }

    // 9f33 - Terminal capability
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_9F33_TERMCAP)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F33_TERM_CAPABILITY, sizeof(transResult.T_9F33_TermCap),
                (const char *) transResult.T_9F33_TermCap);
    }

    // 9f35 - Terminal type
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_9F35_TERMTYP)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F35_TERM_TYPE, sizeof(transResult.T_9F35_TermTyp),
                (const char *) &transResult.T_9F35_TermTyp);
    }

    // 9f1e - Interface device serial number
    // 05082019 aelshal remove this tag in Contact cards
    /*if (transResult.T_DF61_Info_Received_Data[2] & TRX_9F1E_IFDSERIALNUMBER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F1E_IFD_NUMBER, sizeof(transResult.T_9F1E_IFDSerialNumber),
                (const char *) transResult.T_9F1E_IFDSerialNumber);
    }*/

    // 84 - Dedicated File(DF) Name
    if (transResult.T_DF61_Info_Received_Data[2] & TRX_84_DFNAME)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_84_DEDICATED_FILE_NAME,  transResult.T_84_DFName.aidlen, (const char *) transResult.T_84_DFName.AID);
    }

    // 9f09 - Terminal Application version number
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_9F09_VERNUM)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F09_VERSION_NUMBER, sizeof(transResult.T_9F09_VerNum),
                (const char *) transResult.T_9F09_VerNum);
    }

    // Issuer Script result
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_SCRIPTRESULTS)
    {
        data.clear();
        for (int i = 0; i < transResult.scriptresults.countScriptCrit; i++)
            data.append((const char *) transResult.scriptresults.ScriptCritResult[i], EMV_ADK_SCRIPT_RESULT_LEN);
        for (int i = 0; i < transResult.scriptresults.countScriptUnCrit; i++)
            data.append((const char *) transResult.scriptresults.ScriptUnCritResult[i], EMV_ADK_SCRIPT_RESULT_LEN);

        m_CardContainer->SetDataBinary(TAG_CARD_9F55_ISS_SCRIPT_RESULT, data.length(), (const char *) data.c_str());
    }

    // 9b - TSI
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_9B_TSI)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9B_TSI, sizeof(transResult.T_9B_TSI),
                (const char *) transResult.T_9B_TSI);

        std::string strTSI;
        std::string strPrintVal;
        transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
		tagStat = m_CardContainer->GetDataString(TAG_CARD_9B_TSI, strTSI);
		if(tagStat == transaction::TAG_FOUND)
		{
			DBGF_TRACE("Printing TSI SHAL");
			strPrintVal = utility::bytes_to_hex((const unsigned char *)strTSI.c_str(), strTSI.length());
			utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());
			DBGF_TRACE(strPrintVal.c_str());
		}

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
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_9F06_AID)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F06_AID, transResult.T_9F06_AID.aidlen,
                (const char *) transResult.T_9F06_AID.AID);
    }

    // df29 - Add tags
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_ADDITIONAL_TAGS)
    {
        ParseAndUpdateAddTag(transResult.Add_TXN_Tags, sizeof(transResult.Add_TXN_Tags));
    }

    // Appl Name
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_APPNAME)
    {
        m_CardContainer->SetDataString(TAG_CARD_APPL_NAME, (const char *) transResult.AppName);
    }

    // 5f25 - Appl Eff Date
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_5F25_APPEFFDATE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F25_APP_EFFECT_DATE, sizeof(transResult.T_5F25_AppEffDate),
                (const char *) transResult.T_5F25_AppEffDate);
    }

    // 5f28 - Issuer Country Code
    if (transResult.T_DF61_Info_Received_Data[3] & TRX_5F28_ISSCOUNTRYCODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F28_ISS_COUNTRY_CODE, sizeof(transResult.T_5F28_IssCountryCode),
                (const char *) transResult.T_5F28_IssCountryCode);
    }

    // 9f45 - Data Auth Code
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_9F45_DATAAUTHCODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F45_DATA_AUTH_CODE, sizeof(transResult.T_9F45_DataAuthCode),
                (const char *) transResult.T_9F45_DataAuthCode);
    }

    // 9f4c - ICC dynamic no.
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_9F4C_ICCDYNNUMBER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F4C_ICC_DYNAMIC_NO, transResult.T_9F4C_ICCDynNumber.iccRNDLen,
                (const char *) transResult.T_9F4C_ICCDynNumber.iccRND);
    }

    // df21 - TAC denial
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_TAC_DENIAL)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF21_TAC_DENIAL, sizeof(transResult.TACDenial),
                (const char *) transResult.TACDenial);
    }

    // df22 - TAC Online
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_TAC_ONLINE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF22_TAC_ONLINE, sizeof(transResult.TACOnline),
                (const char *) transResult.TACOnline);
    }

    // df23 - TAC default
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_TAC_DEFAULT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF23_TAC_DEFAULT, sizeof(transResult.TACDefault),
                (const char *) transResult.TACDefault);
    }

    // 9F0E - IAC denial
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_9F0E_IAC_DENIAL)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F0E_IAC_DENIAL, sizeof(transResult.T_9F0E_IACDenial),
                (const char *) transResult.T_9F0E_IACDenial);
    }

    // 9F0F - IAC Online
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_9F0F_IAC_ONLINE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F0F_IAC_ONLINE, sizeof(transResult.T_9F0F_IACOnline),
                (const char *) transResult.T_9F0F_IACOnline);
    }

    // 9F0D - IAC default
    if (transResult.T_DF61_Info_Received_Data[4] & TRX_9F0D_IAC_DEFAULT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F0D_IAC_DEFAULT, sizeof(transResult.T_9F0D_IACDefault),
                (const char *) transResult.T_9F0D_IACDefault);
    }

    // 9F40 - Add Term Capability
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_9F40_TERMCAP)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F40_ADD_TERM_CAPAB, sizeof(transResult.T_9F40_AddTermCap),
                (const char *) transResult.T_9F40_AddTermCap);
    }

    // 9F16 - Merchant ID
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_9F16_MERCHANT_ID)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F16_MER_ID, sizeof(transResult.T_9F16_MerchIdent),
                (const char *) transResult.T_9F16_MerchIdent);
    }

    // 5f20 - Card holder name
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_5F20_CARDHOLDER)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F20_CARD_HOLDER_NAME, transResult.T_5F20_Cardholder.crdNameLen,
                (const char *) transResult.T_5F20_Cardholder.crdName);
    }

    // 5f2d - Language preference
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_5F2D_LANG_PREFERENCE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F2D_LANG_PREFERENCE, sizeof(transResult.T_5F2D_Lang_Pref),
                (const char *) transResult.T_5F2D_Lang_Pref);
    }

    // 9f08 - ICC application version
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_9F08_ICC_APPLI_VERS_NO)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F08_ICC_APPL_VER, sizeof(transResult.T_9F08_ICC_Appli_Vers_No),
                (const char *) transResult.T_9F08_ICC_Appli_Vers_No);
    }

    // 5f36 Transaction currency exponent
    if (transResult.T_DF61_Info_Received_Data[5] & TRX_5F36_TRX_CURRENCY_EXPO)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_5F36_TXN_CURRENCY_EXPO, sizeof(transResult.T_5F36_Trx_Currency_Exp),
                (const char *) &transResult.T_5F36_Trx_Currency_Exp);
    }

    // 9f02 - Txn Amount
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_9F02_AMOUNT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F02_TXN_AMOUNT, sizeof(transResult.T_9F02_TXNAmount),
                (const char *) transResult.T_9F02_TXNAmount);
    }

    // 9f03 - Txn Add amount
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_9F03_CB_AMOUNT)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F03_TXN_ADD_AMOUNT, sizeof(transResult.T_9F03_TXNAdditionalAmount),
                (const char *) transResult.T_9F03_TXNAdditionalAmount);
    }

    // 9f53 - Merchant Category Code
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_9F53_MC_CATCODE)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_9F53_MER_CATECORY_CODE, sizeof(transResult.T_9F53_MC_CatCode),
                (const char *) transResult.T_9F53_MC_CatCode);
    }

    // DF63 - - Display Text
    if (transResult.T_DF61_Info_Received_Data[6] & TRX_DF63_DISPLAY_ID)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_DF63_DISPLAY_TEXT, sizeof(transResult.T_DF63_DisplayText),
                (const char *) &transResult.T_DF63_DisplayText);
    }

    // 8e - CVM List
    if (transResult.T_DF61_Info_Received_Data[6] & EMV_CT_TRX_8E_CVM_List)
    {
        m_CardContainer->SetDataBinary(TAG_CARD_8E_CVM_LIST, sizeof(transResult.T_8E_CVM_List),
                (const char *) transResult.T_8E_CVM_List);
    }
    //--HSHM--170917-- added for debug
    UpdateAdditionalTags();
}

void EMVCTCardTransaction::UpdateAdditionalTags()
{
    std::string schemeAddTag;
    if(m_CardContainer->GetDataBinary(TAG_CARD_SCHEME_ADD_TAG, schemeAddTag) == transaction::TAG_NOTFOUND)
    {
        return;
    }

    // Add "8F" tag for debug report
    schemeAddTag.append("\x8F");

    //TODO: Work around for ADKRA-3418. If it is fixed from ADK-EMV, following tags need to be removed.
    schemeAddTag.append("\x9F\x26");
    schemeAddTag.append("\x9F\x27");
    schemeAddTag.append("\x9F\x36");

    std::string tagTemp;
    int tagCount = 0;
    for (unsigned int i = 0; i < schemeAddTag.length(); i++)
    {
        unsigned char c = (unsigned char )schemeAddTag[i];
        tagTemp.append((const char *)&c, 1);
        if ((c & 0x1F) != 0x1F)
        {
            uint64_t tag;
            utility::bcd::hex_to_int(tagTemp, tag);
            m_xEMVTransType.TXN_Data.Additional_Result_Tags.tags[tagCount] = (unsigned short)tag;
            DBGF_TRACE("Add Tag [%u]", (unsigned short)tag);

            tagTemp.clear();
            tagCount += 1;
        }
    }

    if(tagCount)
    {
        m_xEMVTransType.TXN_Data.Additional_Result_Tags.anztag = tagCount;
        m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_ADD_TAGS;
    }
}

/**
 * Additional TLVs buffer is trimmed and zero length tags are removed
 */
void EMVCTCardTransaction::ParseAndUpdateAddTag(unsigned char *addTlv, unsigned short tlvLength)
{
    unsigned short i = 0;
    std::string tagTemp;
    std::string tlv;
    for (; (addTlv[i] != 0x00) && (i < tlvLength); )
    {
        unsigned char c = (unsigned char )addTlv[i++];
        tagTemp.append((const char *)&c, 1);
        if ((c & 0x1F) != 0x1F)
        {
            if (addTlv[i] > 0)
            {
                tlv.append(tagTemp);
                tlv.append((const char *)&addTlv[i], 1);
                tlv.append((const char *)&addTlv[i+1], addTlv[i]);

                m_CardContainer->SetDataBinary(tagTemp, addTlv[i], (const char *)&addTlv[i+1]);
            }

            i += (1 + addTlv[i]);
            tagTemp.clear();
        }
    }

    if (tlv.length())
    {
        utility::util::printHexLog((unsigned char *)tlv.c_str(), tlv.length());
        m_CardContainer->SetDataBinary(TAG_CARD_SCHEME_ADD_TLV, tlv.length(), (const char *)tlv.c_str());
    }
}

void EMVCTCardTransaction::UpdateTxnType()
{
    int txnType = common::UNDEFINED;
    m_CardContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
    switch (txnType)
    {
        case common::REFUND:
        case common::MERCHANT_DEPOSIT:
            m_xEMVStartData.TransType = EMV_ADK_TRAN_TYPE_REFUND;
            m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_TTYPE;  //raise the flag
            break;

        case common::CASH_OUT:
            m_xEMVStartData.TransType = EMV_ADK_TRAN_TYPE_CASH;
            m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_TTYPE;  //raise the flag
            break;

        case common::PURCHASE:
        default:
            m_xEMVStartData.TransType = EMV_ADK_TRAN_TYPE_GOODS_SERVICE;
            m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_TTYPE;  //raise the flag
            break;
    }
}

bool EMVCTCardTransaction::SetupTransaction()
{
    time_t t = time(0);
    struct tm *dateTime = ::localtime(&t);
    m_CardContainer->SetDateTime(TAG_TXN_DATE_TIME, *dateTime);

    // analog EMV_Setup_Basic_CT_Data from Demo

    /* all the values are hard coded for this example, only transaction amount is from the input */
    memset((unsigned char*) &m_xEMVStartData, 0x00, sizeof(EMV_CT_SELECT_TYPE));

    // starting the EMV transaction
    //2 You should add all the EMV Selection parameters (xEMVStartData->SEL_Data)
    // You should/can/might add all the transaction parameters you know already now (xEMVStartData->TXN_Data)
    // For each parameter, please raise the flag that valid data is in the field. If not raised, a default value will be used instead.
    // memcpy(xEMVStartData->Info_Included_Data, "\x00\x00\x00", 3); // Init

    // #define  INPUT_SEL_AMOUNT              0x01  ///< B1b1: @c txn amount
    // #define  INPUT_SEL_AMOUNT_CURRENCY     0x02  ///< B1b2: @c currency of txn
    // #define  INPUT_SEL_CUREXPONENT         0x04  ///< B1b3: @c currency exponent of txn
    // #define  INPUT_SEL_DATE                0x08  ///< B1b4: @c date of txn
    // #define  INPUT_SEL_TIME                0x10  ///< B1b5: @c time of txn
    // #define  INPUT_SEL_TTYPE               0x20  ///< B1b6: @c transaction type of txn
    // #define  INPUT_SEL_EXCLUDE_AID         0x40  ///< B1b7: @c AIDs to exclude for this transaction
    // #define  INPUT_SEL_BUILDLIST           0x80  ///< B1b8: @c build the candidate list or not
    /* Byte 2 */
    // #define  INPUT_SEL_FORCE_ONLINE        0x01  ///< B2b1: @c force it online (suspicious, EMVCo)
    // #define  INPUT_SEL_FORCE_ACCEPT        0x02  ///< B2b2: @c force acceptance
    // #define  INPUT_SEL_NO_PSE              0x04  ///< B2b3: @c no PSE
    // #define  INPUT_SEL_CARDCONF            0x08  ///< B2b4: @c cardholder confirmation
    // #define  INPUT_SEL_ONLINE_SWITCH       0x10  ///< B2b5: @c force it online (domestic need)
    // #define  INPUT_SEL_TXN_OPTIONS         0x20  ///< B2b6: @c transaction options
    // #define  INPUT_SEL_DOMCHIP             0x40  ///< B2b7: @c domestic chip apps included
    // #define  INPUT_SEL_FALLBACK_MSR        0x80  ///< B2b8: @c fallback msr apps included
    /* Byte 3 */
    // #define  INPUT_SEL_TXN_COUNTER         0x01  ///< B3b1: @c transaction counter
    // #define  INPUT_SEL_TXN_STEPS           0x02  ///< B3b2: @c transaction steps if interrupt needed instead of 1 step processing
    // #define  INPUT_SEL_CB_AMOUNT           0x04  ///< B3b3: @c cashback amount
    // #define  INPUT_SEL_ACCOUNT_TYPE        0x08  ///< B3b4: @c account type
    // #define  INPUT_SEL_LANGUAGE            0x10  ///< B3b5: @c language preselected
    // #define  INPUT_SEL_AMOUNT_CONF         0x20  ///< B3b6: @c amount confirmation
    // #define  INPUT_SEL_ADD_TAGS            0x40  ///< B3b7: @c additional tags to be presented in the transaction results

    // You should use the TXN_Data struct and TXNOptions in the subsequent functions (ContinueOffline) as well, just update them, once a new transaction parameter is known or valid
    m_xEMVStartData.InitTXN_Buildlist = BUILD_NEW;
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_BUILDLIST;  //raise the flag

    // Txn Type
    UpdateTxnType();

    // Application Selection Parameters
    m_xEMVStartData.SEL_Data.No_DirectorySelect = 0;
    m_xEMVStartData.Info_Included_Data[1] |= INPUT_SEL_NO_PSE;  //raise the flag

    m_xEMVStartData.SEL_Data.ucCardholderConfirmation = CARD_CONF_YES;  // cardholder confirmation possible and allowed
    m_xEMVStartData.Info_Included_Data[1] |= INPUT_SEL_CARDCONF;  //raise the flags

    m_xEMVStartData.SEL_Data.countDomesticChip = 0;
    m_xEMVStartData.SEL_Data.countFallbackMS = 0;
    // no raise --> just for demonstration: 0 is the default for these 2 parameters -->

    // Set the transaction parameters (they can be changed again or updated with the subsequent call of ContinueOffline, too)
    // set amount
    stringstream strm;
    std::string bcdAmt;
    common::Amount autheriseAmt;

    m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, autheriseAmt);
    strm << setfill('0') << setw(12) << autheriseAmt.GetValue();
    utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);
    memcpy((unsigned char*)m_xEMVStartData.TXN_Data.Amount, bcdAmt.c_str(), 6);  // amount
    m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_AMOUNT;  //raise the flag

    // Calculating Other Amount 9F03
    common::Amount otherAmt;
    bcdAmt.clear();
    strm.str(string());

    m_CardContainer->GetDataAmount(TAG_TXN_CASHBACK_AMT, otherAmt);
    strm << setfill('0') << setw(12) << otherAmt.GetValue();
    utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);
    memcpy((unsigned char*)m_xEMVStartData.TXN_Data.Cashback_Amount, bcdAmt.c_str(), 6);  // Cash Back Amount
    m_xEMVStartData.Info_Included_Data[2] |= INPUT_SEL_CB_AMOUNT;  //raise the flag

//    int txnType = common::UNDEFINED;
//    m_CardContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
//    if ((txnType == common::CASH_OUT) && ((unsigned long long)otherAmt == 0L))
//    {
//        /**
//         * ADKRA-3537
//         * For cashout txn, amount is filled as part of TAG_TXN_TOTAL_AMT and not at TAG_TXN_CASHBACK_AMT.
//         */
//        DBGF_TRACE("Tag 9F03 is set using Total amount ");
//        memcpy((unsigned char*)m_xEMVStartData.TXN_Data.Cashback_Amount, (unsigned char*)m_xEMVStartData.TXN_Data.Amount, 6);
//        m_xEMVStartData.Info_Included_Data[2] |= INPUT_SEL_CB_AMOUNT;  //raise the flag
//    }

    m_xEMVStartData.TXN_Data.Force_Online = 0;  // no force Online
    m_xEMVStartData.TXN_Data.Force_Acceptance = 0;  // no force acceptance
    m_xEMVStartData.TXN_Data.Online_Switch = 0;
    m_xEMVStartData.Info_Included_Data[1] |= INPUT_SEL_FORCE_ONLINE | INPUT_SEL_FORCE_ACCEPT | INPUT_SEL_ONLINE_SWITCH;  //raise the flags

    // this part is in Demoapp. might need to add in the app
    m_xEMVStartData.TxnOptions[0] |= EMV_CT_SELOP_CBCK_APPLI_SEL | EMV_CT_SELOP_CBCK_DOMESTIC_APPS | EMV_CT_NO_LONGEST_AID_MATCH;
    m_xEMVStartData.TxnOptions[1] |= EMV_CT_TRXOP_AMOUNT_CONF | EMV_CT_TRXOP_MULTIPLE_RANDOM_NUMBERS;
    m_xEMVStartData.TxnOptions[1] |= EMV_CT_TRXOP_PIN_BYPASS_NO_SUBSEQUENT;
    m_xEMVStartData.TxnOptions[2] |= /* EMV_CT_TRXOP_MERCHINFO_CALLBACK | EMV_CT_TRXOP_HOTLST_LOG_CALLBACK | */ EMV_CT_TRXOP_LOCAL_CHCK_CALLBACK /* | EMV_CT_TRXOP_CARDHINFO_CALLBACK */;
    //m_xEMVStartData.TxnOptions[3] |= EMV_CT_TRXOP_GET_POS_DECISION | EMV_CT_TRXOP_GET_OFFLINE_USER_PIN | EMV_CT_TRXOP_GET_ONLINE_USER_PIN | EMV_CT_TRXOP_PERFORM_SIGNATURE;
    m_xEMVStartData.Info_Included_Data[1] |=  INPUT_SEL_TXN_OPTIONS; //raise the flag

    //fixed date and time for testing (you should fetch from OS or synchronize with host in real life)
    struct tm txndateTime = {0};
    unsigned long date = 0L;
    std::string bcdData;




    int isCarrefour =0;
    m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
	if(isCarrefour == 1){
	    m_CardContainer->GetDateTime(TAG_TXN_DATE_TIME, txndateTime);
	    std::string sDate ="", sTime="";
	    m_CardContainer->GetDataString(TAG_TXN_DATE, sDate);
	    m_CardContainer->GetDataString(TAG_TXN_TIME, sTime);
	    DBGF_TRACE("Date: %s",sDate.c_str());
	    DBGF_TRACE("Time: %s",sTime.c_str());
	    //utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);

	    utility::bcd::string_to_bcd(sDate, bcdData, 3);
	    memcpy(m_xEMVStartData.TXN_Data.Date, bcdData.c_str(), 3);
	    m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_DATE;  //raise the flag

	    bcdData.clear();
	    //date = (txndateTime.tm_hour % 100) * 10000 + (txndateTime.tm_min + 1) * 100 + txndateTime.tm_sec;
	   // utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);
	    utility::bcd::string_to_bcd(sTime, bcdData, 3);
	    memcpy(m_xEMVStartData.TXN_Data.Time, bcdData.c_str(), 3);
	    m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_TIME;  //raise the flag
	}else{
		 m_CardContainer->GetDateTime(TAG_TXN_DATE_TIME, txndateTime);
		date = (txndateTime.tm_year % 100) * 10000 + (txndateTime.tm_mon + 1) * 100 + txndateTime.tm_mday;
		utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);
		memcpy(m_xEMVStartData.TXN_Data.Date, bcdData.c_str(), 3);
		m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_DATE;  //raise the flag

		bcdData.clear();
		date = (txndateTime.tm_hour % 100) * 10000 + (txndateTime.tm_min + 1) * 100 + txndateTime.tm_sec;
		utility::bcd::int_to_bcd((uint64_t)date, bcdData, 3);
		memcpy(m_xEMVStartData.TXN_Data.Time, bcdData.c_str(), 3);
		m_xEMVStartData.Info_Included_Data[0] |= INPUT_SEL_TIME;  //raise the flag
	}




//    memcpy(m_xEMVStartData.SEL_Data.ExcludeEmvAIDs[0].AID, "\xA1\x00\x00\x00\x03\x10\x10", 7);
//    m_xEMVStartData.SEL_Data.ExcludeEmvAIDs[0].aidlen = 7;
//    m_xEMVStartData.Info_Included_Data[0] |=  INPUT_SEL_EXCLUDE_AID; //raise the flag

    return true;
}

bool EMVCTCardTransaction::SetupContinueCTData()
{
    static int transCount = 0;

    long txnInfo = 0L;
    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    // fetch terminal and application data for information
    EMV_CT_GetTermData(&m_xTerminalConfig);
    EMV_CT_GetAppliData(EMV_ADK_READ_AID, &m_xSelectRes.T_DF04_Aidselected, &m_xAppliData);

    /* Byte 1 */
    // #define  INPUT_OFL_TXN_COUNTER         0x01  ///< B1b1: @c transaction counter
    // #define  INPUT_OFL_ADD_TAGS            0x02  ///< B1b2: @c additional tags to be presented in the transaction results
    // #define  INPUT_OFL_CB_AMOUNT           0x04  ///< B1b3: @c cashback amount
    // #define  INPUT_OFL_ACCOUNT_TYPE        0x08  ///< B1b4: @c account type
    // #define  INPUT_OFL_LANGUAGE            0x10  ///< B1b5: @c language preselected
    // #define  INPUT_OFL_AMOUNT_CONF         0x20  ///< B1b6: @c amount confirmation
    // #define  INPUT_OFL_TXN_OPTIONS         0x40  ///< B1b7: @c transaction options
    // #define  INPUT_OFL_TXN_STEPS           0x80  ///< B1b8: @c transaction steps if interrupt needed instead of 1 step processing
    /* Byte 2 */
    // #define  INPUT_OFL_AMOUNT              0x01  ///< B2b1: @c txn amount
    // #define  INPUT_OFL_AMOUNT_CURRENCY     0x02  ///< B2b2: @c currency of txn
    // #define  INPUT_OFL_CUREXPONENT         0x04  ///< B2b3: @c currency exponent of txn
    // #define  INPUT_OFL_DATE                0x08  ///< B2b4: @c date of txn
    // #define  INPUT_OFL_TIME                0x10  ///< B2b5: @c time of txn
    // #define  INPUT_OFL_FORCE_ONLINE        0x20  ///< B2b6: @c force it online (suspicious, EMVCo)
    // #define  INPUT_OFL_FORCE_ACCEPT        0x40  ///< B2b7: @c force acceptance
    // #define  INPUT_OFL_ONLINE_SWITCH       0x80  ///< B2b8: @c force it online (domestic need)

    ///HSHM update amounts before continue transaction
    // Set the transaction parameters (they can be changed again or updated with the subsequent call of ContinueOffline, too)
    // set amount
    stringstream strm;
    std::string bcdAmt;
    common::Amount autheriseAmt;

  //  int isDCC=0;
//	m_CardContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);
	//if(isDCC == 1){
		//}else{
		m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, autheriseAmt);
	//}

    strm << setfill('0') << setw(12) << autheriseAmt.GetValue();
    utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);
    memcpy((unsigned char*)m_xEMVTransType.TXN_Data.Amount, bcdAmt.c_str(), 6);  // amount
    m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_AMOUNT;  //raise the flag

    // Calculating Other Amount 9F03
    common::Amount otherAmt;
    bcdAmt.clear();
    strm.str(string());

    m_CardContainer->GetDataAmount(TAG_TXN_CASHBACK_AMT, otherAmt);
    strm << setfill('0') << setw(12) << otherAmt.GetValue();
    utility::bcd::string_to_bcd(strm.str(), bcdAmt, 6);
    memcpy((unsigned char*)m_xEMVTransType.TXN_Data.Cashback_Amount, bcdAmt.c_str(), 6);  // Cash Back Amount
    m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_CB_AMOUNT;  //raise the flag
////////////////////////////////

    transCount = transCount % 10000;
    transCount = (transCount == 0) ? (transCount + 1) : transCount;
    bool conv_res = utility::bcd::int_to_bcd(transCount, m_xEMVTransType.TXN_Data.TransCount,
                                             sizeof(m_xEMVTransType.TXN_Data.TransCount));
    //TODO: use rollback functionality when it is available
    m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_COUNTER;

    // account type
    // m_CardContainer->GetDataChar(TAG_CARD_CARDACCOUNT_TYPE,m_xEMVTransType.TXN_Data.uc_AccountType); //TODO //--HSHM--071117-- should it??

    // well, if not supported, you can simply skip this
    // preselected language (typical example: At ATMs (or other attended machines) you will have this preselected language already at the beginning,
    // in all other cases it is expected that the application performs language selection after final select, once the card supported languages are known.
    // If not done by the application, a default will be chosen automatically == this example
    m_xEMVTransType.TXN_Data.PreSelected_Language = EMV_ADK_LANG_NO_LANG;    // no preselected language
  //  m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_LANGUAGE;


    m_xEMVTransType.TXN_Data.Force_Online = 0;  // no force Online
    m_xEMVTransType.TXN_Data.Force_Acceptance = (txnInfo&TXN_INFO_COMPLETED_OFFLINE)? 1:0;  // no force acceptance
    m_xEMVTransType.TXN_Data.Online_Switch = 0;
   ///wrong according to info included data of EMV_CT_TRANSAC_TYPE  m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_LANGUAGE|INPUT_SEL_FORCE_ONLINE | INPUT_SEL_FORCE_ACCEPT | INPUT_SEL_ONLINE_SWITCH;  //raise the flags
    m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_LANGUAGE;
    m_xEMVTransType.Info_Included_Data[1] |= INPUT_OFL_FORCE_ONLINE | INPUT_OFL_FORCE_ACCEPT | INPUT_OFL_ONLINE_SWITCH;  //raise the flags

    UpdateAdditionalTags();
//--HSHM--071117-- comment below
//    // Remark: Any change of date, time, amount, force online ... is possible here as well
//    // Also the transaction options can be updated here, e.g. additionally activate DCC and amount confirmation here
    memcpy(m_xEMVTransType.TxnOptions, m_xEMVStartData.TxnOptions, sizeof(m_xEMVTransType.TxnOptions));
//    // add DCC callback (will be called once configured for the selected AID)
//    m_xEMVTransType.TxnOptions[1] |= EMV_CT_TRXOP_DCC_CALLBACK_ALWAYS | EMV_CT_TRXOP_DCC_CALLBACK;
//    m_xEMVTransType.TxnOptions[2] |= EMV_CT_TRXOP_LOCAL_CHCK_CALLBACK;
    m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_OPTIONS;    //raise the flag

    long appSuggestion = 0;
    m_CardContainer->GetDataLong(TAG_TXN_APPL_SUGGESTION, appSuggestion);
    if (appSuggestion & TXN_INFO_REQUEST_AAC)
    {
        m_xEMVTransType.TxnSteps[2] |= MS_DECLINE_AAC;
        m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
    }
//
//    // You even can update the AID parameter if you really need it. Well, it is not recommended because at the end of the final select the correct AID
//    // parameters from the configuration are loaded anyhow. However, once there are circumstances in the application after final select
//    // and before ContinueOffline, you can do so:
//    // !!! Valid only for this transaction, does NOT change the XML file, AID not needed because it works automatically on the currently selected AID !!!
//    // 1. modify the application parameter to be changed
//    // 2. set the flag for the changed param
//    // 3. Beam it to the framework
//    memset(m_xAppliData.Info_Included_Data, 0x00, sizeof(m_xAppliData.Info_Included_Data));
//    m_xAppliData.App_FlowCap[0] |= FORCE_RISK_MANAGEMENT|FORCE_ACCEPTANCE;    // additionally activate "Force Risk management" for this AID in this transaction (legacy parameter, it is mandatory in EMV specs in the meantime anyhow)
//
//    //xAppliData.App_FlowCap[2] |= AMOUNT_CONFIRM_ON_SIGNATURE; // amount confirm on signature
//    m_xAppliData.Info_Included_Data[2] |= EMV_CT_INPUT_APL_FLOW_CAPS;    // set flag that this parameter is changed (if more flags are raised, all the other params will be rest as well, not necessary, even it will not do any harm here because we just read the current config a couple of lines above ...)
//    memcpy(m_xAppliData.App_CountryCodeTerm, m_xTerminalConfig.TermCountryCode,
//           sizeof(m_xAppliData.App_CountryCodeTerm));
//    m_xAppliData.Info_Included_Data[2] |= EMV_CT_INPUT_APL_COUNTRY_CODE;
//
//    //  MID
//    std::string data;
//    //stringstream strm;
//
//    strm.str(std::string());
//    m_CardContainer->GetDataString(TAG_ACQ_M_MID, data);
//    strm << std::setw(15) << std::setfill('0') << std::right << data;
//    std::memcpy(m_xAppliData.MerchIdent, strm.str().c_str(), 15);
//    m_xAppliData.Info_Included_Data[1] |= EMV_CT_INPUT_APL_MERCHANT_IDENT;
//
//    // TID
//    strm.str(std::string());
//    data.clear();
//
//    m_CardContainer->GetDataString(TAG_ACQ_M_TID, data);
//    strm << std::setw(8) << std::setfill('0') << std::right << data;
//    std::memcpy(m_xAppliData.TermIdent, strm.str().c_str(), 8);
//    m_xAppliData.Info_Included_Data[0] |= EMV_CT_INPUT_APL_TID;
//
//    // Floor Limit
//    data.clear();
//    if(m_CardContainer->GetDataBinary(TAG_CARD_CONTACT_FLOOR_LIMIT, data) == transaction::TAG_FOUND)
//    {
//        std::memcpy(m_xAppliData.FloorLimit, data.c_str(), sizeof(m_xAppliData.FloorLimit));
//        m_xAppliData.Info_Included_Data[0] |= EMV_CT_INPUT_APL_FLOOR_LIMIT;
//    }
//
//    // Additional_Tags_TRM - Transaction category code
//    // TODO[kasi]: Value should be according to the Scheme table
//
//    EMV_CT_SetAppliData(EMV_ADK_TEMP_UPDATE, NULL, (EMV_CT_APPLIDATA_TYPE*) &m_xAppliData);

    return true;
}

void EMVCTCardTransaction::UpdateHostResponse()
{
    std::string hostResponseCode;
    DBGF_TRACE("Updating the host response");

    if (m_CardContainer->GetDataBinary(TAG_CARD_8A_RESP_CODE, hostResponseCode) == transaction::TAG_FOUND)
    {
    	 DBGF_TRACE("Updating the host response %s",hostResponseCode.c_str());
    	 utility::util::printHexLog((unsigned char *)hostResponseCode.c_str(), 2);
        m_xEMVOnlineType.OnlineResult = 1;
        memcpy(m_xEMVOnlineType.AuthResp, hostResponseCode.c_str(), 2);
        m_xEMVOnlineType.Info_Included_Data[0] |= (INPUT_ONL_ONLINE_RESP | INPUT_ONL_ONLINE_AC);
    }
    else
    {
        //TODO [kasi]: Y3 condition need to be handled
        m_xEMVOnlineType.OnlineResult = 0;
        m_xEMVOnlineType.Info_Included_Data[0] |= INPUT_ONL_ONLINE_RESP;
    }

    UpdateIssuerICCResponse();
}

int EMVCTCardTransaction::GetOfflinePin()
{
//    const int PIN_BYPASS_KEY_CONFIRM = 13;

    long txnInfo = 0L;
    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    //--HSHM--110918--
//    txnInfo |= TXN_INFO_CVM_OFFLINE_PIN;///shouldn't be set here as the pin may be bypassed so it is better to check the CVM result instead
//    m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);

    if (m_PinParams == 0)
    {
        DBGF_TRACE("PIN Param is null");
        ERROR_RETURN(CARD_INTERNAL_ERROR);
    }

//    EMV_CT_ENTER_PIN_TYPE pinInput = {0};
//    if (m_PinParams->PinBypassEnabled)
//    {
//        pinInput.ulBypassKey = PIN_BYPASS_KEY_CONFIRM;
//        pinInput.InfoIncludedData[0] |= EMV_CT_ENTER_PIN_BYPASS_KEY;
//    }
//
//    m_PinParams->PinHtmlName = "@" + m_PinParams->PinHtmlName;
//    pinInput.pcHtml = m_PinParams->PinHtmlName.c_str();//"@EnterOffPinMF.html";
//    pinInput.InfoIncludedData[0] |= EMV_CT_ENTER_PIN_HTML;
//
//    pinInput.ucPinAlgo = EMV_PIN;
//    pinInput.InfoIncludedData[0] |= EMV_CT_ENTER_PIN_PIN_ALGO;
//
//    pinInput.ulEchoChar = '*';
//    pinInput.InfoIncludedData[0] |= EMV_CT_ENTER_PIN_ECHO_CHAR;
//
//    pinInput.lTimeoutMs = m_PinParams->PinEntryTimeout * 1000;
//    pinInput.InfoIncludedData[0] |= EMV_CT_ENTER_PIN_TIMEOUT;
//
//    std::string txnName;
//    std::string msgPin;
//    std::string msgBypassMsg;
//    stringstream strm;
//
//    common::Amount totalAmt;
//    m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);
//
//    m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);
//
//    // Amount
//    pinInput.pcMsgAmount = (char *)totalAmt.GetFormattedValue().c_str();
//    pinInput.InfoIncludedData[2] |= EMV_CT_ENTER_PIN_MSG_AMOUNT;
//
//    // Txn name
//    pinInput.pcExtra = (char *)txnName.c_str();
//    pinInput.InfoIncludedData[2] |= EMV_CT_ENTER_PIN_EXTRA;
//
//    // PIN Entry Message
//    msgPin = tr(UI_STR_PIN_ENTRY_HEADER);
//    pinInput.pcMsgPIN = (char *) msgPin.c_str();
//    pinInput.InfoIncludedData[2] |= EMV_CT_ENTER_PIN_MSG_PIN;
//
//    // PIN Bypass Message - Extra2
//    if (m_PinParams->PinBypassEnabled)
//    {
//        msgBypassMsg = tr(UI_STR_PIN_ENTER_FOR_SIGNATURE) ;
//        pinInput.pcExtra2 = (char *) msgBypassMsg.c_str();
//        pinInput.InfoIncludedData[2] |= EMV_CT_ENTER_PIN_EXTRA2;
//    }
//
//    // Min PIN
//    std::string minPinLen = utility::to_string(m_PinParams->MinPINLength);
//    pinInput.pcMinPinLen = (char *)minPinLen.c_str();
//    pinInput.InfoIncludedData[2] |= EMV_CT_ENTER_PIN_MIN_PIN_LEN;
//
//    // Max PIN
//    std::string maxPinLen = utility::to_string(m_PinParams->MaxPINLength);
//    pinInput.pcMaxPinLen = (char *)maxPinLen.c_str();
//    pinInput.InfoIncludedData[2] |= EMV_CT_ENTER_PIN_MAX_PIN_LEN;
//
//    EMV_ADK_INFO info;
//    std::string resDir = ui::direct::get_resource_dir();
//    DBGF_TRACE("Set resource dir to %s", resDir.c_str());
//    EMV_CT_SetResourceDir(/*ui::direct::get_resource_dir()*/resDir.c_str());
//
//    info = EMV_CT_Enter_PIN_extended(&pinInput);
//
//    DBGF_TRACE("offline PIN entry: %d", info);

    //--HSHM--100917-- ADK-EMV pin entry no longer supported so we have to try GUI PIN entry
    // This works only for V/OS
    guiPinParam pinParam;

    unsigned long BypassKey = 13;
    pinParam.ucPinAlgo = EMV_PIN;
	pinParam.ucAutoEnter = 0;
	pinParam.ucClearAll = 0;
	pinParam.ulEchoChar = '*';
	pinParam.ulBypassKey = BypassKey;
	pinParam.lTimeoutMs = GENERALTIMEOUT * 1000;
	pinParam.callback = PINinputCallback;
	pinParam.currency = "LE";

	common::Amount totalAmt;
	m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);
	char amount[20];
	memset(amount,0,sizeof(amount));
	strcpy(amount,(char *)totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL).c_str());
	pinParam.amount = amount;

	int isDCC =0;
	m_CardContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);


    unsigned char ucResult = UIEnterPin(&pinParam,isDCC);
       LOGF_TRACE("----------UIEnterPin returned: %d ===", ucResult);
    EMV_ADK_INFO info;
    if(/*info*/ucResult == EMV_CT_PIN_INPUT_BYPASS)
    {
        m_xEMVTransType.TxnSteps[2] |= MS_PIN_BYPASS;
        m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
        m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_BYPASSED);
        return CARD_SUCCESS;
    }
//    else if(info == EMV_CT_PIN_INPUT_USER_BKSPC_KEY) // Only for Verix kernel; Not for velocity
//    {
//        return CARD_BACKSPC_PRESSED;
//    }
    else if (/*info*/ ucResult== EMV_CT_PIN_INPUT_TIMEOUT)
    {
		m_xEMVTransType.TxnSteps[2] |= MS_ABORT_TXN;
		m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
		m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_TIMEDOUT);

        ERROR_RETURN(CARD_PIN_ENTRY_TIME_OUT);
    }
    else if ( /*info*/ucResult == EMV_CT_PIN_INPUT_OTHER_ERR)
    {
		m_xEMVTransType.TxnSteps[2] |= MS_ABORT_TXN;
		m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
		m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_CANCELLED);
    	ERROR_RETURN(CARD_INVALID_PIN_LENGTH);
    }
    else if (/*info*/ucResult != EMV_CT_PIN_INPUT_OKAY)
    {
		m_xEMVTransType.TxnSteps[2] |= MS_ABORT_TXN;
		m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
		m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_CANCELLED);
        ERROR_RETURN(CARD_PIN_ENTRY_CANCEL);
    }

    memset(m_PinResult, 0x00, sizeof(m_PinResult));
    info = EMV_CT_Send_PIN_Offline(m_PinResult);

    DBGF_TRACE("=== result of PIN offline: %d ===", info);

    switch (info)
    {
        case EMV_ADK_SMART_STATUS_OK:
            if (m_PinResult[0] == 0x63)
                generic::AlertMessageViewController::displayWarning("", m_PinResult[1] == 0xC1 ? "Wrong PIN. Last Try!!!" : "Wrong PIN. Try again");
            else
                m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);
            //--HSHM--280917-- need to clear any previous pin bypass in TxnSteps
            m_xEMVTransType.TxnSteps[2] &= (~MS_PIN_BYPASS);
            //--HSHM--280917-- need to set that the CVM success in TxnSteps
               m_xEMVTransType.TxnSteps[2] |= MS_CUST_CVM_OK ;
                m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
            if((m_PinResult[0] == 0x90)&&((m_PinResult[1] == 0x00))){ //--HSHM--100917-- added check for SW1 and SW2
            	   return CARD_SUCCESS;    // need to check SW1 SW2
                  }
            return CARD_INTERNAL_ERROR;
        default:
            return CARD_INTERNAL_ERROR;
    }
}

int EMVCTCardTransaction::GetOnlinePin()
{

    long txnInfo = 0L;
    m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
    txnInfo |= TXN_INFO_CVM_ONLINE_PIN;
    m_CardContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
	//TODO shouldn't use ADK-SEC

	common::Amount totalAmt;
	m_CardContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);


	int isDCC=0;
	m_CardContainer->GetDataInt(TAG_TXN_IS_DCC, isDCC);

    memset(m_PinResult, 0x00, sizeof(m_PinResult));
    string strPinBlock;
    string strPAN;//="5413330089010442";
    string KSN;
    string ENCRYPTION_STATE;
    m_CardContainer->GetDataString(TAG_CARD_PAN, strPAN);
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
           m_xEMVTransType.TxnSteps[2] |= MS_PIN_BYPASS;
           m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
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
    	   m_xEMVTransType.TxnSteps[2] |= MS_ABORT_TXN;
    	   m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
    	   m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_TIMEDOUT);
           ERROR_RETURN(CARD_PIN_ENTRY_TIME_OUT);
       }
       else if ( /*info*/ucResult == EMV_CT_PIN_INPUT_OTHER_ERR)
       {
    	   //TODO --HSHM-- may be we need to display error message
    	   DBGF_TRACE("online PIN EMV_CT_PIN_INPUT_OTHER_ERR");
    	   m_xEMVTransType.TxnSteps[2] |= MS_ABORT_TXN;
		   m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
		   m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_CANCELLED);
       	ERROR_RETURN(CARD_INVALID_PIN_LENGTH);
       }
       else if (/*info*/ucResult != EMV_CT_PIN_INPUT_OKAY)
       {
    	   //TODO --HSHM-- may be we need to display error message
    	   DBGF_TRACE("online PIN EMV_CT_PIN_INPUT_OTHER_ERR");
           ERROR_RETURN(CARD_PIN_ENTRY_CANCEL);
       }
    //--HSHM--280917-- need to clear any previous pin bypass in TxnSteps
    m_xEMVTransType.TxnSteps[2] &= (~MS_PIN_BYPASS);
    //--HSHM--280917-- added to reflect the success of the CVM
	m_xEMVTransType.TxnSteps[2] |= MS_CUST_CVM_OK ;
	m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_TXN_STEPS;    //raise the flag
	m_CardContainer->SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);

	m_CardContainer->SetDataString(TAG_CARD_ONLINE_PIN_BLOCK, strPinBlock);//--HSHM--071117--
	m_CardContainer->SetDataString(TAG_TXN_MPGS_KSN, KSN);
	m_CardContainer->SetDataString(TAG_TXN_MPGS_ENCRYPT_STATE, ENCRYPTION_STATE);


	DBGF_TRACE("online PIN success");
    return CARD_SUCCESS;
}

int EMVCTCardTransaction::SelectAccount()
{
	//--HSHM-- set account type to default
	m_CardContainer->SetDataChar(TAG_TXN_ACCOUNT_TYPE, (unsigned char)common::UNDEFINED);
	m_xEMVTransType.TXN_Data.uc_AccountType = 0x00;
	m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_ACCOUNT_TYPE;  //raise the flag

//	IsAccountTypeInPDOL();
  /*  if (std::memcmp(RID_EPAL, m_xSelectRes.T_DF04_Aidselected.AID, 5) == 0)
    {
        // First byte of PIX is set as account type
        uint64_t acctType = 0;
        utility::bcd::bcd_to_int(&m_xSelectRes.T_DF04_Aidselected.AID[5], 1, acctType);
        DBGF_TRACE("Account type [%d]", (unsigned char)acctType);
        m_CardContainer->SetDataChar(TAG_TXN_ACCOUNT_TYPE, (unsigned char)acctType);
        m_xEMVTransType.TXN_Data.uc_AccountType = m_xSelectRes.T_DF04_Aidselected.AID[5];
        m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_ACCOUNT_TYPE;  //raise the flag
    }
    else if(IsAccountTypeInPDOL())
    {


        if (IsEpalAidInCandidateList())
        {
            m_CardContainer->SetDataChar(TAG_TXN_ACCOUNT_TYPE, (unsigned char)common::CREDIT);
            m_xEMVTransType.TXN_Data.uc_AccountType = 0x30;
            m_xEMVTransType.Info_Included_Data[0] |= INPUT_OFL_ACCOUNT_TYPE;  //raise the flag
        }
        else
        {
            int result = PromptAccount();
            if (result != CARD_SUCCESS)
            {
                ERROR_RETURN(result);
            }
        }
    }
    else if (IsEpalAidInCandidateList())
    {
        m_CardContainer->SetDataBool(TAG_CARD_MULTI_BRAND_EPAL, true);
    }*/

    return CARD_SUCCESS;
}

bool EMVCTCardTransaction::IsAccountTypeInPDOL()
{
#define TAG_ACCOUNT_TYPE_5F57 "\x5F\x57"

    bool isAcctTypeAvailable = false;
    unsigned long pdolTag = 0x9F38;
    unsigned char pdolTlvBuffer[1024] = {0};
    unsigned short tlvOutLength = 0;
    EMV_ADK_INFO result = EMV_CT_fetchTxnTags(EMV_ADK_FETCHTAGS_NO_EMPTY, &pdolTag, 1, pdolTlvBuffer, sizeof(pdolTlvBuffer), &tlvOutLength);
    DBGF_TRACE("EMV_CT_fetchTxnTags result [%d] tlvOutLength [%d]", result,tlvOutLength);
    if (tlvOutLength > 3)
    {
        std::string pdol;
        pdol.assign((const char *)&pdolTlvBuffer[3], tlvOutLength-3);
        utility::util::printHexLog(&pdolTlvBuffer[3], tlvOutLength-3);
        if (pdol.find(TAG_ACCOUNT_TYPE_5F57) != std::string::npos)
        {
            isAcctTypeAvailable = true;
        }
    }

#undef TAG_ACCOUNT_TYPE_5F57

    DBGF_TRACE("Tag 5F57 in PDOL [%d]", isAcctTypeAvailable);
    return isAcctTypeAvailable;
}

bool EMVCTCardTransaction::IsEpalAidInCandidateList()
{
    bool isEpalDualBrand = false;
    for (std::vector<std::string>::iterator it = aidCandidateList.begin(); it  != aidCandidateList.end(); it++)
    {
        if (std::memcmp(RID_EPAL, it->c_str(), 5) == 0)
        {
            isEpalDualBrand = true;
            break;
        }
    }
    DBGF_TRACE("EPAL dual brand [%d]", isEpalDualBrand);
    return isEpalDualBrand;
}

void EMVCTCardTransaction::UpdateIssuerICCResponse()
{

	int isCarrefour =0;
	m_CardContainer->GetDataInt(TAG_TXN_CARREFOUR,isCarrefour);
	if(isCarrefour == 1){
		cashier::CashierMngr* cashierMngr = cashier::CashierMngr::GetInstance();
		common::TLV tlv71 = cashierMngr->getTLV("71");
		common::TLV tlv72 = cashierMngr->getTLV("72");
		common::TLV tlv91 = cashierMngr->getTLV("91");

		std::string ICC_RESPONSE;
		stringstream TRXstring;
		//unsigned char tagHexValue[200];

	    // Tag 71
	    if (tlv71.value.size() > 0)
	    {
	    	std::string TAG_71 = tlv71.value;
			int size71=TAG_71.length()/2;

			unsigned char outp[3];
			memset(outp,0,sizeof(outp));
			utility:: hex2asc(outp,(unsigned char*) &size71, 1);

			TRXstring<<"71"<< outp<<TAG_71;
	    }

	    if (tlv72.value.size() > 0)
	    {
	    	std::string TAG_72 = tlv72.value;

			int size72=TAG_72.length()/2;
			unsigned char outp[3];
			memset(outp, 0, sizeof(outp));
			utility::hex2asc(outp, (unsigned char*) &size72, 1); //--EMAD--HEX

			TRXstring << "72" << outp << TAG_72;
	    }

	    if (tlv91.value.size() > 0)
	    {

	    	std::string TAG_91 = tlv91.value;

			int size91=TAG_91.length()/2;

			unsigned char outp[3];
			memset(outp,0,sizeof(outp));

			utility:: hex2asc(outp,(unsigned char*) &size91, 1);

			TRXstring<<"91"<< outp<<TAG_91;
			DBGF_TRACE("T91 VAL = %s",TRXstring.str().c_str());
	    }

	    if(TRXstring.str().size()>0){
	      	unsigned char ICC_RESP[150];
	  		memset(ICC_RESP,0,sizeof(ICC_RESP));
	  		utility::ascii2bin(ICC_RESP,(unsigned char*) TRXstring.str().c_str(),TRXstring.str().length());
	  		DBGF_TRACE("T91 BIN VAL = %s",ICC_RESP);
	  		m_CardContainer->SetDataBinary(TAG_TXN_HOST_ICC_RESPONSE,sizeof(ICC_RESP), (const char *) ICC_RESP);
	    }
	}
#define TAG_91 '\x91'
   #define TAG_71 '\x71'
   #define TAG_72 '\x72'

   std::string iccResponse;

   if (m_CardContainer->GetDataBinary(TAG_TXN_HOST_ICC_RESPONSE, iccResponse) != transaction::TAG_FOUND)
   {
       return;
   }
   utility::util::printHexLog((unsigned char *)iccResponse.c_str(), iccResponse.length());
   com_verifone_TLVLite::ConstData_t tlvData(iccResponse.c_str(), iccResponse.length());

   tag71 = "";
   tag72 = "";
   tag91 = "";

   unsigned short index = 0;
   unsigned short length = iccResponse.length();
   while (index < length)
   {
       switch ((unsigned char)iccResponse[index])
       {
           case TAG_71:
               tag71.append(iccResponse.substr(index, iccResponse[index + 1] + 2));
               break;

           case TAG_72:
               tag72.append(iccResponse.substr(index, iccResponse[index + 1] + 2));
               break;

           case TAG_91:
               tag91.assign(iccResponse.substr(index, iccResponse[index + 1] + 2));
               break;
           default:
               break;
       }
       index += (2 + iccResponse[index+1]);
   }

   // Tag 71
   if (tag71.length() > 0)
   {
       m_xEMVOnlineType.LenScriptCrit = tag71.length();
       m_xEMVOnlineType.ScriptCritData = (unsigned char *)tag71.c_str();
       m_xEMVOnlineType.Info_Included_Data[0] |= INPUT_ONL_SCRIPTCRIT;
       DBGF_TRACE("Tag 71");
       utility::util::printHexLog(m_xEMVOnlineType.ScriptCritData, m_xEMVOnlineType.LenScriptCrit);
   }

   if (tag72.length() > 0)
   {
       m_xEMVOnlineType.LenScriptUnCrit = tag72.length();
       m_xEMVOnlineType.ScriptUnCritData = (unsigned char *)tag72.c_str();
       m_xEMVOnlineType.Info_Included_Data[0] |= INPUT_ONL_SCRIPTUNCRIT;

       DBGF_TRACE("Tag 72");
       utility::util::printHexLog(m_xEMVOnlineType.ScriptUnCritData, m_xEMVOnlineType.LenScriptUnCrit);
   }

   if (tag91.length() > 0)
   {
       m_xEMVOnlineType.LenAuth = tag91.length();
       m_xEMVOnlineType.AuthData = (unsigned char *)tag91.c_str();
       m_xEMVOnlineType.Info_Included_Data[0] |= INPUT_ONL_AUTHDATA;

       DBGF_TRACE("Tag 91");
       utility::util::printHexLog(m_xEMVOnlineType.AuthData, m_xEMVOnlineType.LenAuth);
   }


}

} /* namespace Card */

#endif

