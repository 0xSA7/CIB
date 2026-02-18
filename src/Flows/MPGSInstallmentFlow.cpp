#if 1
/*


* MPGSInstallmentFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "MPGSInstallmentFlow.h"
#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\Refund.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework/AppComponents/AppComponents.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "Framework/Presentation/Controllers/ButtonsVC.h"
#include "Framework\Presentation\Controllers\GridYesNoViewController.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework/AppComponents/Config/keys_config.h"//--HSHM--071117--
#include <iomanip>
#include "Framework/Core/TMS/DBParams.h"

#include "Framework\Core\Utilities\util.h"
namespace RefPayApp {

#define MAX_INSTALLMENT 20
MPGSInstallmentFlow::MPGSInstallmentFlow() : BaseFlow() {
	params.type = common::MPGS_INSTALMENT;
	params.name = "MPGS Installment";
	m_ptr_mpgsinstallment=NULL;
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
    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::MPGS_INSTALMENT);//--HSHM--071117--use container


    //params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_INSTALMMENT));//--HSHM--071117--use container

    strConfigParam ="";

}

MPGSInstallmentFlow::~MPGSInstallmentFlow() {
	if(m_ptr_mpgsinstallment)
	{
		delete m_ptr_mpgsinstallment;
		m_ptr_mpgsinstallment=NULL;
	}
}

FlowReturn MPGSInstallmentFlow::execute() {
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
		DBGF_ERROR("Installment not allowed");
		//showError("Installment Not Allowed for the Terminal");
		return FLOW_RET_FAIL;
	}
	m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
	if(!GetInstallmentPlan())
		return FLOW_RET_CANCEL;


	std::string totalAmt = params.totalAmount.GetValue();


	generic::GridYesNoViewController vc;
	vc.setTitle("Installment");
	vc.setHeader("Are You Sure ?");

	common::Amount txnAmt;
	string period ="";
	string fees="";
	m_FlowContainer.GetDataString(TAG_TXN_INSTALLMENT_PERIOD, period);
	m_FlowContainer.GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
	m_FlowContainer.GetDataString(TAG_TXN_INSTALLMENT_FEES,fees);
	//double amount =  atof(txnAmt.GetValue().c_str())/100.0;

	double lAmt = std::stod(totalAmt)/100.0;
	std::ostringstream str;
	str << std::fixed;
	str << std::setprecision(2);
	str<<lAmt;
	vc.addKeyValue(txnAmt.GetCurrencySymbol(),  str.str());
	vc.addKeyValue("to " + fees, "Installment");
	vc.addKeyValue("over" + period, "Monthes");


	vc.execute();

	if(vc.getReturnType() != VC_EVT_RET_YES)
	{
		return FLOW_RET_CANCEL;
	}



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
	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());

	if(params.cardPAN.size() <=0){
		DBGF_ERROR("Failed to process card");
		showError("Enter Card TimeOut");
		return FLOW_RET_FAIL;
	}
	if(false==PrepareCardFlowExecution())
	{
		DBGF_ERROR("Installment not allowed");
		//showError("Installment Not Allowed for this Card");
		presentCardVC.alertRemoveCard();
		return FLOW_RET_FAIL;
	}
	DBGF_TRACE("continue card Processing");
	//Do any additional amount entry scenarios
    // continue transaction
	presentCardVC.updateParams(params);
	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());

	m_FlowContainer.SetDataInt(TAG_TXN_IS_DCC,  0);
	int cardEntryMode = card::ICard::CARD_TECH_UNDEFINED;

	m_FlowContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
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
		if(checkEGPBIN(cardEntryMode)){
			showError("PLEASE USE EGP APP!");
			presentCardVC.alertRemoveCard();
			return FLOW_RET_CANCEL;
		}
	//


	if(presentCardVC.continueCardProcessing()!=CARD_SUCCESS)
	{
		showError("Card not accepted");
		presentCardVC.alertRemoveCard();
		return FLOW_RET_FAIL;
	}

	presentCardVC.populate(params);
	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating Installment");

	m_ptr_mpgsinstallment=new vfiafc::MPGSInstallment(params,&m_FlowContainer);////--HSHM--200518--

			int extendedError = 0;
			bool result = m_ptr_mpgsinstallment->execute(extendedError);//purchase.execute(extendedError);
			mTransaction_result=result;//--HSHM--200518--

			//
			int cardresult = presentCardVC.completeCardProcessing();

			mCardResult=(cardresult==CARD_SUCCESS);//--HSHM--200518--
			//
			if (!mCardResult)//should be considered failed if card decision failed or the flow result is failure
			{
				DBGF_TRACE("Installment failed, error = %d", extendedError);
				std::string statusAdditionalText;
				m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
				showError(statusAdditionalText);
				flowResult = FLOW_RET_FAIL;

			}

			else
			{
				showSuccessMessage("Approved");
				flowResult = FLOW_RET_OK;
			}

			//--HSHM--200518--
		#ifndef SEE_UX
			doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
		#endif


	presentCardVC.alertRemoveCard();
	return flowResult;
}
void MPGSInstallmentFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_mpgsinstallment)
		return;
    DBGF_TRACE("DisplayProcessing...");

    generic::StatusVC::displayWaitingStatus(params.name,tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

    /*generic::StatusVC statusMsg;
    statusMsg.setStyle(generic::WAIT_STYLE);
    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
    statusMsg.executeAsMessage();*/
	m_ptr_mpgsinstallment->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed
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
bool MPGSInstallmentFlow::GetBaseAmount() {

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
	break;
	case VC_EVT_RET_CANCEL:
	case VC_EVT_RET_TIMEOUT:
	default:
		break;
	}

	return bRet;
}



bool MPGSInstallmentFlow::GetInstallmentPlan() {
	int selectedPlan = -1;
	InstallmentPlanes planes;
	planes.init();
	planes.execute();
	selectedPlan = planes.getSelectedPlan();
	if(selectedPlan>=0){
		std::string data ="";
		if(AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INS+std::to_string(selectedPlan+1),data) && data!= "NA" && data.length()>0){
			std::vector<std::string> tokens;
			DBParams().tokenize(data,',',tokens);
			InstallmentData tempInsData;

			m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_NAME, tokens[0]);

			m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_FEES, tokens[1]);

			m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_PERIOD, tokens[2]);

			m_FlowContainer.SetDataString(TAG_TXN_INSTALLMENT_BENEFICIARY, tokens[3]);
			return true;
		}
	}
	return false;
}

bool MPGSInstallmentFlow::PrepareFlowExecution()//--HSHM--071117--
{
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : MPGSInstallmentFlow::PrepareFlowExecution");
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

	if(allowedServices.size() >common::InstallmentService)
		service = allowedServices[common::InstallmentService];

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
		if(!utility::util::checkPassword(common::INSTALLMENT))
			return false;
	}
return true;
}

bool MPGSInstallmentFlow::PrepareCardFlowExecution()//--HSHM--071117--
{
	LOGF_TRACE("Begin : MPGSInstallmentFlow::PrepareCardFlowExecution");


	std::string allowedServices ="";

	AppComponents::getInstance()->getConfig()->get(config::CONFIG_CARD_GLOBAL_SERVICES,allowedServices);

	char cardService='0';

	if(allowedServices.size() >common::InstallmentService)
		cardService = allowedServices[common::InstallmentService];

	if(cardService == '0'){
		std::string message = params.name + " Not Allowed for This Card";
		showError(message);
		return false;
	}


	if(cardService =='3' || cardService == '4'){
		if(!utility::util::checkPassword(common::INSTALLMENT))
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

bool MPGSInstallmentFlow::checkEGPBIN(int cardEntryMode){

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
} /* namespace RefPayApp */
#endif
