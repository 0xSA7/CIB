/*
 * PurchaseFlow.cpp
 *
 *  Created on: May 10, 2023
 *      Author: Ahmed Elshal
 */

#include "PurchaseCarrefourFlow.h"

#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\Purchase.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"

#include "Framework\Core\Utilities\bcd_utils.h"//--HSHM--071117--

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework/Core/Communication/FTP_Com_Util.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework/AppComponents/Acquirer/CIBAcquirer/AcquirerError.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
#include <iomanip>
using namespace netutils;
using namespace cashier;
namespace RefPayApp {

PurchaseCarrefourFlow::PurchaseCarrefourFlow(bool bOffline) : BaseFlow(), allowedCashback(false), allowedTips(false) {
	// TODO Auto-generated constructor stub
	m_ptr_purchase=NULL;
	mTransaction_result=false;//--HSHM--200518--
	mCardResult=false;//--HSHM--200518--
#ifndef SEE_UX
	mVendingResult=true;//--HSHM--200518--
#else
	mVendingResult=false;
#endif
	std::string strConfigParam ="";


	if(bOffline == true)  //EID 250219
	{
		 params.type = common::PURCHASE_OFFLINE;
		 m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::PURCHASE_OFFLINE);
		 params.name = "Offline Sale";
		 m_bOffline = true;
	}
	else
	{
		params.type = common::PURCHASE;
	    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::PURCHASE);//--HSHM--071117--use container
	    params.name = "Sale";
	    m_bOffline = false;
	}

	strConfigParam.clear();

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
   // params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);
    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, params.name);//--HSHM--071117--use container
}

PurchaseCarrefourFlow::~PurchaseCarrefourFlow() {
	// TODO Auto-generated destructor stub
	if(m_ptr_purchase)
	{
		delete m_ptr_purchase;
		m_ptr_purchase=NULL;
	}
}

void PurchaseCarrefourFlow::setStartEMVTrxTags(){
	DBGF_TRACE("CarrefourLog setStartEMVTrxTags");
	CashierMngr* cashierMngr = CashierMngr::GetInstance();

	m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 1);
	//Set 9F02 Amount
	m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT,  params.baseAmount);
	m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT,  params.totalAmount);

	//5F2A Transaction Currency Code
	common::TLV tlv = cashierMngr->getTLV("5F2A");
	DBGF_TRACE("CarrefourLog 5F2A: %s",tlv.value.c_str());
	m_FlowContainer.SetDataString(TAG_TXN_DCC_CURRENCY_CODE, tlv.value);
	std::string hexValue;
	std::stringstream strm;
	strm.str(std::string());
	hexValue.clear();

	strm << std::setw(4) << std::setfill('0') << std::right << tlv.value;

	utility::bcd::ascii_to_hex_buffer(strm.str(), hexValue);
	DBGF_TRACE("CarrefourLog 5F2A_H: %s",hexValue.c_str());
	m_FlowContainer.SetDataBinary(TAG_CARD_5F2A_TRANS_CURRENCY, hexValue.length(), hexValue.c_str());



	common::TLV tlvDate = cashierMngr->getTLV("9A");
	DBGF_TRACE("CarrefourLog 9A: %s",tlvDate.value.c_str());
	m_FlowContainer.SetDataString(TAG_TXN_DATE, tlvDate.value);

	common::TLV tlvTime = cashierMngr->getTLV("9F21");
	DBGF_TRACE("CarrefourLog 9F21: %s",tlvTime.value.c_str());
	m_FlowContainer.SetDataString(TAG_TXN_TIME, tlvTime.value);
}

void PurchaseCarrefourFlow::setUpdateEMVTrxTags(){

	DBGF_TRACE("CarrefourLog setUpdateEMVTrxTags");
	CashierMngr* cashierMngr = CashierMngr::GetInstance();

	//Set 9F02 Amount
	common::TLV tlvAmount = cashierMngr->getTLV("9F02");
	DBGF_TRACE("CarrefourLog 9F02: %s",tlvAmount.value.c_str());
	if(tlvAmount.len !=0){
		m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC, 1);
		DBGF_TRACE("CarrefourLog tag: 9F02, tagValue: %s",tlvAmount.value.c_str());

		  unsigned long long amt = std::stoull(tlvAmount.value.c_str(), NULL, 10);
		DBGF_TRACE("CarrefourLog amount %ul ",amt);
		common::Amount dccAmount = amt;
		m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT, amt);
	}

	//5F2A Transaction Currency Code
	common::TLV tlv = cashierMngr->getTLV("5F2A");
	DBGF_TRACE("CarrefourLog 5F2A: %s",tlv.value.c_str());
	if(tlv.len!=0){

		m_FlowContainer.SetDataString(TAG_TXN_DCC_CURRENCY_CODE, tlv.value);
		std::string hexValue;
		std::stringstream strm;
		strm.str(std::string());
		hexValue.clear();

		strm << std::setw(4) << std::setfill('0') << std::right << tlv.value;
		utility::bcd::ascii_to_hex_buffer(strm.str(), hexValue);
		m_FlowContainer.SetDataBinary(TAG_CARD_5F2A_TRANS_CURRENCY, hexValue.length(), hexValue.c_str());
	}

}

FlowReturn PurchaseCarrefourFlow::execute() {
	CashierMngr* cashierMngr = CashierMngr::GetInstance();
	setStartEMVTrxTags();


	m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC, 0);

	//--HSHM--071117-- add check if the flow is allowed and get terminal configuration
	if(false==PrepareFlowExecution())
	{
		if( params.type == common::PURCHASE){
			DBGF_ERROR("Sale not allowed");
			//showError("Sale Not Allowed for the Terminal");
		}else{
			DBGF_ERROR("Offline Sale not allowed");
			//showError("Offline Sale Not Allowed for the Terminal");
		}
		cashierMngr->endErrorResponse(common::TRANSACTION_NOT_ALLOWED);

		return FLOW_RET_CANCEL;
	}

	//---
	showProgress();
	DBGF_TRACE("Process card reading");


	//
	//TODO: Update params from Card reader
	PresentCardViewController presentCardVC(params,&m_FlowContainer);
	presentCardVC.execute();

	if(presentCardVC.isCancelled()) {
		cashierMngr->endErrorResponse(common::USER_CANCELLED);
		return FLOW_RET_CANCEL;
	}

	if (presentCardVC.isCardAvailable() == false) {

		if(presentCardVC.isCancelled()) {
			cashierMngr->endErrorResponse(common::USER_CANCELLED);
			return FLOW_RET_CANCEL;
		}
		else {
			DBGF_ERROR("Failed to process card");
			showError("Card not accepted");
			cashierMngr->endErrorResponse(common::CARD_IS_NOT_SUPPORTED);
			return FLOW_RET_CANCEL;
		}
	}

	presentCardVC.populate(params);
	//TODO based on the pan check the service availability
	if(params.cardPAN.size() <=0){
		DBGF_ERROR("Failed to process card");
		showError("Enter Card TimeOut");
		cashierMngr->endErrorResponse(common::TIME_OUT);
		return FLOW_RET_CANCEL;
	}



	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if (cardEntryMode == card::ICard::MSR){
		cashierMngr->sendSwipeCardResponse(&m_FlowContainer);
		return FLOW_RET_OK;
	}


	cashierMngr->sendInsertCardResponse(&m_FlowContainer);

	SerialComm* lSerCom = SerialComm::GetInstance();
	std::string ack = "";
	do{
		platform::PlatformDependencyOwner::getStub().sleep(1000);
		ack = lSerCom->ReceiveCarrefour();
	}while(ack == "05" || ack == "06");
	lSerCom->setACK(ack);



	cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;
	m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if (cardEntryMode == card::ICard::CONTACT || cardEntryMode == card::ICard::CTLS){
		DBGF_TRACE("CarrefourLog  now sendAmountDOLResponse");
		cashierMngr->sendDOLResponse(&m_FlowContainer);
	}


	int index =0;
	std::string message ="";
	bool waitForGetEMVTrx =true;
	do{
		DBGF_TRACE("CarrefourLog from purchase wait for ack");
		platform::PlatformDependencyOwner::getStub().sleep(1000);
		message = lSerCom->ReceiveCarrefour();
		if(message.size() == 2)
			lSerCom->setACK(message);
		index++;
	}while(message.size()<=2 && index <60);

	lSerCom->SendACK();

	if(message.size() <=2){
		cashierMngr->endErrorResponse(common::INVALID_RESPONSE);
		return FLOW_RET_CANCEL;
	}

	cashierMngr->Execute(message);

	if(cashierMngr->getCommandType() == common::CommandType::STOP_EMV_TRX){
		return FLOW_RET_CANCEL;
	}


	if(cashierMngr->getCommandType() == common::CommandType::SELECT_CURRENCY){

		//cashierMngr->selectCurrency();

		index =0;
		std::string message ="";
		bool waitForGetEMVTrx =true;
		do{
			DBGF_TRACE("CarrefourLog from purchase wait for ack");
			platform::PlatformDependencyOwner::getStub().sleep(1000);
			message = lSerCom->ReceiveCarrefour();
			if(message.size() == 2)
				lSerCom->setACK(message);
			index++;
		}while(message.size()<=2 && index <120);

		lSerCom->SendACK();

		if(message.size() <=2)
			return FLOW_RET_CANCEL;

		cashierMngr->Execute(message);

	}

	setUpdateEMVTrxTags();

	DBGF_TRACE("continue card Processing");
	//Do any additional amount entry scenarios


	 // continue transaction
	presentCardVC.updateParams(params);
	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());


	if(presentCardVC.continueCardProcessing()!=CARD_SUCCESS)
	{
		showError("Card not accepted");
		presentCardVC.alertRemoveCard();
		cashierMngr->endErrorResponse(common::CARD_IS_NOT_SUPPORTED);
		return FLOW_RET_CANCEL;
	}

	presentCardVC.populate(params);
	showProgress();


	if (cardEntryMode == card::ICard::CONTACT || cardEntryMode == card::ICard::CTLS){
			DBGF_TRACE("CarrefourLog  now sendOnlineDOLResponse");
			cashierMngr->sendDOLResponse(&m_FlowContainer);
	}


	index =0;
	message ="";
	waitForGetEMVTrx =true;
	do{
		DBGF_TRACE("CarrefourLog from purchase wait for ack");
		platform::PlatformDependencyOwner::getStub().sleep(1000);
		message = lSerCom->ReceiveCarrefour();
		if(message.size() == 2)
			lSerCom->setACK(message);
		index++;
	}while(message.size()<=2 && index <120);

	lSerCom->SendACK();

	if(message.size() <=2){
		cashierMngr->endErrorResponse(common::CARD_IS_NOT_SUPPORTED);
		return FLOW_RET_CANCEL;
	}

	cashierMngr->Execute(message);
	if(cashierMngr->getCommandType() == common::CommandType::STOP_EMV_TRX){
		return FLOW_RET_CANCEL;
	}


	common::TLV tlv = cashierMngr->getTLV("8A");

	std::string hexValue;
	std::stringstream strm;
	strm.str(std::string());
	hexValue.clear();

	strm << std::setw(4) << std::setfill('0') << std::right << tlv.value;
	utility::bcd::ascii_to_hex_buffer(strm.str(), hexValue);
	m_FlowContainer.SetDataBinary(TAG_CARD_8A_RESP_CODE, hexValue.length(), hexValue.c_str());

	presentCardVC.completeCardProcessing();
	//mCardResult=(cardresult==CARD_SUCCESS);//--HSHM--200518--

	if (cardEntryMode == card::ICard::CONTACT || cardEntryMode == card::ICard::CTLS){
		DBGF_TRACE("CarrefourLog  now sendResponseDOLResponse");
		cashierMngr->sendDOLResponse(&m_FlowContainer);
	}


//	presentCardVC.alertRemoveCard();
	return FLOW_RET_OK;
}

void PurchaseCarrefourFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_purchase)
			return;

	    DBGF_TRACE("DisplayProcessing...");
	    generic::StatusVC::displayWaitingStatus(params.name,tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

	    /*generic::StatusVC statusMsg;
	    statusMsg.setStyle(generic::WAIT_STYLE);
	    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
	    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
	    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
	    statusMsg.executeAsMessage();*/
		m_ptr_purchase->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed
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
		int WrkeyResult = m_ptr_purchase->CheckWorkingKey();//--HSHM--200518-- purchase.CheckWorkingKey();

}
bool PurchaseCarrefourFlow::processOffline(vfiafc::Purchase &txn) {
	
	std::string refNum = "";
	m_FlowContainer.GetDataString(TAG_TXN_ECR_REF_NUM,  refNum);
	if(refNum != ""){
		SerialComm* lSerCom = SerialComm::GetInstance();
		lSerCom->SendMessage("Waiting for AUTH CODE");
	}

	std::string strAuthCode;
	if(!processAuthCode(strAuthCode))
		return false;
	//CashierMngr* cashierMgr = CashierMngr::GetInstance();
	//if(cashierMgr->isCashierTxn())
		//strAuthCode = cashierMgr->GetCashierData(CASHIER_DATA_AUTHCODE);

	/*std::string strAuthCode;
	if(!processAuthCode(strAuthCode))
		return false;*/
		
	showProgress();

	DBGF_TRACE("processOffline");
	if(refNum != ""){
			SerialComm* lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Processing Transaction");
		}
	if(!txn.registerOffline(strAuthCode)) {
		DBGF_TRACE("ContinueOffline failed");
		return false;
	}
			
	return true;
}

bool PurchaseCarrefourFlow::processCashbackAmount() {

	bool success = false;

	std::string txnName = tr(UI_STR_PURCHASE);
	AmountEntryViewController amountCashBackVC;

	amountCashBackVC.setMinAmount(0L);
	amountCashBackVC.setMaxAmount(MAX_AMOUNT);
	amountCashBackVC.setTitle(txnName);
	amountCashBackVC.setHeader(tr(UI_STR_CASHOUT_AMOUNT_MESSAGE));

	ostringstream strm;
	strm << tr(UI_STR_TRANSACTION_PURCHASE) << " " << params.baseAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);
	amountCashBackVC.setMessage(strm.str());

	do {
		amountCashBackVC.execute();

		switch(amountCashBackVC.getReturnType()) {
		case VC_EVT_RET_CANCEL:
			break;

		case VC_EVT_RET_TIMEOUT:
			break;

		case VC_EVT_RET_VALUE: {
				common::Amount cashAmt(amountCashBackVC.getAmount());
				unsigned long long cashAmount = cashAmt;
				DBGF_TRACE("cashAmount [%s]", cashAmt.GetValue().c_str());

				if (cashAmount > 0) {
					params.cashoutAmount = cashAmount;
					params.totalAmount += params.cashoutAmount;
				}
				DBGF_TRACE("Total Amount [%s]", params.totalAmount.GetValue().c_str());
				success = true;
			}
			break;
		default:
			break;
		} //switch

		break;

		// continue only in exception scenario
	} while(1);

	return success;
}
bool PurchaseCarrefourFlow::ProcessOfflineAmount() {

	bool success = false;

	std::string txnName = tr(UI_STR_PURCHASE);
	AmountEntryViewController amountOfflineVC;

	amountOfflineVC.setMinAmount(0L);
	amountOfflineVC.setMaxAmount(MAX_AMOUNT);
	amountOfflineVC.setTitle(txnName);
	amountOfflineVC.setHeader(tr(UI_STR_AMOUNT_ENTRY_HEADER));

	ostringstream strm;
	strm << tr(UI_STR_TRANSACTION_PURCHASE) << " " << params.baseAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);
	amountOfflineVC.setMessage(strm.str());

	do {
		amountOfflineVC.execute();

		switch(amountOfflineVC.getReturnType()) {
		case VC_EVT_RET_CANCEL:
			break;

		case VC_EVT_RET_TIMEOUT:
			break;

		case VC_EVT_RET_VALUE: {
				common::Amount offlineAmt(amountOfflineVC.getAmount());
				unsigned long long offlineAmount = offlineAmt;
				DBGF_TRACE("offlineAmount [%s]", offlineAmt.GetValue().c_str());

				std::string strConfigParam="";
				unsigned long long minAmount=0;
				if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_MINAMT, strConfigParam)==true) ){
					minAmount = std::stoull(strConfigParam);
				}
				if (offlineAmount >= minAmount) {
					params.baseAmount = offlineAmount;
					params.totalAmount = offlineAmount;
					DBGF_TRACE("Total Amount [%s]", params.totalAmount.GetValue().c_str());


					m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT,  params.baseAmount);
					m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT,  params.totalAmount);
					success = true;
				}else{
					common::Amount amt(strConfigParam);

					generic::AlertMessageViewController::displayError("Invalid Amount", "Amount must be greater than "+ amt.GetFormattedValue());
					success = false;
				}

			}
			break;
		default:
			break;
		} //switch

		break;

		// continue only in exception scenario
	} while(1);

	return success;
}
bool PurchaseCarrefourFlow::processTipAmount() {

	bool success = false;
	// Get the base amount from the user
	AmountEntryViewController amountVC;

	amountVC.setMinAmount(0L);
	amountVC.setMaxAmount(MAX_AMOUNT);
	amountVC.setTitle(tr(UI_STR_PURCHASE));
	amountVC.setHeader(tr(UI_STR_TIP_AMOUNT));

	amountVC.execute();

	switch(amountVC.getReturnType()) {
	case VC_EVT_RET_CANCEL:
		break;

	case VC_EVT_RET_TIMEOUT:
		break;

	case VC_EVT_RET_VALUE: {
		common::Amount tipAmt(amountVC.getAmount());
		params.tipAmount = tipAmt;
		params.totalAmount += params.tipAmount;
		success = true;
		break;
	}
	default:
		break;
	}

	return success;
}

void PurchaseCarrefourFlow::setTipsAllowedStatus(bool status) {
	allowedTips =  status;
}

void PurchaseCarrefourFlow::setCashbackAllowedStatus(bool status) {
	allowedCashback =  status;
}
bool PurchaseCarrefourFlow::PrepareFlowExecution()//--HSHM--071117--
{
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : PurchaseFlow::PrepareFlowExecution");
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

	if(allowedServices.size() >common::SaleService)
		service = allowedServices[common::SaleService];

	if(service == '0'){
		std::string message = params.name + " Not Allowed for the Terminal";
		showError(message);
		return false;
	}
	/*if(service ==2 || service == 4){
		 params.type = common::PURCHASE_OFFLINE;
		 m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::PURCHASE_OFFLINE);
		 params.name = "Offline Sale";
		 m_bOffline = true;
	}*/

	if(service =='3' || service == '4'){
		if(!utility::util::checkPassword(common::PURCHASE))
			return false;
	}
return true;
}

bool PurchaseCarrefourFlow::PrepareCardFlowExecution()//--HSHM--071117--
{
	LOGF_TRACE("Begin : PurchaseFlow::PrepareCardFlowExecution");


	std::string allowedServices ="";

	AppComponents::getInstance()->getConfig()->get(config::CONFIG_CARD_GLOBAL_SERVICES,allowedServices);

	char cardService='0';
	int serviceType= common::SaleService;
	if( params.type == common::PURCHASE_OFFLINE)
		serviceType= common::OfflineService;

	if(allowedServices.size() >serviceType)
		cardService = allowedServices[serviceType];

	if(cardService == '0'){
		std::string message = params.name + " Not Allowed for This Card";
		showError(message);
		return false;
	}

	if(cardService =='2' || cardService =='4'){
		 params.type = common::PURCHASE_OFFLINE;
		 m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::PURCHASE_OFFLINE);
		 params.name = "Offline Sale";
		 m_bOffline = true;
	}

	if(cardService =='3' || cardService == '4'){
		if(!utility::util::checkPassword(params.type))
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
int PurchaseCarrefourFlow::retryError65(vfiafc::Purchase &txn) {

	m_FlowContainer.SetDataInt(TAG_TXN_IS_RETRY,1);
	showProgress();
	DBGF_TRACE("Process card reading");

	//TODO: Update params from Card reader
	PresentCardViewController presentCardVC(params,&m_FlowContainer);
	presentCardVC.execute();

	if(presentCardVC.isCancelled()) {
		return FLOW_RET_CANCEL;
	}

	if (presentCardVC.isCardAvailable() == false) {

		if(presentCardVC.isCancelled()) {
			return FLOW_RET_CANCEL;
		}
		else {
			DBGF_ERROR("Failed to process card");
			showError("Card not accepted");
			return FLOW_RET_FAIL;
		}
	}

	presentCardVC.populate(params);

	presentCardVC.updateParams(params);
	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());

	if(presentCardVC.continueCardProcessing()!=CARD_SUCCESS)
	{
				showError("Card not accepted");
				return FLOW_RET_FAIL;
	}

	presentCardVC.populate(params);
	showProgress();

	int extendedError = 0;
	bool result = false;
	int cardresult = FLOW_RET_FAIL;
	result = m_ptr_purchase->execute(extendedError);//purchase.execute(extendedError);
	mTransaction_result=result;//--HSHM--200518--

	cardresult = presentCardVC.completeCardProcessing();
	mCardResult=(cardresult==CARD_SUCCESS);//--HSHM--200518--

	return mCardResult;
}
} /* namespace RefPayApp */
