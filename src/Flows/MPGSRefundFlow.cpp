#if 1
/*


* MPGSRefundFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "MPGSRefundFlow.h"
#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\MPGSRefund.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework/AppComponents/Acquirer/CIBAcquirer/AcquirerError.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
//--EMAD--180423--
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"

using namespace netutils;
using namespace cashier;

namespace RefPayApp {

MPGSRefundFlow::MPGSRefundFlow() : BaseFlow() {


	params.type = common::MPGS_REFUND;
	params.name = "Refund";
	m_ptr_MPGSrefund=NULL;
	mTransaction_result=false;//--HSHM--200518--
	mCardResult=false;//--HSHM--200518--
#ifndef SEE_UX
	mVendingResult=true;//--HSHM--200518--
#else
	mVendingResult=false;
#endif
	std::string strConfigParam;
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantName=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantAddress=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}

	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCity=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCountry=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::MPGS_REFUND);//--HSHM--071117--use container

    params.name = "Refund";
    //params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_REFUND));//--HSHM--071117--use container


}

MPGSRefundFlow::~MPGSRefundFlow() {

	if(m_ptr_MPGSrefund)
	{
		delete m_ptr_MPGSrefund;
		m_ptr_MPGSrefund=NULL;
	}
}

FlowReturn MPGSRefundFlow::execute() {

	m_FlowContainer.SetDataLong(TAG_TXN_INFO,  0L);

	if(CheckBATBar()){
		return FLOW_RET_FAIL;
	}

	if(CheckTMSStatus()){
		return FLOW_RET_FAIL;
	}

	if(utility::util::CheckSettelmentStatus()){
		return FLOW_RET_FAIL;
	}

	if(false==PrepareFlowExecution())
	{
		DBGF_ERROR("Refund not allowed");
		//showError("Refund Not Allowed for the Terminal");
		return FLOW_RET_FAIL;
	}

	m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
	//if(!GetBaseAmount())
		//return FLOW_RET_CANCEL;

	std::string totalAmt = params.totalAmount.GetValue();


	// amricana

	std::string refNum = "";
	m_FlowContainer.GetDataString(TAG_TXN_ECR_REF_NUM,  refNum);


	//--EMAD--180423--
	std::string PartialRefund="";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_PARTIAL_REFUND, PartialRefund);
	PresentCardViewController presentCardVC(params, &m_FlowContainer);

	if (PartialRefund == "1") {
		if (!GetTrxnData()) {
			return FLOW_RET_FAIL;
		}
	}
	else {
		if(refNum != ""){
			SerialComm* lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Waiting for Card");
		}
		//TODO: Update params from Card reader
		presentCardVC.execute();

		if (presentCardVC.isCancelled()) {
			return FLOW_RET_CANCEL;
		}

		if (presentCardVC.isCardAvailable() == false) {

			if (presentCardVC.isCancelled()) {
				return FLOW_RET_CANCEL;
			} else {
				DBGF_ERROR("Failed to process card");
				showError("Card not accepted");
				return FLOW_RET_FAIL;
			}
		}

		presentCardVC.populate(params);
		DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());

		DBGF_TRACE("continue card Processing");
		//Do any additional amount entry scenarios
		// continue transaction
		presentCardVC.updateParams(params);

		if (params.cardPAN.size() <= 0) {
			DBGF_ERROR("Failed to process card");
			showError("Enter Card TimeOut");
			return FLOW_RET_FAIL;
		}
		if (false == PrepareCardFlowExecution()) {
			DBGF_ERROR("Refund not allowed");
			//showError("Refund Not Allowed for this Card");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_FAIL;
		}

		int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;

		m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

		m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC, 0);


		//Abdelazim--#879--040625
		std::string strConfig="";
		if(AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CIB_CARDS, strConfig)
				== true && (strConfig != "NA")&& (strConfig == "1"))
		{
			//CIB Cards

			if(!utility::util::checkCIBCards(params.cardPAN))
			{

				showError("Card not allowed T55 ");
				presentCardVC.alertRemoveCard();
				return FLOW_RET_CANCEL;
			}
		}

		//EGPBIN
		if (checkEGPBIN(cardEntryMode)) {
			showError("PLEASE USE EGP APP!");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_CANCEL;
		}
		//

		/*if (cardEntryMode != card::ICard::CTLS){
		 //check for dcc
		 IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		 if (acquirer == NULL) {
		 DBGF_TRACE("Acquirer is not setup");
		 return FLOW_RET_FAIL;
		 }
		 m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC,  0);
		 if(utility::util::checkDCC(params.cardPAN.substr(0,6))){
		 int result = acquirer->GetExchangeRate(m_FlowContainer);
		 if(result == CANCEL_TXN){
		 return FLOW_RET_CANCEL;
		 }
		 }
		 }*/
		if (refNum != "") {
			SerialComm* lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Processing Card");
		}
		DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());
		if (presentCardVC.continueCardProcessing() != CARD_SUCCESS) {
			showError("Card not accepted");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_FAIL;
		}

		presentCardVC.populate(params);
		showProgress();
	} //end of else

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating refund");
	if(refNum != ""){
		SerialComm* lSerCom = SerialComm::GetInstance();
		lSerCom->SendMessage("Processing Transaction");
	}

	m_ptr_MPGSrefund=new vfiafc::MPGSRefund(params,&m_FlowContainer);////--HSHM--200518--

	int extendedError = 0;
	bool result = false;
	int cardresult = FLOW_RET_FAIL;
	result = m_ptr_MPGSrefund->execute(extendedError);//purchase.execute(extendedError);
	mTransaction_result=result;//--HSHM--200518--

	//--EMAD--180423--
	if (PartialRefund != "1") {
		cardresult = presentCardVC.completeCardProcessing();
		mCardResult = (cardresult == CARD_SUCCESS); //--HSHM--200518--

		if (cardresult != CARD_SUCCESS) //should be considered failed if card decision failed or the flow result is failure
		{
			DBGF_TRACE("refund failed, error = %d", extendedError);
			std::string statusAdditionalText;
			m_FlowContainer.GetDataString(
					TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT,
					statusAdditionalText);
			showError(statusAdditionalText);
			flowResult = FLOW_RET_FAIL;

		}

		else {
			showSuccessMessage("Approved");
			flowResult = FLOW_RET_OK;
		}
	}
	else
	{
		std::string RespCode="";
		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_CODE, RespCode);
		if(RespCode=="00")
		{
		mCardResult=true;
		flowResult = FLOW_RET_OK;
		}
		else
		{
			mCardResult=false;
			flowResult = FLOW_RET_FAIL;
		}
	}

	//--HSHM--200518--
#ifndef SEE_UX
	doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
#endif
	//--EMAD--180423--
	if (PartialRefund != "1")
	presentCardVC.alertRemoveCard();

	return flowResult;
}
void MPGSRefundFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_MPGSrefund)
		return;
    DBGF_TRACE("DisplayProcessing...");

    generic::StatusVC::displayWaitingStatus(params.name,tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

    /*generic::StatusVC statusMsg;
    statusMsg.setStyle(generic::WAIT_STYLE);
    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
    statusMsg.executeAsMessage();*/
	m_ptr_MPGSrefund->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed
	if(mTransaction_result&&mCardResult&&mVendingResult)//--HSHM--190418--
	{

		   LOGF_TRACE("check if update Batch open time needed");
		   std:string batchOpenTime;
		   std::string currTime;
		   AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);

			long long ll_batchOpenTime=0L;

			if(  batchOpenTime.empty()||
				 (false==utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10)) ||
				 (ll_batchOpenTime==0L))
			{
				LOGF_TRACE("need to update Batch open time: %s",batchOpenTime.c_str());

				//utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);

				utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);
				utility::getCurrentDateTime(utility::HHMMSS, currTime);
				batchOpenTime=batchOpenTime+currTime;
				if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))
				{
					LOGF_TRACE("Failed to set  Batch open time: %s",batchOpenTime.c_str());
				}
			}
			else
			{
				LOGF_TRACE("no need to update Batch open time: %s",batchOpenTime.c_str());

			}

	}


}
bool MPGSRefundFlow::GetBaseAmount() {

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



bool MPGSRefundFlow::PrepareFlowExecution()//--HSHM--071117--
{
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : MPGSRefundFlow::PrepareFlowExecution");
//-is flow allowed
	/*std::string str;
	unsigned char ch_hex=0;
    str.clear();
    std::string hexValue;
    if ((mConfigProvider->get(config::CONFIG_TERMINAL_PURCHASE_ENABLED, str)==false) || (str == "NA"))
    {
    	LOGF_TRACE("Failed to get if purchase enabled");
    	return false;

    }
    if((utility::bcd::ascii_to_hex(str.at(0),ch_hex)==false) || (ch_hex==0))
    {
    	LOGF_TRACE("Failed to get if purchase disabled");
    	return false;
    }*/
//- check if password entry needed
//- get terminal supported interfaces
//- get flow supported interfaces
//- set supported interfaces in the container
//-


	std::string allowedServices ="";

	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES), allowedServices);
	char service='0';

	if(allowedServices.size() >common::RefundService)
		service = allowedServices[common::RefundService];

	if(service == '0'){
		std::string message = params.name + " Not Allowed for the Terminal";
		showError(message);
		return false;
	}



	if(service =='3' || service == '4'){
		if(!utility::util::checkPassword(common::REFUND))
			return false;
	}
return true;
}

bool MPGSRefundFlow::PrepareCardFlowExecution()//--HSHM--071117--
{
	LOGF_TRACE("Begin : MPGSRefundFlow::PrepareCardFlowExecution");


	std::string allowedServices ="";

	AppComponents::getInstance()->getConfig()->get(config::CONFIG_CARD_GLOBAL_SERVICES,allowedServices);

	char cardService='0';

	if(allowedServices.size() >common::RefundService)
		cardService = allowedServices[common::RefundService];

	if(cardService == '0'){
		std::string message = params.name + " Not Allowed for This Card";
		showError(message);
		return false;
	}

	if(cardService =='3' || cardService == '4'){
		if(!utility::util::checkPassword(common::REFUND))
			return false;
	}

	if(allowedServices.size() >common::ConsecutiveService)
		cardService = allowedServices[common::ConsecutiveService];

	std::string terminalAllowedServices ="";

	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES), terminalAllowedServices);
	char service='0';
	if(terminalAllowedServices.size() >common::ConsecutiveService)
		service = terminalAllowedServices[common::ConsecutiveService];
	if(service =='1' && cardService =='1')
	{
	 if(isConsecutive(params.cardPAN))
	 {
		 //consecutive transaction
		 DBGF_TRACE("Purchase failed, Consecutive Transaction");
		showError("Consecutive Transaction");

		return false;
	 }
	}

return true;
}
bool MPGSRefundFlow::checkEGPBIN(int cardEntryMode){

	std::string egpBin ="";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_EGPBIN,egpBin);
	if(egpBin == "1"){
		std::string currencyCode ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_CODE,currencyCode);
		if(currencyCode == "818")
			return false;

		if(cardEntryMode == card::ICard::CONTACT || cardEntryMode == card::ICard::CTLS){
					std::string binarydata="";
					if(m_FlowContainer.GetDataBinary(TAG_CARD_5F28_ISS_COUNTRY_CODE, binarydata) == transaction::TAG_FOUND)
					{
						 char asciidata[5];
						 memset(asciidata,0,sizeof(asciidata));
						utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)binarydata.c_str(),2);
						int code = 0;
						code = atoi((const char*)asciidata);
						if(code == 818){
							if(!utility::util::checkDCCFullPan(params.cardPAN,1)){
								string newBin ="\r\n"+ params.cardPAN.substr(0,8);
								FILE* fp = fopen("./flash/DCCLOCALBINS.TXT","a");
								fputs(newBin.c_str(), fp);
								fclose(fp);
							}
							return true;
						}
					}
				}

		if(!utility::util::checkDCCFullPan(params.cardPAN,1))
			return true;




	}
	return false;
}
bool MPGSRefundFlow::GetTrxnData() {		//--EMAD--180423--
	bool ret=false;
	generic::TextInputViewController textInput;
	textInput.setTitle(params.name);
	textInput.setHeader("Enter Order Number");
	textInput.setInputType(presentation::INPUT_NUMBERS);
	string lastOrderID;
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_MPGS_ORDER_ID,lastOrderID);
#ifdef _DEBUG
	textInput.setData(lastOrderID);
#endif
	textInput.execute();
		switch(textInput.getReturnType())
		{
		case VC_EVT_RET_YES:
		{
			params.OrderId=textInput.getData();
			DBGF_TRACE("orderID  %s",params.OrderId.c_str());
			if(params.OrderId.length()<=0){
				generic::AlertMessageViewController::displayError(params.name, "Invalid input!!");
				return false;
			}
			m_FlowContainer.SetDataString(TAG_ACQ_MPGS_OrderId, params.OrderId);
			ret=true;
		}
		break;
		case VC_EVT_RET_CANCEL:
		case VC_EVT_RET_TIMEOUT:
		case VC_EVT_RET_NO:
		default:
		break;
		}
	return ret;
}
} /* namespace RefPayApp */
#endif
