#if 1
/*


* RefundFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "RefundFlow.h"
#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\Refund.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\string_utils.h" //--HSHM--190418--
#include "Framework\Presentation\Controllers\GridYesNoViewController.h"
#include "Framework\AppComponents\Config\keys.h" //--HSHM--071117--
#include "Framework/AppComponents/Acquirer/CIBAcquirer/AcquirerError.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "InstallmentPlanes.h"
#include "Framework/Core/TMS/DBParams.h"

#include "Framework/AppComponents/Acquirer/IPN_Tags.h"
#include "Flows/IPNRefundFlow.h"

using namespace netutils;
using namespace cashier;

namespace RefPayApp
{

	RefundFlow::RefundFlow() : BaseFlow()
	{

		params.type = common::REFUND;
		params.name = "Refund";
		m_ptr_refund = NULL;
		mTransaction_result = false; //--HSHM--200518--
		mCardResult = false;		 //--HSHM--200518--
#ifndef SEE_UX
		mVendingResult = true; //--HSHM--200518--
#else
		mVendingResult = false;
#endif
		std::string strConfigParam;
		if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam) == true) && (strConfigParam != "NA"))
		{

			params.merchantName = strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
		}
		strConfigParam.clear();
		if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam) == true) && (strConfigParam != "NA"))
		{

			params.merchantAddress = strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
		}

		strConfigParam.clear();
		if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, strConfigParam) == true) && (strConfigParam != "NA"))
		{

			params.merchantCity = strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
		}
		strConfigParam.clear();
		if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam) == true) && (strConfigParam != "NA"))
		{

			params.merchantCountry = strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
		}
		m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::REFUND); //--HSHM--071117--use container

		params.name = "Refund";
		// params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

		m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_REFUND)); //--HSHM--071117--use container

		// strConfigParam ="";

		/*if ((mConfigProvider->get(config::CONFIG_TERMINAL_REFUND_ENABLED, strConfigParam)==true) && (strConfigParam != "NA"))
		{

			if (std::stoi(strConfigParam) == 2 ){
				m_bOffline = true;
			}

		}*/
		m_bOffline = false;
	}

	RefundFlow::~RefundFlow()
	{

		if (m_ptr_refund)
		{
			delete m_ptr_refund;
			m_ptr_refund = NULL;
		}
	}

	FlowReturn RefundFlow::execute()
	{

		m_FlowContainer.SetDataLong(TAG_TXN_INFO, 0L);

		if (CheckBATBar())
		{
			return FLOW_RET_FAIL;
		}

		if (CheckTMSStatus())
		{
			return FLOW_RET_FAIL;
		}

		if (utility::util::CheckSettelmentStatus())
		{
			return FLOW_RET_FAIL;
		}

		if (false == PrepareFlowExecution())
		{
			DBGF_ERROR("Refund not allowed");
			// showError("Refund Not Allowed for the Terminal");
			return FLOW_RET_FAIL;
		}

		m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
		// if(!GetBaseAmount())
		// return FLOW_RET_CANCEL;

		//	std::string defTrx = "";
		//	if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX, defTrx) == true && (defTrx == "1")){
		//		if(!GetInstallmentPlan())
		//			return FLOW_RET_CANCEL;
		//
		//		//aelshal 191222 add EPP Admin FEES
		//		//std::string totalAmt = params.totalAmount.GetValue();
		//		m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT,  params.baseAmount);
		//
		//		string period ="";
		//		m_FlowContainer.GetDataString(TAG_TXN_INSTALLMENT_PERIOD, period);
		//
		//		string fees="";
		//		m_FlowContainer.GetDataString(TAG_TXN_INSTALLMENT_FEES,fees);
		//
		//		string adminFees="";
		//		m_FlowContainer.GetDataString(TAG_TXN_INSTALLMENT_ADMIN_FEES,adminFees);
		//
		//		if(adminFees !="0"){
		//			//OP-TSK720 commented ---start
		////			long long int amt = 0;
		////			params.baseAmount.GetValue(amt);
		////			int fees = stoi(adminFees);
		////			common::Amount feesAmt = amt *fees /100;
		////			DBGF_TRACE("fees amt %s",feesAmt.GetValue().c_str());
		////
		////			params.tipAmount = feesAmt;
		////			m_FlowContainer.SetDataAmount(TAG_TXN_TIP_AMOUNT,  feesAmt);
		////
		////			params.totalAmount = params.baseAmount +feesAmt;
		//			//OP-TSK720 commented ---end
		//			m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT,  params.totalAmount);
		//		}else{
		//			m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT,  params.totalAmount);
		//		}

		//
		//		generic::GridYesNoViewController vc(1);
		//		vc.setTitle("Refund Installment");
		//		vc.setPageSize(5);
		//		vc.addKeyValue("Amount:",  params.baseAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE));
		//		vc.addKeyValue("TO: ",  fees+ " Installment");
		//		vc.addKeyValue("Over:", period+ " Months");
		////		vc.addKeyValue("Fees %:", adminFees+ "%");//OP-TSK720 commented
		//		vc.addKeyValue("Total AMT:", params.totalAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE));
		//		if(adminFees !="0"){
		//				// vc.addKeyValue("", "Admin fees will be applied.\ndetails will follow in an SMS shortly");
		//				vc.setDisclaimer("Admin fees will be applied.\ndetails will follow in an SMS shortly");
		//			}
		//		vc.execute();
		//
		//		if(vc.getReturnType() != VC_EVT_RET_YES)
		//		{
		//			return FLOW_RET_CANCEL;
		//		}
		//	}

		// amricana

		std::string refNum = "";
		m_FlowContainer.GetDataString(TAG_TXN_ECR_REF_NUM, refNum);
		if (refNum != "")
		{
			SerialComm *lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Waiting for Card");
		}

		std::string temp, temp1;
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_IPN_ENABLED), temp);
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_IPN_REFUND_ENABLED), temp1);
		if (temp != "1" || temp1 != "1")
			m_FlowContainer.SetDataBool(TAG_IPN_Hide, true);
		else
			m_FlowContainer.SetDataBool(TAG_IPN_Hide, false);

		// TODO: Update params from Card reader
		PresentCardViewController presentCardVC(params, &m_FlowContainer);
		presentCardVC.execute();

		int instapay = 0;
		m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, instapay);
		if (instapay == card::ICard::INSTAPAY)
		{
			IPNRefundFlow lIPNRefundFlow;
			return lIPNRefundFlow.execute(params.baseAmount);
		}

		if (presentCardVC.isCancelled())
		{
			return FLOW_RET_CANCEL;
		}

		if (presentCardVC.isCardAvailable() == false)
		{

			if (presentCardVC.isCancelled())
			{
				return FLOW_RET_CANCEL;
			}
			else
			{
				DBGF_ERROR("Failed to process card");
				showError("Card not accepted");
				return FLOW_RET_FAIL;
			}
		}

		presentCardVC.populate(params);
		DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());

		DBGF_TRACE("continue card Processing");
		// Do any additional amount entry scenarios
		//  continue transaction
		presentCardVC.updateParams(params);

		if (params.cardPAN.size() <= 0)
		{
			DBGF_ERROR("Failed to process card");
			showError("Enter Card TimeOut");
			return FLOW_RET_FAIL;
		}
		if (false == PrepareCardFlowExecution())
		{
			DBGF_ERROR("Refund not allowed");
			// showError("Refund Not Allowed for this Card");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_FAIL;
		}

		int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;

		m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

		m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC, 0);

		std::string strConfig = "";
		//--Mirna--160322-- check whether it's Russian bin or not
		if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_REJECT_RUSSIAN_CARDS, strConfig) == true && (strConfig != "NA"))
		{
			if (strConfig == "1")
			{
				if (isRussianBinMasterCard(params.cardPAN) == true)
				{
					generic::AlertMessageViewController::displayError("STATUS", "Card is Rejected");
					return FLOW_RET_CANCEL;
				}
			}
		}

		// Abdelazim--#879--040625
		std::string cibCard = "";
		if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CIB_CARDS, cibCard) == true && (cibCard != "NA") && (cibCard == "1"))
		{
			// CIB Cards

			if (!utility::util::checkCIBCards(params.cardPAN))
			{

				showError("Card not allowed T55");
				presentCardVC.alertRemoveCard();
				return FLOW_RET_CANCEL;
			}
		}

		// EGPBIN
		if (checkEGPBIN(cardEntryMode))
		{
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
		if (refNum != "")
		{
			SerialComm *lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Processing Card");
		}
		DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());
		if (presentCardVC.continueCardProcessing() != CARD_SUCCESS)
		{
			showError("Card not accepted");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_FAIL;
		}

		presentCardVC.populate(params);
		showProgress();

		FlowReturn flowResult = FLOW_RET_FAIL;

		DBGF_TRACE("Initiating refund");
		if (refNum != "")
		{
			SerialComm *lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Processing Transaction");
		}
		vfiafc::TransactionParams paramsStateBeforeProcessing = params;
		transaction::GenericDataContainer m_FlowContainerStateBeforeProcessing = m_FlowContainer;

		if (!m_bOffline)
		{
			m_ptr_refund = new vfiafc::Refund(params, &m_FlowContainer); ////--HSHM--200518--
			m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::REFUND);
			m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_REFUND)); //--HSHM--071117--use container

			if (!processOnline()) // get RRN
			{

				showError("Failed");
				return flowResult = FLOW_RET_FAIL;
			}

			int extendedError = 0;
			bool result = m_ptr_refund->execute(extendedError); // purchase.execute(extendedError);
			mTransaction_result = result;						//--HSHM--200518--

			std::string resCode;
			resCode.clear();
			if (m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_CODE, resCode) == transaction::TAG_FOUND)
			{
				DBGF_TRACE("Host Response Code: %s", resCode.c_str());

				if (resCode != "00" && resCode != "09" && resCode != "61")
					m_bOffline = true;
			}

			//
			int cardresult = presentCardVC.completeCardProcessing();

			mCardResult = result; //(cardresult==CARD_SUCCESS);//--HSHM--200518--
			//
			if (!mCardResult) // should be considered failed if card decision failed or the flow result is failure
			{
				if (!m_bOffline)
				{
					DBGF_TRACE("refund failed, error = %d", extendedError);
					std::string statusAdditionalText;
					m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
					showError("Failed\n" + statusAdditionalText);
					flowResult = FLOW_RET_FAIL;
				}
			}
			else
			{
				if (!m_bOffline)
				{
					showSuccessMessage("Approved");
					flowResult = FLOW_RET_OK;
				}
			}

//--HSHM--200518--
#ifndef SEE_UX
			if (!m_bOffline)
				doCommit(); //--HSHM--190418-- update transaction record and send reversal if needed
#endif
		}

		if (m_bOffline)
		{
			params = paramsStateBeforeProcessing;
			m_FlowContainer = m_FlowContainerStateBeforeProcessing;
			m_ptr_refund = new vfiafc::Refund(params, &m_FlowContainer); ////--HSHM--200518--

			m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::REFUND);
			m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_OFFLINE_REFUND)); //--HSHM--071117--use container

			if (processOffline(*m_ptr_refund))
			{
				mCardResult = true;
				flowResult = FLOW_RET_OK;

				mTransaction_result = true;
			}
			else
			{
				showError("Failed");
				flowResult = FLOW_RET_FAIL;
			}
		}

		presentCardVC.alertRemoveCard();
		return flowResult;
	}
	void RefundFlow::doCommit() //--HSHM--200518--
	{
		if (NULL == m_ptr_refund)
			return;
		DBGF_TRACE("DisplayProcessing...");

		generic::StatusVC::displayWaitingStatus(params.name, tr(UI_STR_PLEASE_WAIT), tr(UI_STR_PROCESSING_MESSAGE));

		/*generic::StatusVC statusMsg;
		statusMsg.setStyle(generic::WAIT_STYLE);
		statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
		statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
		statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
		statusMsg.executeAsMessage();*/
		m_ptr_refund->Commit(mTransaction_result, mCardResult, mVendingResult); //--HSHM--190418-- update transaction record and send reversal if needed
		if (mTransaction_result && mCardResult && mVendingResult)				//--HSHM--190418--
		{

			LOGF_TRACE("check if update Batch open time needed");
		std:
			string batchOpenTime;
			std::string currTime;
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);

			long long ll_batchOpenTime = 0L;

			if (batchOpenTime.empty() ||
				(false == utility::strtoll(batchOpenTime.c_str(), ll_batchOpenTime, 10)) ||
				(ll_batchOpenTime == 0L))
			{
				LOGF_TRACE("need to update Batch open time: %s", batchOpenTime.c_str());

				// utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);

				utility::getCurrentDateTime(utility::YYYYMMDD, batchOpenTime);
				utility::getCurrentDateTime(utility::HHMMSS, currTime);
				batchOpenTime = batchOpenTime + currTime;
				if (false == mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))
				{
					LOGF_TRACE("Failed to set  Batch open time: %s", batchOpenTime.c_str());
				}
			}
			else
			{
				LOGF_TRACE("no need to update Batch open time: %s", batchOpenTime.c_str());
			}
		}
	}
	bool RefundFlow::GetBaseAmount()
	{

		AmountEntryViewController avc;

		avc.setMinAmount(1L);
		avc.setMaxAmount(MAX_AMOUNT);
		avc.setTitle(params.name);

		avc.execute();

		bool bRet = false;

		switch (avc.getReturnType())
		{
		case VC_EVT_RET_VALUE:
		{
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

	bool RefundFlow::processOffline(vfiafc::Refund &txn)
	{

		std::string strAuthCode = "";
		// if(!processAuthCode(strAuthCode))
		// return false;

		showProgress();

		//--Mirna--130322-- Asking for Auth ID in case of refund trx
		std::string refNum = "";
		m_FlowContainer.GetDataString(TAG_TXN_ECR_REF_NUM, refNum);
		if (refNum != "")
		{
			SerialComm *lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Waiting for AUTH CODE");
		}

		if (!processAuthCode(strAuthCode))
			return false;
		showProgress();
		DBGF_TRACE("processOffline");
		if (refNum != "")
		{
			SerialComm *lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Processing Transaction");
		}

		if (!txn.registerOffline(strAuthCode))
		{
			DBGF_TRACE("ContinueOffline failed");
			return false;
		}

		return true;
	}

	bool RefundFlow::processOnline()
	{

		std::string rrn = "";

		showProgress();

		std::string refNum = "";
		m_FlowContainer.GetDataString(TAG_TXN_ECR_REF_NUM, refNum);
		if (refNum == "")
		{
			if (!processRRN(rrn))
				return false;
		}

		showProgress();
		DBGF_TRACE("processOnline");
		if (refNum != "")
		{
			SerialComm *lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Processing Transaction");
			m_FlowContainer.SetDataString(TAG_TXN_REF_NUM, refNum);
			//			m_FlowContainer.SetDataString(TAG_ACQ_M_RRN,  refNum);
		}
		else
		{
			m_FlowContainer.SetDataString(TAG_TXN_REF_NUM, rrn);
			//			m_FlowContainer.SetDataString(TAG_ACQ_M_RRN,  refNum);
		}

		//	if(!txn.registerOffline(strAuthCode)) {
		//		DBGF_TRACE("ContinueOffline failed");
		//		return false;
		//	}

		return true;
	}

	bool RefundFlow::PrepareFlowExecution() //--HSHM--071117--
	{
		//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
		LOGF_TRACE("Begin : RefundFlow::PrepareFlowExecution");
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

		std::string allowedServices = "";

		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES), allowedServices);
		char service = '0';

		if (allowedServices.size() > common::RefundService)
			service = allowedServices[common::RefundService];

		if (service == '0')
		{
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

		if (service == '3' || service == '4')
		{
			if (!utility::util::checkPassword(common::REFUND))
				return false;
		}
		return true;
	}

	bool RefundFlow::PrepareCardFlowExecution() //--HSHM--071117--
	{
		LOGF_TRACE("Begin : RefundFlow::PrepareCardFlowExecution");

		std::string allowedServices = "";

		AppComponents::getInstance()->getConfig()->get(config::CONFIG_CARD_GLOBAL_SERVICES, allowedServices);

		char cardService = '0';

		if (allowedServices.size() > common::RefundService)
			cardService = allowedServices[common::RefundService];

		if (cardService == '0')
		{
			std::string message = params.name + " Not Allowed for This Card";
			showError(message);
			return false;
		}

		if (cardService == '2' || cardService == '4')
		{

			m_bOffline = true;
		}

		if (cardService == '3' || cardService == '4')
		{
			if (!utility::util::checkPassword(common::REFUND))
				return false;
		}

		if (allowedServices.size() > common::ConsecutiveService)
			cardService = allowedServices[common::ConsecutiveService];

		std::string terminalAllowedServices = "";

		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES), terminalAllowedServices);
		char service = '0';
		if (terminalAllowedServices.size() > common::ConsecutiveService)
			service = terminalAllowedServices[common::ConsecutiveService];
		if (service == '1' && cardService == '1')
		{
			if (isConsecutive(params.cardPAN))
			{
				// consecutive transaction
				DBGF_TRACE("Purchase failed, Consecutive Transaction");
				showError("Consecutive Transaction");

				return false;
			}
		}

		return true;
	}
	bool RefundFlow::GetInstallmentPlan()
	{
		int selectedPlan = -1;
		InstallmentPlanes planes;
		planes.init();
		planes.execute();
		selectedPlan = planes.getSelectedPlan();
		if (selectedPlan >= 0)
		{
			std::string data = "";
			if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INS + std::to_string(selectedPlan + 1), data) && data != "NA" && data.length() > 0)
			{
				std::vector<std::string> tokens;
				DBParams().tokenize(data, ',', tokens);
				InstallmentData tempInsData;

				m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_NAME, tokens[0]);

				m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_FEES, tokens[1]);

				m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_PERIOD, tokens[2]);

				m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_BENEFICIARY, tokens[3]);

				// aelshal 191222 add EPP Admin FEES
				if (tokens.size() > 4)
				{
					m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_ADMIN_FEES, tokens[4]);
				}
				else
				{
					m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_ADMIN_FEES, "0");
				}
				/////////////////////////////////////
				return true;
			}
		}
		return false;
	}
	bool RefundFlow::checkEGPBIN(int cardEntryMode)
	{

		std::string egpBin = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_EGPBIN, egpBin);
		if (egpBin == "1")
		{
			std::string currencyCode = "";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_CODE, currencyCode);
			if (currencyCode == "818")
				return false;

			if (cardEntryMode == card::ICard::CONTACT || cardEntryMode == card::ICard::CTLS)
			{
				std::string binarydata = "";
				if (m_FlowContainer.GetDataBinary(TAG_CARD_5F28_ISS_COUNTRY_CODE, binarydata) == transaction::TAG_FOUND)
				{
					char asciidata[5];
					memset(asciidata, 0, sizeof(asciidata));
					utility::hex2asc((unsigned char *)(asciidata), (unsigned char *)binarydata.c_str(), 2);
					int code = 0;
					code = atoi((const char *)asciidata);
					if (code == 818)
					{
						if (!utility::util::checkDCCFullPan(params.cardPAN, 1))
						{
							string newBin = "\r\n" + params.cardPAN.substr(0, 8);
							FILE *fp = fopen("./flash/DCCLOCALBINS.TXT", "a");
							fputs(newBin.c_str(), fp);
							fclose(fp);
						}
						return true;
					}
				}
			}

			if (!utility::util::checkDCCFullPan(params.cardPAN, 1))
				return true;
		}
		return false;
	}
} /* namespace RefPayApp */
#endif
