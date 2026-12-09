#if 1
/*


* PreAuthFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "Flows/PreAuthFlow.h"
#include "Framework/Presentation/Controllers/TransactionNoEntryViewController.h" //--aelshal
#include "Framework/Presentation/Controllers/AmountEntryViewController.h"
#include "Framework/Presentation/Controllers/StatusVC.h"
#include "Framework/Presentation/Controllers/IdleViewController.h"
#include <log/liblog.h>
#include "Framework/AppComponents/FinancialTransactions/Refund.h"
#include "Framework/Presentation/Controllers/PresentCardViewController.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"

#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"

#include "Framework/Core/Utilities/string_utils.h" //--HSHM--190418--

#include "Framework/AppComponents/Config/keys_config.h" //--HSHM--071117--
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Utilities\util.h"
namespace RefPayApp
{

	PreAuthFlow::PreAuthFlow() : BaseFlow()
	{
		params.type = common::PRE_AUTH;
		params.name = "PreAuth";
		m_ptr_preAuth = NULL;
		mTransaction_result = false; //--HSHM--200518--
		mCardResult = false;		 //--HSHM--200518--
#ifndef SEE_UX
		mVendingResult = true; //--HSHM--200518--
#else
		mVendingResult = false;
#endif

		m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::PRE_AUTH); //--HSHM--071117--use container

		params.name = "PreAuth";
		//    params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

		m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_FLATMENU_PREAUTH)); //--HSHM--071117--use container
	}

	PreAuthFlow::~PreAuthFlow()
	{
		if (m_ptr_preAuth)
		{
			delete m_ptr_preAuth;
			m_ptr_preAuth = NULL;
		}
	}

	FlowReturn PreAuthFlow::execute()
	{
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
			DBGF_ERROR("PREAUTH not allowed");
			//		showError("PREAUTH Not Allowed for the Terminal");
			return FLOW_RET_FAIL;
		}
		m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
		if (!GetBaseAmount())
			return FLOW_RET_CANCEL;

		std::string totalAmt = params.totalAmount.GetValue();

		// TODO: Update params from Card reader
		PresentCardViewController presentCardVC(params, &m_FlowContainer);
		presentCardVC.execute();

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

		if (false == PrepareCardFlowExecution())
		{
			DBGF_ERROR("PreAuth not allowed");
			//	showError("PreAuth Not Allowed for this Card");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_FAIL;
		}

		DBGF_TRACE("continue card Processing");
		// Do any additional amount entry scenarios
		//  continue transaction
		presentCardVC.updateParams(params);
		DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());

		int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;

		m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC, 0);

		m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

		// Abdelazim--#879--040625
		std::string strConfig = "";
		if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CIB_CARDS, strConfig) == true && (strConfig != "NA") && (strConfig == "1"))
		{
			// CIB Cards

			if (!utility::util::checkCIBCards(params.cardPAN))
			{

				showError("Card not allowed T55 ");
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

		if (presentCardVC.continueCardProcessing() != CARD_SUCCESS)
		{
			showError("Card not accepted");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_FAIL;
		}

		presentCardVC.populate(params);

		showProgress();

		FlowReturn flowResult = FLOW_RET_FAIL;

		DBGF_TRACE("Initiating PreAuth");

		m_ptr_preAuth = new vfiafc::PreAuth(params, &m_FlowContainer); ////--HSHM--200518--
		int extendedError = 0;
		bool result = m_ptr_preAuth->execute(extendedError); // purchase.execute(extendedError);
		mTransaction_result = result;						 //--HSHM--200518--

		//
		int cardresult = presentCardVC.completeCardProcessing();

		mCardResult = (cardresult == CARD_SUCCESS); //--HSHM--200518--
		//
		if (!mCardResult) // should be considered failed if card decision failed or the flow result is failure
		{
			DBGF_TRACE("PreAuth failed, error = %d", extendedError);

			std::string statusAdditionalText;
			m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
			showError("Failed\n" + statusAdditionalText);
			flowResult = FLOW_RET_FAIL;
		}
		else
		{
			showSuccessMessage("Approved");
			flowResult = FLOW_RET_OK;
		}

		//--HSHM--200518--
#ifndef SEE_UX
		doCommit(); //--HSHM--190418-- update transaction record and send reversal if needed
#endif

		presentCardVC.alertRemoveCard();
		return flowResult;
	}
	bool PreAuthFlow::GetBaseAmount()
	{

		AmountEntryViewController avc;

		avc.setMinAmount(1L);
		avc.setMaxAmount(MAX_AMOUNT);
		avc.setTitle(params.name);

		avc.execute();
		unsigned long long amount = 0;
		unsigned long long minAmount = 0;
		bool bRet = false;

		switch (avc.getReturnType())
		{
		case VC_EVT_RET_VALUE:
		{
			amount = avc.getAmount();
			std::string strConfigParam = "";
			if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_MINAMT, strConfigParam) == true))
			{
				minAmount = std::stoull(strConfigParam);
			}
			if (amount >= minAmount)
			{
				setBaseAmount(avc.getAmount());
				bRet = true;
			}
			else
			{
				common::Amount amt(strConfigParam);

				generic::AlertMessageViewController::displayError("Invalid Amount", "Amount must be greater than " + amt.GetFormattedValue());
				bRet = false;
			}
		}
		break;
		case VC_EVT_RET_CANCEL:
		case VC_EVT_RET_TIMEOUT:
		default:
			break;
		}

		return bRet;
	}

	void PreAuthFlow::doCommit() //--HSHM--200518--
	{
		if (NULL == m_ptr_preAuth)
			return;

		m_ptr_preAuth->Commit(mTransaction_result, mCardResult, mVendingResult); //--HSHM--190418-- update transaction record and send reversal if needed
																				 /*if(mTransaction_result&&mCardResult&&mVendingResult)//--HSHM--190418--
																				 {
																		 
																						LOGF_TRACE("check if update Batch open time needed");
																						std:string batchOpenTime;
																						std::string currTime;
																						 mConfigProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);
																		 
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
																		 
																				 }*/
	}
	bool PreAuthFlow::PrepareFlowExecution() //--HSHM--071117--
	{
		//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
		LOGF_TRACE("Begin : PreAuthFlow::PrepareFlowExecution");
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

		if (allowedServices.size() > common::PreAuthService)
			service = allowedServices[common::PreAuthService];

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
			if (!utility::util::checkPassword(common::PRE_AUTH))
				return false;
		}
		return true;
	}

	bool PreAuthFlow::PrepareCardFlowExecution() //--HSHM--071117--
	{
		LOGF_TRACE("Begin : PreAuthFlow::PrepareCardFlowExecution");

		std::string allowedServices = "";

		AppComponents::getInstance()->getConfig()->get(config::CONFIG_CARD_GLOBAL_SERVICES, allowedServices);

		char cardService = '0';

		if (allowedServices.size() > common::PreAuthService)
			cardService = allowedServices[common::PreAuthService];

		if (cardService == '0')
		{
			std::string message = params.name + " Not Allowed for This Card";
			showError(message);
			return false;
		}
		/*if(cardService =='2' || cardService =='4'){

			m_bOffline = true;
		}*/

		if (cardService == '3' || cardService == '4')
		{
			if (!utility::util::checkPassword(common::PRE_AUTH))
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
	bool PreAuthFlow::checkEGPBIN(int cardEntryMode)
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
