/*
 * PurchaseFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "PurchaseFlow.h"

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
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework/Core/Communication/FTP_Com_Util.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework/AppComponents/Acquirer/CIBAcquirer/AcquirerError.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/Core/Card/CardValidator.h"

#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"

#include "Framework/AppComponents/Acquirer/IPN_Tags.h"
#include <cmath>
//#include "Flows/IPNSaleFlow.h"

using namespace netutils;
using namespace cashier;
using namespace config;
using namespace card;

namespace RefPayApp {

PurchaseFlow::PurchaseFlow(bool bOffline, bool bIPN) : BaseFlow(), allowedCashback(false), allowedTips(false) {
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

//	if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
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

    m_bIPN = bIPN;
}

PurchaseFlow::~PurchaseFlow() {
	// TODO Auto-generated destructor stub
	if(m_ptr_purchase)
	{
		delete m_ptr_purchase;
		m_ptr_purchase=NULL;
	}
}

FlowReturn PurchaseFlow::execute() {

	m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT,  params.baseAmount);
	m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT,  params.totalAmount);

	if(CheckBATBar()){
		return FLOW_RET_CANCEL;
	}

	//Seif test Remove later
	if(CheckTMSStatus()){
		return FLOW_RET_CANCEL;
	}

	if(utility::util::CheckSettelmentStatus()){
		return FLOW_RET_CANCEL;
	}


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
		return FLOW_RET_CANCEL;
	}
	m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
	//---
	showProgress();
	DBGF_TRACE("Process card reading");


	// amricana

	std::string refNum = "";
	m_FlowContainer.GetDataString(TAG_TXN_ECR_REF_NUM,  refNum);
	if(refNum != ""){
		SerialComm* lSerCom = SerialComm::GetInstance();
		lSerCom->SendMessage("Waiting for Card");
	}


	if(m_bIPN){
		std::string temp;
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_IPN_ENABLED), temp);
		if (temp != "1" && m_bOffline == false)
			m_FlowContainer.SetDataBool(TAG_IPN_Hide, true);
		else
			m_FlowContainer.SetDataBool(TAG_IPN_Hide, false);
	}

	//
	//TODO: Update params from Card reader
	PresentCardViewController presentCardVC(params,&m_FlowContainer);
	presentCardVC.execute();

	int instapay = 0;
	m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, instapay);
	if (instapay == card::ICard::INSTAPAY){
		 IPNSaleFlow lIPNSaleFlow;
		 return lIPNSaleFlow.execute(params.baseAmount);
	}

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
			return FLOW_RET_CANCEL;
		}
	}

	presentCardVC.populate(params);
    //TODO based on the pan check the service availability
	if(params.cardPAN.size() <=0){
		DBGF_ERROR("Failed to process card");
		showError("Enter Card TimeOut");
		return FLOW_RET_CANCEL;
	}
	if(false==PrepareCardFlowExecution())
	{
		if( params.type == common::PURCHASE){
			DBGF_ERROR("Sale not allowed");
			//showError("Sale Not Allowed for this Card");
		}else{
			DBGF_ERROR("Offline Sale not allowed");
			//showError("Offline Sale Not Allowed for This Card");
		}

		presentCardVC.alertRemoveCard();
		return FLOW_RET_CANCEL;
	}

	DBGF_TRACE("continue card Processing");
	//Do any additional amount entry scenarios

	// Get the cash-back amount if allowed
		if (allowedCashback) {
			if(!processCashbackAmount())
				return FLOW_RET_CANCEL;
		}

		// Get the tips amount if allowed
		if (allowedTips) {
			if(!processTipAmount())
				return FLOW_RET_CANCEL;
		}

		// Get CIB Cards Discount
		if(checkCIBCardsDiscount()){
			DBGF_TRACE("Applying Discount for this card");
		}
		else
		{
			DBGF_TRACE("No Discount for this card");
		}
		
	//	std::string totalAmt = params.totalAmount.GetValue();
	DBGF_TRACE("Total Amount %s", params.totalAmount.GetValue().c_str());


     // continue transaction
	presentCardVC.updateParams(params);
	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());



	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;

	m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);


	if(m_bOffline== true){

		std:string strConfig = "";
		//--Mirna--160322-- check whether it's Russian bin or not
		if(AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_REJECT_RUSSIAN_CARDS, strConfig)
				== true && (strConfig != "NA"))
		{
			if (strConfig == "1")
			{
				if (isRussianBinMasterCard(params.cardPAN) == true)
				{
					generic::AlertMessageViewController::displayError("STATUS","Card is Rejected");
					return FLOW_RET_CANCEL;
				}
			}
		}
	}

	//Abdelazim--#879--040625
	std::string cibCard = "";
	if(AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CIB_CARDS, cibCard)
			== true && (cibCard != "NA")&& (cibCard == "1"))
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
	if(checkEGPBIN(cardEntryMode)){
		showError("PLEASE USE EGP APP!");
		presentCardVC.alertRemoveCard();
		return FLOW_RET_CANCEL;
	}
//




	m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC,  0);

	/*if (cardEntryMode != card::ICard::CTLS)*/{
		//check for dcc
		IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		if (acquirer == NULL) {
			DBGF_TRACE("Acquirer is not setup");
			return FLOW_RET_CANCEL;
		}
		m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC,  0);


		std::string issuerName ="", ctlsCVMLimit ="0";
		m_FlowContainer.GetDataString(TAG_CARD_ISSUER_NAME, issuerName);

		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CTLSCVM,ctlsCVMLimit);
		long long cvm = std::stoll(ctlsCVMLimit);
		long long totalAMT = 0;
		params.totalAmount.GetValue(totalAMT);
		if( (issuerName == "MASTERCARD" || issuerName == "MAESTRO" ) && cardEntryMode == card::ICard::CTLS && totalAMT <= cvm){

		}else{
			if(utility::util::checkDCCFullPan(params.cardPAN)){

				if(refNum != ""){
					SerialComm* lSerCom = SerialComm::GetInstance();
					lSerCom->SendMessage("Getting Exchange Rate");
				}
				int result = acquirer->GetExchangeRate(m_FlowContainer);
				if(result == CANCEL_TXN){
					presentCardVC.alertRemoveCard();
					return FLOW_RET_CANCEL;
				}
			}
		}
	}

	/*if(params.type == common::PURCHASE_OFFLINE){
		long txnInfo = 0;
		m_FlowContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
		txnInfo |= TXN_INFO_COMPLETED_OFFLINE;
		m_FlowContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
	}*/

	if(refNum != ""){
		SerialComm* lSerCom = SerialComm::GetInstance();
		lSerCom->SendMessage("Processing Card");
	}
	if(presentCardVC.continueCardProcessing()!=CARD_SUCCESS)
	{
		showError("Card not accepted");
		presentCardVC.alertRemoveCard();
		return FLOW_RET_CANCEL;
	}

	presentCardVC.populate(params);
	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;
	int extendedError = 0;
	bool result = false;
	int cardresult = FLOW_RET_FAIL;


	DBGF_TRACE("Initiating purchase");
	m_ptr_purchase=new vfiafc::Purchase(params,&m_FlowContainer);//--HSHM--071117--

	if(true == m_bOffline)    //EID 250219
	{
		params.type = common::PURCHASE_OFFLINE;
		m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::PURCHASE_OFFLINE);
		params.name = "Offline Sale";

		if(processOffline(*m_ptr_purchase))
		{
			//this->mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN,params.cardPAN);
			mCardResult = true;
			flowResult = FLOW_RET_OK;

			mTransaction_result=true;

			//m_ptr_purchase->PrintMerchantCopy();
			//m_ptr_purchase->PrintCustomerCopy();
#ifndef SEE_UX
			//doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
#endif

		}
		else
		{
			//showError("Failed");
			flowResult = FLOW_RET_FAIL;
		}
	}
	else
	{

		if(refNum != ""){
			SerialComm* lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Processing Transaction");
		}
		result = m_ptr_purchase->execute(extendedError);//purchase.execute(extendedError);
		mTransaction_result=result;//--HSHM--200518--

		//
		cardresult = presentCardVC.completeCardProcessing();
		mCardResult=(cardresult==CARD_SUCCESS);//--HSHM--200518--

		std::string respCode ="";
		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_CODE,respCode);
		if(respCode =="65" && cardEntryMode == card::ICard::CTLS){
			mCardResult = this->retryError65(*m_ptr_purchase);
		}
		if (cardresult != CARD_SUCCESS)//should be considered failed if card decision failed or the flow result is failure
		{
			DBGF_TRACE("Purchase failed, error = %d", extendedError);

			std::string statusAdditionalText;
			m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
			showError("Failed\n"+statusAdditionalText,1);
			flowResult = FLOW_RET_FAIL;
		}
		else
		{
			m_FlowContainer.SetDataInt(TAG_TXN_IS_QPS,0);
			//this->mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN,params.cardPAN);

			long QPSAmt =0;
//			this->mConfigProvider->get(config::CONFIG_CARD_QUICK_PAYMENT,QPSAmt);
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_CARD_QUICK_PAYMENT,QPSAmt);

			if(std::stol(params.totalAmount.GetValue()) <= QPSAmt){
				m_FlowContainer.SetDataInt(TAG_TXN_IS_QPS,1);
			}
			showSuccessMessage("Approved");
			flowResult = FLOW_RET_OK;

			// this->AppComponents::getInstance()->getConfig()->set(CONFIG_TERMINAL_LAST_PAN,params.cardPAN);
		}

		//--HSHM--200518--
		#ifndef SEE_UX
					doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
		#endif


	}


	presentCardVC.alertRemoveCard();
	return flowResult;
}

void PurchaseFlow::doCommit()//--HSHM--200518--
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
	//			mConfigProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);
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
				//	if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))
					if (false==AppComponents::getInstance()->getConfig()->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))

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
bool PurchaseFlow::processOffline(vfiafc::Purchase &txn) {
	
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

bool PurchaseFlow::processCashbackAmount() {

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
bool PurchaseFlow::ProcessOfflineAmount() {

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
bool PurchaseFlow::processTipAmount() {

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

bool PurchaseFlow::checkCIBCardsDiscount(){

	common::Amount baseAmt = params.baseAmount;
	std::string pan = params.cardPAN;
	std::string discountParamsStr = "";
	std::string discountPrcntStr = "";
	std::string minTxnAmountStr = "";
	std::string maxDiscountAmountStr = "";
	std::string startAndEndDateStr = "";
	std::string discountStartDateStr = "";
	std::string discountEndDateStr = "";
	std::string currentDateStr;
	int discountStoredRows;
	vector <std::string> discountRecordNames;
	// std::vector<std::string> vRecordStroedPANs;
	std::string recordStroedPANs;

	if(!AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CIB_DISCOUNT, discountParamsStr)){
		return false;
	}
	
	if(!AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CIB_DISCOUNT_EXPIRE, startAndEndDateStr)){
		return false;
	}

	utility::getCurrentDateTime(utility::YYYYMMDD,currentDateStr);

	// ensure card bins is CIB
	// if(!utility::util::checkCIBCards(pan, "./flash/DISCOUNTBINS.TXT")) // remove DISCOUNTBINS.TXT by the table rows or create a function for that logic.
	// 	return false;

	std::string configId = config::CONFIG_DISC;

	//TODO: It should loop over CONFIG_DISC_BINS rows and store it into vector to be scaned then.
	config::ConfigManager * configProvider = (config::ConfigManager *)AppComponents::getInstance()->getConfig();

	configProvider->getConfigRecordCount(configId,discountStoredRows,discountRecordNames);
	// Here read discountRecordNames
	DBGF_TRACE("[checkCIBCardsDiscount] RecordNames size [%d]", discountRecordNames.size());
	std::map<std::string, std::string> searchContext;
	//Loop over here.
	for (int rowId = 1; rowId <= discountStoredRows; rowId++)
	{
		DBGF_TRACE("[checkCIBCardsDiscount] %s Selecting Row [%d]",configId.c_str(), rowId);
		searchContext.clear();
		recordStroedPANs.clear();
		// here 1 will be the iterator.
		searchContext[CONFIG_DISC_ID] = utility::inttostr(rowId);
		configProvider->loadConfig(configId, searchContext);
		configProvider->get(CONFIG_DISC_BINS, recordStroedPANs);
		searchContext.clear();
		// TODO: Loop over the vector version of {recordStroedPANs} to check if the BIN is in one of these rows or not.
		// for (std::string rowStoredBINData : recordStroedPANs)
		if (utility::util::checkCIBPANfromSearchContext(pan, recordStroedPANs))
		{
			break;
		}
		else {
			if (rowId == discountStoredRows)
			{
				return false;
			}
			continue;
		}
	}

	// ensure discount is still applying
	std::vector<std::string> discountParams = utility::SplitString(discountParamsStr, ",");
	if (discountParams.size() == 3)
	{
		discountPrcntStr = discountParams[0];
		minTxnAmountStr = discountParams[1];
		maxDiscountAmountStr = discountParams[2];
	}
	// else if (discountParams.size() == 2)
	// {
	// 	// handle error or ignore
	// 	discountPrcntStr = discountParams[0];
	// 	minTxnAmountStr = discountParams[1];
	// }
	// else if (discountParams.size() == 1)
	// {
	// 	discountPrcntStr = discountParams[0];
	// }
	else
	{
		return false; // invalid config
	}

	if (discountPrcntStr.empty() || minTxnAmountStr.empty() || maxDiscountAmountStr.empty() ||
		discountPrcntStr == "NA" || minTxnAmountStr == "NA" || maxDiscountAmountStr == "NA"	)
	{
		return false;
	}
	// if(discountPrcntStr.empty() || discountPrcntStr == "NA")
	// 	return false;
	// if(minTxnAmountStr.empty() || minTxnAmountStr == "NA")
	// 	minTxnAmountStr = "0"; // no minimum amount
	// if(maxDiscountAmountStr.empty() || maxDiscountAmountStr == "NA")
	// 	maxDiscountAmountStr = "0"; // no max discount

	// ================= DATE LOGIC =================
	
	std::vector<std::string> dateParts = utility::SplitString(startAndEndDateStr, ",");

	bool applyDiscount = false;

	// Case 1: only one value
	if (dateParts.size() == 1)
	{
		discountEndDateStr = dateParts[0];
		discountStartDateStr = currentDateStr;

		if (!discountEndDateStr.empty())
		{
			applyDiscount = true; // valid till end date from now
		}
	}

	// Case 2: two values
	else if (dateParts.size() == 2)
	{
		discountStartDateStr = dateParts[0];
		discountEndDateStr   = dateParts[1];

		if (discountStartDateStr.empty() && !discountEndDateStr.empty())
		{
			// (,end) → from now till end
			applyDiscount = true;
			discountStartDateStr = currentDateStr;
		}
		else if (!discountStartDateStr.empty() && discountEndDateStr.empty())
		{
			// (start,) → no discount
			applyDiscount = false;
		}
		else if (!discountStartDateStr.empty() && !discountEndDateStr.empty())
		{
			// (start,end) → normal case
			applyDiscount = true;
		}
	}

	if(!applyDiscount)
		return false;
	
	long long currentDate =0L;
	long long discountExpiryDate =0L;
	long long discountStartDate =0L;
	long long discountEndDate =0L;
	double minTxnAmount = 0.0;

	utility::strtoll(currentDateStr.c_str(), currentDate, 10);
	utility::strtoll(discountStartDateStr.c_str(), discountStartDate, 10);
	utility::strtoll(discountEndDateStr.c_str(), discountEndDate, 10);

	minTxnAmount = std::stod(minTxnAmountStr);

	if(currentDate < discountStartDate || currentDate > discountEndDate)
		return false;
	
	//check if txn amount above certain minimum amount to apply discount
	long long amountValueBeforeDiscount = 0L;
	if(baseAmt.GetValue(amountValueBeforeDiscount) != AMOUNT_SUCCESS)
		return false;

	if(amountValueBeforeDiscount < (std::llround(minTxnAmount * 100)))
		return false;
	
	if(!processCIBCardsDiscount(discountPrcntStr, maxDiscountAmountStr))
		return false;
	
	return true;

}

bool PurchaseFlow::processCIBCardsDiscount(std::string discountPrcntStr, std::string maxDiscountAmtStr) {
	
	double percentage = std::stod(discountPrcntStr);
	double maxDiscountAmt = std::stod(maxDiscountAmtStr); //convert to cents
	maxDiscountAmt = std::llround(maxDiscountAmt * 100);
	
	common::Amount baseAmt = params.baseAmount;
	long long amountValueBeforeDiscount =0L;
	long long amountValueOfDiscount =0L;
	if(baseAmt.GetValue(amountValueBeforeDiscount) != AMOUNT_SUCCESS)
		return false;
	amountValueOfDiscount = amountValueBeforeDiscount * (percentage/100.0);
	if(amountValueOfDiscount > maxDiscountAmt && maxDiscountAmt!=0)
		amountValueOfDiscount = maxDiscountAmt;
	
	params.discountAmount = common::Amount(amountValueOfDiscount);
	params.totalAmount -= params.discountAmount;
	DBGF_TRACE("CIB Cards Discount Amount %s", params.discountAmount.GetValue().c_str());

	return true;
}

void PurchaseFlow::setTipsAllowedStatus(bool status) {
	allowedTips =  status;
}

void PurchaseFlow::setCashbackAllowedStatus(bool status) {
	allowedCashback =  status;
}
bool PurchaseFlow::PrepareFlowExecution()//--HSHM--071117--
{
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : PurchaseFlow::PrepareFlowExecution");
//-is flow allowed
	/*std::string str;
	unsigned char ch_hex=0;
    str.clear();
    std::string hexValue;
    if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_PURCHASE_ENABLED, str)==false) || (str == "NA"))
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

bool PurchaseFlow::PrepareCardFlowExecution()//--HSHM--071117--
{
	LOGF_TRACE("Begin : PurchaseFlow::PrepareCardFlowExecution");


	std::string allowedServices ="";

//	this->mConfigProvider->get(config::CONFIG_CARD_GLOBAL_SERVICES,allowedServices);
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
int PurchaseFlow::retryError65(vfiafc::Purchase &txn) {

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
bool PurchaseFlow::checkEGPBIN(int cardEntryMode){

	std::string egpBin ="";
//	this->mConfigProvider->get(config::CONFIG_TERMINAL_EGPBIN,egpBin);
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_EGPBIN,egpBin);

	if(egpBin == "1"){
		std::string currencyCode ="";
//		this->mConfigProvider->get(config::CONFIG_TERMINAL_CURRENCY_CODE,currencyCode);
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
} /* namespace RefPayApp */
