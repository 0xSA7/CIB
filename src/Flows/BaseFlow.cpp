

#include "BaseFlow.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Card\CardTags.h"
#include <sysinfo/sysinfo.h>
#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework/AppComponents/MessagePacker/controlchars.h"
#include <sstream>
#include <iomanip>
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"
#include "Flows\TMSDownload.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include <fstream>
#include "version.h"
#include "Framework\Core\Utilities\SystemUtils.h"
#include <string.h>
#include <algorithm>
using namespace cashier;
namespace RefPayApp {

    void BaseFlow::showProgress(const std::string &strHeader, const std::string &strMessage)
    {

    	generic::StatusVC::displayWaitingStatus(params.name,strHeader,strMessage);

/*        generic::StatusVC statusMsg;

        statusMsg.setStyle(generic::WAIT_STYLE);
        statusMsg.setTitle(params.name);
        statusMsg.setHeader(strHeader);
        statusMsg.setMessage(strMessage);
        statusMsg.executeAsMessage();*/
    }

    void BaseFlow::showSuccessMessage(const std::string &strMessage)
    {
        generic::AlertMessageViewController::displayNotification(params.name, strMessage);
    }

    void BaseFlow::showError(const std::string &strError,int timeout)
    {
        generic::AlertMessageViewController::displayError(params.name, strError,timeout);
    }

    void BaseFlow::setBaseAmount(unsigned long long amt) {
        params.baseAmount = amt;
        params.totalAmount += params.baseAmount;
    }

    void BaseFlow::setECRRefNum(std::string refNum) {
    	m_FlowContainer.SetDataString(TAG_TXN_ECR_REF_NUM,refNum);
    }

	bool BaseFlow::confirmContinueOffline()
	{
		generic::AlertYesNoViewController vc;
		vc.setTitle(params.name);
		vc.setHeader("Continue Offline");
		vc.setMessage("The transaction cannot be completed online. Do you wish to continue offline?");
		vc.execute();

		if(vc.getReturnType() == VC_EVT_RET_YES)
		{
			return true;
		}
		return false;
	}

	bool BaseFlow::processAuthCode(std::string &strCode) {
		do{
			generic::TextInputViewController authCodeVC;
			authCodeVC.setInputMinlength(6);
			authCodeVC.setInputMaxlength(6);
			authCodeVC.setHeader("Auth ID");
			//authCodeVC.setInputType(presentation::INPUT_NUMBERS);
			authCodeVC.execute();

			//--Mirna--130322
			int trxType = 0;
			m_FlowContainer.GetDataInt(TAG_TXN_TRN_TYPE, trxType);

			if(authCodeVC.getReturnType() == VC_EVT_RET_YES)
			{
				strCode = authCodeVC.getData();
				return true;
			}else if(authCodeVC.getReturnType() ==  VC_EVT_RET_NO){

				if (trxType == common::REFUND)
				{
					strCode = "";
					return true;

				}
				else
				{
					return false;
				}

			}
		}while(strCode.length()<=0);
		return false;
	}

	bool BaseFlow::processRRN(std::string &rrn) {
		do{
			generic::TextInputViewController rrnVC;
			rrnVC.setInputMinlength(10);
			rrnVC.setInputMaxlength(14);
			rrnVC.setHeader("Enter RRN");
			//authCodeVC.setInputType(presentation::INPUT_NUMBERS);
			rrnVC.execute();

			int trxType = 0;
			m_FlowContainer.GetDataInt(TAG_TXN_TRN_TYPE, trxType);

			if(rrnVC.getReturnType() == VC_EVT_RET_YES)
			{
				rrn = rrnVC.getData();
				return true;
			}else if(rrnVC.getReturnType() ==  VC_EVT_RET_NO){

				rrn = "";
				return false;


			}
		}while(rrn.length()<=0);
		return false;
	}


	bool BaseFlow::processSignature(vfiafc::Transaction *txn) {
		
		if(!txn->RequiresSignature()) {
			return true;
		}

		generic::AlertYesNoViewController vc;
		vc.setTitle(params.name);
		vc.setHeader("Approved With Signature?");
		vc.execute();

		if(vc.getReturnType() == VC_EVT_RET_YES)
		{
			return true;
		}

		return false;
}

bool BaseFlow::CheckSIMandBATBar(){
	std::string strConfigParam;
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SIGBAR, strConfigParam)==true))
	{
		int Signal =0;
		Signal = AppComponents::getInstance()->getNetworkProfile()->GetIntSIMSignal();

		int SigBar =0;
		SigBar = atoi(strConfigParam.c_str());
		if(Signal <= SigBar){
			generic::AlertMessageViewController::displayDetailedWarning("Signal Alert", "Weak Signal Strength","Can't Start Transaction");
			return true;
		}
	}

	int isBatteryCharging = 0;
	vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGING ,&isBatteryCharging);
	if(isBatteryCharging == 1)
		return false;

	int isBatteryAvailable = 0;
	vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_AVAILABLE ,&isBatteryAvailable);
	if(isBatteryAvailable == 0)
		return false;


	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_BATBAR, strConfigParam)==true))
	{
		int isBatteryLevel = 0;
		vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGE_LEVEL ,&isBatteryLevel);

		int BatBar =0;
		BatBar = atoi(strConfigParam.c_str());
		if(isBatteryLevel <= BatBar){
			generic::AlertMessageViewController::displayDetailedWarning("Battery Alert", "Low Battery","Can't Start Transaction");
			return true;
		}
	}

	return false;
}

bool BaseFlow::CheckBATBar(){

	int isBatteryCharging = 0;
	vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGING ,&isBatteryCharging);
	if(isBatteryCharging == 1)
		return false;

	int isBatteryAvailable = 0;
	vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_AVAILABLE ,&isBatteryAvailable);
	if(isBatteryAvailable == 0)
		return false;

	std::string strConfigParam;
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_BATBAR, strConfigParam)==true))
	{
		int isBatteryLevel = 0;
		vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGE_LEVEL ,&isBatteryLevel);

		int BatBar =0;
		BatBar = atoi(strConfigParam.c_str());
		if(isBatteryLevel <= BatBar){
			generic::AlertMessageViewController::displayDetailedWarning("Battery Alert", "Low Battery","Can't Start Transaction");
			return true;
		}
	}

	return false;
}
bool BaseFlow::CheckTMSStatus(){
	/*std::string strConfigParam;
	strConfigParam.clear();
	if ((this->mConfigProvider->get(config::CONFIG_TERMINAL_CHECKUPDATE, strConfigParam)==true))
	{
		if(strConfigParam != "0"){//
			journal::VFIJournal* ljournal = (journal::VFIJournal*)AppComponents::getInstance()->getJournal();
			int isSuccess = -1;
			transaction::GenericDataContainer tempDataContainer;
			isSuccess = ljournal->GetFirstTxn(tempDataContainer);
			if(isSuccess != SUCCESS){
				generic::AlertYesNoViewController vc;
				vc.setTitle("TMS Update");
				vc.setHeader("New Software Available");
				vc.setMessage("Update Now?");
				vc.execute();

				if(vc.getReturnType() == VC_EVT_RET_YES)
				{
					TMSDownloadFlow flow;
					flow.Execute_PartialDld();
					return true;
				}
			}
			return false;
			//generic::AlertMessageViewController::displayDetailedWarning("TMS", "Check For Update First.","need to update parapmeters");
			//return true;
		}
	}*/

	//--Mirna--030822-- when the SW version of the app differs from SW version of TMS
	//(mostly with slave application), the app try to download TMS parameter
	//if download parameters failed, cancel the trx
	std::string softwareVersion="";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SW_VER, softwareVersion);
		if(softwareVersion != SOFTWARE_VERSION)
		{
			//generic::AlertMessageViewController::displayDetailedWarning("TMS", "Different Software Version","Update Application");
			TMSDownloadFlow flow;
		    flow.Execute_PartialDld();
		    return true;
		}
	return false;
}
int BaseFlow::asmCahsierResponse(int trxType, char* a_buff, int size){
	memset(a_buff,0,size);
	if(trxType == common::GET_DATA){
		IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		int result=-1;
		CashierMngr* cashierMgr = CashierMngr::GetInstance();
		std::string receiptNo = "";
		receiptNo = cashierMgr->GetCashierData(CASHIER_DATA_RECEIPTNO);
		uint64_t ltxnNumber=0;
		utility::strtoull(receiptNo.c_str(),&ltxnNumber,10);
		params.txnNumber=ltxnNumber;

		if(SUCCESS!=(result=acquirer->FetchTxn(m_FlowContainer,params.txnNumber))){
			switch(result){
			case INVALID_RECEIPT_NUMBER:
				generic::AlertMessageViewController::displayError("Duplicate", "Invalid Receipt Number");
				break;
			}
			return 0;
		}
	}

	long txnInfo = 0L;
	m_FlowContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
	if(!(txnInfo & TXN_INFO_COMPLETED_OFFLINE) && !(txnInfo & TXN_INFO_COMPLETED_ONLINE)){
		return 0;
	}



	a_buff[0] = STX;
	a_buff[1] = 0;

	std::string sData ="";

	// Response Code
	if(!(txnInfo & TXN_INFO_COMPLETED_OFFLINE)){
		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_CODE,sData);
		strcat(a_buff, sData.c_str());
	}else{
		strcat(a_buff, "00");
	}

	strcat(a_buff, ",");

	// TID
	sData="";
	m_FlowContainer.GetDataString(TAG_ACQ_M_TID,sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

	// TXN Source
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if(cardEntryMode == card::ICard::CTLS){
		strcat(a_buff, "L");
	}else if(cardEntryMode == card::ICard::CONTACT){
		strcat(a_buff, "I");
	}else if(cardEntryMode == card::ICard::MSR){
		strcat(a_buff, "C");
	}else if(cardEntryMode == card::ICard::MANUAL){
		strcat(a_buff, "K");
	}
	strcat(a_buff, ",");

	// PAN
	{
		 char sPan[50];
		 memset(sPan,0,sizeof(sPan));
		 sData="";
		 m_FlowContainer.GetDataString(TAG_CARD_PAN,sData);

		 strcpy(sPan,sData.c_str());
		 if(sData.length()>0){
			 for(int i=4;i< strlen(sPan) - 4 ;i++){
					sPan[i]='*';
				}
		 }
		 strcat(a_buff, sPan);
		 strcat(a_buff, ",");
	}

	// Holder Name
	sData="";
	m_FlowContainer.GetDataString(TAG_CARD_CARDHOLDER_NAME,sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

	// Issuer Name
	sData="";
	m_FlowContainer.GetDataString(TAG_CARD_ISSUER_NAME,sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

	// MID
	sData="";
	m_FlowContainer.GetDataString(TAG_ACQ_M_MID,sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

	// AuthCode
	sData="";
	m_FlowContainer.GetDataString(TAG_ACQ_M_AUTH_CODE,sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

	//PIN Entered


    if (!(txnInfo & TXN_INFO_CVM_ONLINE_PIN) && !(txnInfo & TXN_INFO_CVM_OFFLINE_PIN)){
    	 strcat(a_buff, "0");
    }else{
    	strcat(a_buff, "1");
    }
    strcat(a_buff, ",");

    // RES TEXT
    if(!(txnInfo & TXN_INFO_COMPLETED_OFFLINE)){
		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,sData);
		strcat(a_buff, sData.c_str());
	}else{
		strcat(a_buff, "APPROVED");
	}
	strcat(a_buff, ",");

	// Invoice Num
	sData="";
	long stan = 0;
	stringstream strm;
	if(m_FlowContainer.GetDataLong(TAG_ACQ_M_STAN,stan)==transaction::TAG_FOUND)
		strm << stan;
	sData = strm.str();
	strcat(a_buff, sData.c_str());
	//strcat(a_buff, ",");


	// Batch Num

	/*{
		sData="";
		long batch = 0;
		strm.str(std::string());
		if(m_FlowContainer.GetDataLong(TAG_ACQ_M_BATCH_NUMBER,batch)==transaction::TAG_FOUND)
			strm << batch;
		sData = strm.str();
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");
	}*/
	// APP Name

	/*{
		if(cardEntryMode ==  card::ICard::CTLS  || cardEntryMode == card::ICard::CONTACT){
			sData="";
			m_FlowContainer.GetDataString(TAG_CARD_APPL_NAME,sData);
			strcat(a_buff, sData.c_str());

		}else{
			strcat(a_buff, "0");
		}
		strcat(a_buff, ",");
	}*/
	// AID
/*	{
		if(cardEntryMode ==  card::ICard::CTLS  || cardEntryMode == card::ICard::CONTACT){
			sData="";
			std::string strAID="";
			m_FlowContainer.GetDataString(TAG_CARD_84_DEDICATED_FILE_NAME,strAID);
			sData = utility::bytes_to_hex((const unsigned char *)strAID.c_str(), strAID.length());
			strcat(a_buff, sData.c_str());

		}else{
			strcat(a_buff, "0");
		}
		strcat(a_buff, ",");
	}*/


	// DCC
	/*int isDCC =0;
	m_FlowContainer.GetDataInt(TAG_TXN_IS_DCC,isDCC);
	if(isDCC == 0){
		strcat(a_buff, "0");
		strcat(a_buff, ",");
	}
	else{
		strcat(a_buff, "1");
		strcat(a_buff, ",");

		// DCC Exchange Rate
		sData="";
		m_FlowContainer.GetDataString(TAG_TXN_DCC_EXCHANGE_RATE,sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

		// Foreign Currency Code
		sData="";
		m_FlowContainer.GetDataString(TAG_TXN_DCC_CURRENCY_CODE,sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

		// Margin
		sData="";
		m_FlowContainer.GetDataString(TAG_TXN_DCC_CONV_FEES,sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

		// Foreign Amount
		sData="";
		m_FlowContainer.GetDataString(TAG_TXN_TOTAL_DCC_AMT,sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");
	}*/

	// END
	char tmpBuf[10];
	memset(tmpBuf,0,sizeof(tmpBuf));
	sprintf(tmpBuf, "%c", ETX);
	strcat(a_buff, tmpBuf);

	return strlen(a_buff);
}
int BaseFlow::asmCahsierResponse_Americana(int trxType, char* a_buff,
		int size) {
	memset(a_buff, 0, size);
	if (trxType == common::GET_DATA) {
		IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		int result = -1;
		CashierMngr* cashierMgr = CashierMngr::GetInstance();
		/*std::string receiptNo = "";
		receiptNo = cashierMgr->GetCashierData(CASHIER_DATA_RECEIPTNO);
		uint64_t ltxnNumber = 0;
		utility::strtoull(receiptNo.c_str(), &ltxnNumber, 10);
		params.txnNumber = ltxnNumber;*/

		std::string refNum="";
		refNum = cashierMgr->GetCashierData(CASHIER_DATA_REFERENCE_NUMBER);
		if(refNum != "" ){
			m_FlowContainer.SetDataString(TAG_TXN_ECR_REF_NUM,refNum)	;
		}

		if (SUCCESS
				!= (result = acquirer->FetchTxnAmricana(m_FlowContainer,
						refNum))) {
			switch (result) {
			case INVALID_RECEIPT_NUMBER:
				generic::AlertMessageViewController::displayError("Duplicate",
						"Invalid Receipt Number");
				break;
			}
			return 0;
		}
	}

	long txnInfo = 0L;
	m_FlowContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
	if (!(txnInfo & TXN_INFO_COMPLETED_OFFLINE)
			&& !(txnInfo & TXN_INFO_COMPLETED_ONLINE)) {
		return 0;
	}

	a_buff[0] = STX;
	a_buff[1] = 0;

	std::string sData = "";

// Response Code
	if (!(txnInfo & TXN_INFO_COMPLETED_OFFLINE)) {
		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_CODE, sData);
		strcat(a_buff, sData.c_str());
	} else {
		strcat(a_buff, "00");
	}

	strcat(a_buff, ",");

// TID
	sData = "";
	m_FlowContainer.GetDataString(TAG_ACQ_M_TID, sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

// TXN Source
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if (cardEntryMode == card::ICard::CTLS) {
		strcat(a_buff, "L");
	} else if (cardEntryMode == card::ICard::CONTACT) {
		strcat(a_buff, "I");
	} else if (cardEntryMode == card::ICard::MSR) {
		strcat(a_buff, "C");
	} else if (cardEntryMode == card::ICard::MANUAL) {
		strcat(a_buff, "K");
	}
	strcat(a_buff, ",");

// PAN
	{
		char sPan[50];
		memset(sPan, 0, sizeof(sPan));
		sData = "";
		m_FlowContainer.GetDataString(TAG_CARD_PAN, sData);

		strcpy(sPan, sData.c_str());
		if (sData.length() > 0) {
			for (int i = 4; i < strlen(sPan) - 4; i++) {
				sPan[i] = '*';
			}
		}
		strcat(a_buff, sPan);
		strcat(a_buff, ",");
	}

// Holder Name
	sData = "";
	m_FlowContainer.GetDataString(TAG_CARD_CARDHOLDER_NAME, sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

// Issuer Name
	sData = "";
	m_FlowContainer.GetDataString(TAG_CARD_ISSUER_NAME, sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

// MID
	sData = "";
	m_FlowContainer.GetDataString(TAG_ACQ_M_MID, sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

// AuthCode
	sData = "";
	m_FlowContainer.GetDataString(TAG_ACQ_M_AUTH_CODE, sData);
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

//PIN Entered

	if (!(txnInfo & TXN_INFO_CVM_ONLINE_PIN)
			&& !(txnInfo & TXN_INFO_CVM_OFFLINE_PIN)) {
		strcat(a_buff, "0");
	} else {
		strcat(a_buff, "1");
	}
	strcat(a_buff, ",");

	// RES TEXT



	if (!(txnInfo & TXN_INFO_COMPLETED_OFFLINE)) {

		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, sData);
		if(sData =="CARD DECLINED Z3"){
			strcat(a_buff, sData.c_str());
		}else{
			m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_CODE, sData);
			std::string responseMessage ="";
			responseMessage = trResponse(sData.c_str());

			strcat(a_buff, responseMessage.c_str());
		}

	} else {
		strcat(a_buff, "APPROVED");
	}
	strcat(a_buff, ",");

// Invoice Num
	sData = "";
	long stan = 0;
	stringstream strm;
	if (m_FlowContainer.GetDataLong(TAG_ACQ_M_STAN, stan)
			== transaction::TAG_FOUND)
		strm << stan;
	sData = strm.str();
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

// Batch Num

	{
		sData = "";
		long batch = 0;
		strm.str(std::string());
		if (m_FlowContainer.GetDataLong(TAG_ACQ_M_BATCH_NUMBER, batch)
				== transaction::TAG_FOUND)
			strm << batch;
		sData = strm.str();
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");
	}
// APP Name

	{
		if (cardEntryMode == card::ICard::CTLS
				|| cardEntryMode == card::ICard::CONTACT) {
			sData = "";
			m_FlowContainer.GetDataString(TAG_CARD_APPL_NAME, sData);
			strcat(a_buff, sData.c_str());

		} else {
			strcat(a_buff, "0");
		}
		strcat(a_buff, ",");
	}
// AID
	{
		if (cardEntryMode == card::ICard::CTLS
				|| cardEntryMode == card::ICard::CONTACT) {
			sData = "";
			std::string strAID = "";
			m_FlowContainer.GetDataString(TAG_CARD_84_DEDICATED_FILE_NAME,
					strAID);
			sData = utility::bytes_to_hex(
					(const unsigned char *) strAID.c_str(), strAID.length());
			strcat(a_buff, sData.c_str());

		} else {
			strcat(a_buff, "0");
		}
		strcat(a_buff, ",");
	}

	// Amount
	common::Amount txnAmt;
	sData = "";
	unsigned long long lIntTotalAmt = 0ULL;

	m_FlowContainer.GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
	sData = txnAmt.GetValue();
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

//TVR
	std::string strTVR;
	sData = "";
	m_FlowContainer.GetDataString(TAG_CARD_95_TVR, strTVR);
	sData = utility::bytes_to_hex((const unsigned char *) strTVR.c_str(),
			strTVR.length());
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

//TSI
	sData = "";
	std::string strTSI;
	m_FlowContainer.GetDataString(TAG_CARD_9B_TSI, strTSI);
	sData = utility::bytes_to_hex((const unsigned char *) strTSI.c_str(),
			strTSI.length());
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");
//CVM
	sData = "";
	std::string strCVMRes;
	m_FlowContainer.GetDataString(TAG_CARD_9F34_CVM_RES, strCVMRes);
	sData = utility::bytes_to_hex((const unsigned char *) strCVMRes.c_str(),
			strCVMRes.length());
	strcat(a_buff, sData.c_str());
	strcat(a_buff, ",");

//RRN
	sData = "";
	std::string strRRN;
	m_FlowContainer.GetDataString(TAG_ACQ_M_RRN, strRRN);
	strcat(a_buff, strRRN.c_str());
	strcat(a_buff, ",");


// DCC
	int isDCC = 0;
	m_FlowContainer.GetDataInt(TAG_TXN_IS_DCC, isDCC);
	if (isDCC == 0) {
		strcat(a_buff, "0");
		strcat(a_buff, ",");
	} else {
		strcat(a_buff, "1");
		strcat(a_buff, ",");
	}
// DCC Exchange Rate
		sData = "";
		m_FlowContainer.GetDataString(TAG_TXN_DCC_EXCHANGE_RATE, sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

// Foreign Currency Code
		sData = "";
		m_FlowContainer.GetDataString(TAG_TXN_DCC_CURRENCY_CODE, sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

// Margin
		sData = "";
		m_FlowContainer.GetDataString(TAG_TXN_DCC_CONV_FEES, sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

// Foreign Amount
		sData = "";
		m_FlowContainer.GetDataAmount(TAG_TXN_TOTAL_DCC_AMT, txnAmt);
		sData = txnAmt.GetValue();
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

// Installment
		sData = "";
		m_FlowContainer.GetDataString(TAG_TXN_TRN_NAME, sData);
	if ((trxType == common::INSTALLMENT)||(sData=="Void Installment")||(sData=="Installment")) {
		strcat(a_buff, "1");
		strcat(a_buff, ",");
			}
	else {
		strcat(a_buff, "0");
		strcat(a_buff, ",");
	}
// Campaign name
		sData = "";
		m_FlowContainer.GetDataString(TAG_TXN_INSTALLMENT_FEES, sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");
		// Installment months
		sData = "";
		m_FlowContainer.GetDataString(TAG_TXN_INSTALLMENT_PERIOD, sData);
		strcat(a_buff, sData.c_str());
		strcat(a_buff, ",");

// END
	char tmpBuf[10];
	memset(tmpBuf, 0, sizeof(tmpBuf));
	sprintf(tmpBuf, "%c", ETX);
	strcat(a_buff, tmpBuf);
	DBGF_TRACE("EMAD Cashier Response : %s", a_buff);
	return strlen(a_buff);
}
bool BaseFlow::isConsecutive(std::string pan){
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}
	int result=0;
	int TotalApprvoedTxns = 0;
	TotalApprvoedTxns = acquirer->GetApprovedTransactionCount();
	transaction::GenericDataContainer approvedTxnData;
	bool formFirst= true;
	long txnInfo = 0;
	int panCount =0;
	std::string sPanCount ="2";
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_PANCOUNT), sPanCount);
	panCount = std::stoi(sPanCount);
	while(TotalApprvoedTxns--)
	{
		 approvedTxnData.Reset();
		 txnInfo = 0;
		 bool adviceAvailable = false;
		 if((result = acquirer->FetchApprovedTxn(approvedTxnData, adviceAvailable,formFirst)) != SUCCESS)
			 return false;

		 if(!adviceAvailable)
			 return false;

		 //--HSHM--190418-- need to check if the trx is reversed if yes skip
		 approvedTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
		 if((txnInfo & TXN_INFO_REVERSAL)||(txnInfo & TXN_INFO_REPEAT_REVERSAL) /*|| (txnInfo & TXN_INFO_VOIDED) /*|| (txnInfo & TXN_INFO_COMPLETED_OFFLINE)*/)
			   continue;

		 int trxType = common::UNDEFINED;
		 approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE, trxType);
		 if(trxType == common::VOID || trxType == common::PRE_AUTH)
			 continue;

		 std::string cardPan ="";
		 approvedTxnData.GetDataString(TAG_CARD_PAN, cardPan);

		 if(pan == cardPan){
			 panCount--;
			 if(panCount <=0)
				 return true;
		 }
	}

	return false;
}
bool BaseFlow::GetBaseAmount() {

	AmountEntryViewController avc;

	avc.setMinAmount(1L);
	avc.setMaxAmount(MAX_AMOUNT);
	avc.setTitle(params.name);

	avc.execute();

	bool bRet = false;

	switch(avc.getReturnType()) {
	case VC_EVT_RET_VALUE: {
			setBaseAmount(avc.getAmount());
			bRet = true;
		}
	case VC_EVT_RET_CANCEL:
	case VC_EVT_RET_TIMEOUT:
	default:
		break;
	}

	return bRet;
}
bool BaseFlow::isRussianBinMasterCard(std::string pan) //--Mirna--160322
{
	ifstream inFile;
	std::string path = "./flash/MasterCard_Russian_BINs_Rejected.TXT";
	inFile.open(path);

	if (!inFile.is_open()) {
		DBGF_ERROR("Failed to open rejected Russian bins file");
		showError("File couldn't be opened");
		return true;

	}

//	std::string bin;
	std::string line;

	//bin = pan.substr(0, 6);

	//while (inFile >> line)
	while(std::getline(inFile, line))
	{

		line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());
		//if (bin == line)
		if(0==pan.find(line))
		{
			inFile.close();
			return true;
		}
	}
	inFile.close();
	return false;

}
} // namespace RefPayApp

