/*
 * MainMenuVC.cpp
 *
 *  Created on: 27 May 2019
 *      Author: Eid
 */



#include <log/liblog.h>
#include "EditConfig.h"
#include "Framework/Presentation/Views/ScrollListView.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework/Presentation/Controllers/AboutViewController.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"
#include "Framework/Presentation/Controllers/OutOfBoxViewController.h"
#include "Framework/Presentation/Controllers/CommsSettingsViewController.h"
#include "Framework/Presentation/Controllers/PrinterViewController.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework/AppComponents/AppComponents.h"
#include <sstream>
//#include "Flows/VoidFlow.h"

//#include "Flows/RefundFlow.h"
//#include "Flows/SettlementFlow.h"
//#include "Flows/ClearBatchFlow.h"
//#include "Flows/PurchaseFlow.h"

#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/Presentation/Controllers/ButtonsVC.h"
//using namespace RefPayApp;

Utilities::CommTree communicationTree;

EditConfig:: EditConfig() :BViewController(view_controller::vcEditConfig),EditConfigId("EditConfig")
{
	listView = NULL;
}
EditConfig::~EditConfig()
{
	/*if(listView !=NULL)
		delete listView;*/
}

void EditConfig::setIsComm(int i){

	isComm= i;
	if(isComm ==1){
		listView = new vdefc::ScrollListView(EditConfigId);
		m_EditConfigView = dynamic_cast<BaseView *>(listView);
		listView->SetTimeoutInMillisecs(-1);

		listView->setTitle("Edit Communications");
		listView->setHeader("Select Item");
		listView->setCancelRetcode(VC_EVT_RET_CANCEL);
		comStack.push("com");

		listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
		listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);
	}else{
		listView = new vdefc::ScrollListView(EditConfigId);
		listView->SetTimeoutInMillisecs(-1);

		listView->setTitle("Edit Configuration");
		listView->setHeader("Select Item");
		listView->setCancelRetcode(VC_EVT_RET_CANCEL);

		listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
		listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);
		m_EditConfigView = dynamic_cast<BaseView *>(listView);
	}

	addView(listView);
	setActiveViewByName(m_EditConfigView->getID());

}
void EditConfig::displayTables(){

	configurationBack = "";

	vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();
	list.clear();

	list.push_back(std::string(config::CONFIG_CARD));
	list.push_back(std::string(config::CONFIG_ISSUER));
	list.push_back(std::string(config::CONFIG_ACQUIRER));
	list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG));
	list.push_back(std::string(config::CONFIG_MERCHANT));
	list.push_back(std::string(config::CONFIG_TERMINAL));
	list.push_back(std::string(config::CONFIG_INSTALLMENT));

	view->addButton(generic::Button("CARD",0));
	view->addButton(generic::Button("ISSUER",1));
	view->addButton(generic::Button("ACQUIRER",2));
	view->addButton(generic::Button("HOST MERCHANT CONFIG",3));
	view->addButton(generic::Button("MERCHANT",4));
	view->addButton(generic::Button("TERMINAL",5));
	view->addButton(generic::Button("INSTALLMENT",6));
}
void EditConfig::displayTableRecords(){
	configurationBack = "displayTables";
	vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();
	list.clear();
	int recCount = 0;
	std::vector<std::string> recordNames;

	bool ret = false;
	config::ConfigManager* configManager = dynamic_cast<config::ConfigManager*>(AppComponents::getInstance()->getConfig());
	ret =configManager->getConfigRecordCount(this->TableName, recCount,recordNames);
	if(!ret)
		return;
	for(int i=0;i <recCount;i++ ){
		//addFlatMenuItem(recordNames[i], std::to_string(i+1), std::to_string(i));
		view->addButton(generic::Button(recordNames[i],i));
		list.push_back(std::string(std::to_string(i+1)));
	}
}

void EditConfig::displayTableParamters(){
	configurationBack = "displayTableRecords";
	vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();
	list.clear();
	int index=0;
	if(this->TableName == std::string(config::CONFIG_ACQUIRER)){
		view->addButton(generic::Button("Acquirer Name",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_ACQUIRER_NAME));

		view->addButton(generic::Button("Terminal ID",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID));

		view->addButton(generic::Button("Application Name",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_APP_NAME));

		view->addButton(generic::Button("Connect Profile Path",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_CONNECT_PROFILE_PATH));

		view->addButton(generic::Button("Active Media",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_ACTIVE_MEDIA));

		view->addButton(generic::Button("NII",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_NII));

		view->addButton(generic::Button("Active Media DCC",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_ACTIVE_MEDIA_DCC));

		view->addButton(generic::Button("NII DCC",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_NII_DCC));

		view->addButton(generic::Button("STAN",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_STAN));

		view->addButton(generic::Button("Working Key",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_WORKING_KEY));

		view->addButton(generic::Button("Master Key 1",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_MASTER_KEY1));

		view->addButton(generic::Button("Master Key 2",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_MASTER_KEY2));

		view->addButton(generic::Button("Master Key 3",index++));
		list.push_back(std::string(config::CONFIG_ACQUIRER_MASTER_KEY3));

		//view->addButton(generic::Button("TPDU",index++));
		//view->addButton(generic::Button("KEY EXCHANGE STATE",index++));
		//list.push_back(std::string(config::CONFIG_ACQUIRER_TPDU));
		//list.push_back(std::string(config::CONFIG_ACQUIRER_KEY_EXCHANGE_STATE));

		/*view->addButton(generic::Button("ID",index++));
		view->addButton(generic::Button("AIIC",index++));
		view->addButton(generic::Button("NETWORK PROFILE ID",index++));
		view->addButton(generic::Button("PRIORITY",index++));
		view->addButton(generic::Button("HOST IP PROFILE ID",index++));
		view->addButton(generic::Button("HOST DIAL PROFILE ID",index++));
		view->addButton(generic::Button("ACQUIRER RESPONSE TIMEOUT",index++));
		view->addButton(generic::Button("MAX TIP PERCENTAGE",index++));
		view->addButton(generic::Button("MAC ENABLED",index++));
		view->addButton(generic::Button("TIME SYNC WITH HOST ENABLED",index++));
		view->addButton(generic::Button("OFFLINE TXN ENABLED",index++));
		view->addButton(generic::Button("MESSAGE ENCRYPTION ENABLED",index++));
		view->addButton(generic::Button("SETTLEMENT ENABLED",index++));
		view->addButton(generic::Button("LOGON ENABLED",index++));
		view->addButton(generic::Button("RKI STATE",index++));
		view->addButton(generic::Button("BATCH LIMIT",index++));
		view->addButton(generic::Button("NII TMS",index++));
		view->addButton(generic::Button("NUMBER OF RETIRES",index++));
		view->addButton(generic::Button("STARTING STAN",index++));
		view->addButton(generic::Button("TRICKLE FEED LIMIT",index++));

		view->addButton(generic::Button("NETWORK PROFILE PATH",index++));
		view->addButton(generic::Button("SSL ENABLED",index++));
		view->addButton(generic::Button("MASTER KEY",index++));
		view->addButton(generic::Button("BATCH OPEN TIME",index++));*/

/*
		list.push_back(std::string(config::CONFIG_ACQUIRER_ID));

		list.push_back(std::string(config::CONFIG_ACQUIRER_AIIC));
		list.push_back(std::string(config::CONFIG_ACQUIRER_NETWORK_PROFILE_ID));
		list.push_back(std::string(config::CONFIG_ACQUIRER_PRIORITY));
		list.push_back(std::string(config::CONFIG_ACQUIRER_HOST_IP_PROFILE_ID));
		list.push_back(std::string(config::CONFIG_ACQUIRER_HOST_DIAL_PROFILE_ID));
		list.push_back(std::string(config::CONFIG_ACQUIRER_ACQUIRER_RESPONSE_TIMEOUT));
		list.push_back(std::string(config::CONFIG_ACQUIRER_MAX_TIP_PERCENTAGE));

		list.push_back(std::string(config::CONFIG_ACQUIRER_MAC_ENABLED));
		list.push_back(std::string(config::CONFIG_ACQUIRER_TIME_SYNC_WITH_HOST_ENABLED));
		list.push_back(std::string(config::CONFIG_ACQUIRER_OFFLINE_TXN_ENABLED));
		list.push_back(std::string(config::CONFIG_ACQUIRER_MESSAGE_ENCRYPTION_ENABLED));
		list.push_back(std::string(config::CONFIG_ACQUIRER_SETTLEMENT_ENABLED));
		list.push_back(std::string(config::CONFIG_ACQUIRER_LOGON_ENABLED));
		list.push_back(std::string(config::CONFIG_ACQUIRER_RKI_STATE));
		list.push_back(std::string(config::CONFIG_ACQUIRER_BATCH_LIMIT));
		list.push_back(std::string(config::CONFIG_ACQUIRER_NII_SWITCH));
		list.push_back(std::string(config::CONFIG_ACQUIRER_NII_TMS));
		list.push_back(std::string(config::CONFIG_ACQUIRER_NUMBER_OF_RETIRES));
		list.push_back(std::string(config::CONFIG_ACQUIRER_STARTING_STAN));

		list.push_back(std::string(config::CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT));

		list.push_back(std::string(config::CONFIG_ACQUIRER_NETWORK_PROFILE_PATH));

		list.push_back(std::string(config::CONFIG_ACQUIRER_SSL_ENABLED));

		list.push_back(std::string(config::CONFIG_ACQUIRER_MASTER_KEY));
		list.push_back(std::string(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME));
		*/
		//list.push_back(std::string(config::CONFIG_ACQUIRER_BINBLOCKENC));
	}
	else if(this->TableName == std::string(config::CONFIG_CARD)){
		view->addButton(generic::Button("CARD ABBREVATION",index++));
		list.push_back(std::string(config::CONFIG_CARD_CARD_ABBREVATION));

		view->addButton(generic::Button("CARD NAME",index++));
		list.push_back(std::string(config::CONFIG_CARD_CARD_NAME));

		view->addButton(generic::Button("PAN RANGE LOW",index++));
		list.push_back(std::string(config::CONFIG_CARD_PAN_RANGE_LOW));

		view->addButton(generic::Button("PAN RANGE HIGH",index++));
		list.push_back(std::string(config::CONFIG_CARD_PAN_RANGE_HIGH));

		view->addButton(generic::Button("ISSUER NUMBER",index++));
		list.push_back(std::string(config::CONFIG_CARD_ISSUER_NUMBER));

		view->addButton(generic::Button("ACQUIRER NUMBER",index++));
		list.push_back(std::string(config::CONFIG_CARD_ACQUIRER_NUMBER));

		view->addButton(generic::Button("MIN PAN DIGIT",index++));
		list.push_back(std::string(config::CONFIG_CARD_MIN_PAN_DIGIT));

		view->addButton(generic::Button("MAX PAN DIGIT",index++));
		list.push_back(std::string(config::CONFIG_CARD_MAX_PAN_DIGIT));

		view->addButton(generic::Button("CVV2 DIGITS",index++));
		list.push_back(std::string(config::CONFIG_CARD_CVV2_DIGITS));

		view->addButton(generic::Button("DEFAULT ACCOUNT",index++));
		list.push_back(std::string(config::CONFIG_CARD_DEFAULT_ACCOUNT));

		view->addButton(generic::Button("FLOOR LIMIT",index++));
		list.push_back(std::string(config::CONFIG_CARD_FLOOR_LIMIT));

		view->addButton(generic::Button("KEY ENTRY ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_MANUAL_PAN_ENTRY_ENABLED));

		view->addButton(generic::Button("LUHN CHECK ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_LUHN_CHECK_ENABLED));

		view->addButton(generic::Button("EXPIRY DATE CHECK ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_EXPIRY_DATE_CHECK_ENABLED));

		view->addButton(generic::Button("SERVICE CODE CHECK ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_SERVICE_CODE_CHECK_ENABLED));

		view->addButton(generic::Button("ACCOUNT SELECTION_ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_ACCOUNT_SELECTION_ENABLED));

		/*view->addButton(generic::Button("SALE ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_PURCHASE_TXN_ENABLED));

		view->addButton(generic::Button("REFUND ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_REFUND_ENABLED));

		view->addButton(generic::Button("PRE AUTH ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_PRE_AUTH_ENABLED));
*/
		view->addButton(generic::Button("MASK EXPIRY DATE ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_MASK_EXPIRY_DATE_ENABLED));
		view->addButton(generic::Button("MASK PAN ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_MASK_PAN_ENABLED));
/*
		view->addButton(generic::Button("OFFLINE ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_OFFLINE_ENABLED));
		view->addButton(generic::Button("PREAUTH ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_PREAUTH_ENABLED));

		view->addButton(generic::Button("SALE COMPLETION ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_COMPLETION_ENABLED));

		view->addButton(generic::Button("INSTALLMET ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_INSTALLMENT_ENABLED));
		view->addButton(generic::Button("VOID ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_VOID_ENABLED));
		view->addButton(generic::Button("CONSECUTIVE ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_CONSECUTIVE_ENABLED));
		*/
		view->addButton(generic::Button("QUICK PAYMENT",index++));
		list.push_back(std::string(config::CONFIG_CARD_QUICK_PAYMENT));

		view->addButton(generic::Button("GLOBAL SERVICES",index++));
		list.push_back(std::string(config::CONFIG_CARD_GLOBAL_SERVICES));

		//view->addButton(generic::Button("SAVINGS ENABLED",index++));
		//view->addButton(generic::Button("CHEQUE ENABLED",index++));
		//view->addButton(generic::Button("CREDIT ENABLED",index++));
		//list.push_back(std::string(config::CONFIG_CARD_SAVINGS_ENABLED));
		//list.push_back(std::string(config::CONFIG_CARD_CHEQUE_ENABLED));
		//list.push_back(std::string(config::CONFIG_CARD_CREDIT_ENABLED));

		//view->addButton(generic::Button("CCV2 PROMPT ENABLED",index++));
		//list.push_back(std::string(config::CONFIG_CARD_CCV2_PROMPT_ENABLED));



		//view->addButton(generic::Button("CREDIT REFUND_OFFLINE ENABLED",index++));
		//list.push_back(std::string(config::CONFIG_CARD_CREDIT_REFUND_OFFLINE_ENABLED));
		//view->addButton(generic::Button("DEBIT FBKE ENABLED",index++));
		//view->addButton(generic::Button("CREDIT FBKE ENABLED",index++));
		//view->addButton(generic::Button("PURCHASE DEBIT FBKV ENABLED",index++));
		//view->addButton(generic::Button("REFUND DEBIT FBKV ENABLED",index++));
		//view->addButton(generic::Button("PURCHASE CREDIT FBKV ENABLED",index++));
		//view->addButton(generic::Button("REFUND CREDIT FBKV ENABLED",index++));
		//view->addButton(generic::Button("CASHBACK DEBIT ENABLED",index++));
		//view->addButton(generic::Button("CASHBACK CREDIT ENABLED",index++));


		//view->addButton(generic::Button("CASHOUT DEBIT ENABLED",index++));
		//view->addButton(generic::Button("CASHOUT CREDIT ENABLED",index++));
		/*list.push_back(std::string(config::CONFIG_CARD_DEBIT_FBKE_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_CREDIT_FBKE_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_PURCHASE_DEBIT_FBKV_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_REFUND_DEBIT_FBKV_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_PURCHASE_CREDIT_FBKV_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_REFUND_CREDIT_FBKV_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_CASHBACK_DEBIT_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_CASHBACK_CREDIT_ENABLED));

		list.push_back(std::string(config::CONFIG_CARD_CASHOUT_DEBIT_ENABLED));
		list.push_back(std::string(config::CONFIG_CARD_CASHOUT_CREDIT_ENABLED));*/



		//view->addButton(generic::Button("TIP ADJ ENABLED",index++));
		//list.push_back(std::string(config::CONFIG_CARD_TIP_ADJ_ENABLED));

		//view->addButton(generic::Button("MERCHANT DEPOSIT ENABLED",index++));
		//list.push_back(std::string(config::CONFIG_CARD_MERCHANT_DEPOSIT_ENABLED));
		//view->addButton(generic::Button("VOID PURCHASE ENABLED",index++));
		//view->addButton(generic::Button("VOID TIP ADJ ENABLED",index++));
		//view->addButton(generic::Button("PIN PROCESSING ENABLED",index++));
		//view->addButton(generic::Button("PIN BYPASS ENABLED",index++));


		/*view->addButton(generic::Button("CONSECUTIVE ENABLED",index++));
		view->addButton(generic::Button("CONNECT PROFILE PATH AUTH",index++));
		view->addButton(generic::Button("ACTIVE MEDIA AUTH",index++));
		view->addButton(generic::Button("CONNECT PROFILE PATH SETTLE",index++));
		view->addButton(generic::Button("ACTIVE MEDIA AUTH SETTLE",index++));
		view->addButton(generic::Button("CREDIT INSTALLMENT ENABLED",index++));*/
	}
	else if(this->TableName == std::string(config::CONFIG_ISSUER)){
		view->addButton(generic::Button("ID",index++));
		view->addButton(generic::Button("ISSUER NAME",index++));
		view->addButton(generic::Button("ISSUER ABBREVATION",index++));
		view->addButton(generic::Button("SURCHARGE TYPE",index++));
		view->addButton(generic::Button("SURCHARGE PERCENTAGE",index++));
		view->addButton(generic::Button("SURCHARGE AMOUNT",index++));
		view->addButton(generic::Button("DEFAULT ACCOUNT TYPE",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT SWIPE MC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT SWIPE CC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT EMV MC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT EMV CC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT MANUAL MC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT MANUA _CC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT CTLS MC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT CTLS CC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT EFB MC",index++));
		view->addButton(generic::Button("PAN TRUNC FORMAT EFB CC",index++));
		view->addButton(generic::Button("PIN BYPASS ENABLED",index++));
		view->addButton(generic::Button("CVV ON MANUAL ENTRY ENABLED",index++));
		view->addButton(generic::Button("CVV ON SWIPE ENABLED",index++));
		view->addButton(generic::Button("MANUAL ENTRY ENABLED",index++));
		view->addButton(generic::Button("MERCHANT COPY ENABLED",index++));
		view->addButton(generic::Button("CUSTOMER COPY ENABLED",index++));
		view->addButton(generic::Button("EXPIRY DATE CHECK ENABLED",index++));
		view->addButton(generic::Button("LUHN CHECK ENABLED",index++));
		view->addButton(generic::Button("ACCOUNT SELECTION ENABLED",index++));
		view->addButton(generic::Button("MASK EXPIRY DATE ON MC ENABLED",index++));
		view->addButton(generic::Button("MASK EXPIRY DATE ON CC ENABLED",index++));

		list.push_back(std::string(config::CONFIG_ISSUER_ID));
		list.push_back(std::string(config::CONFIG_ISSUER_ISSUER_NAME));
		list.push_back(std::string(config::CONFIG_ISSUER_ISSUER_ABBREVATION));
		list.push_back(std::string(config::CONFIG_ISSUER_SURCHARGE_TYPE));
		list.push_back(std::string(config::CONFIG_ISSUER_SURCHARGE_PERCENTAGE));
		list.push_back(std::string(config::CONFIG_ISSUER_SURCHARGE_AMOUNT));
		list.push_back(std::string(config::CONFIG_ISSUER_DEFAULT_ACCOUNT_TYPE));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_MC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_CC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_MC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_CC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_MC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_CC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_MC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_CC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EFB_MC));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EFB_CC));
		list.push_back(std::string(config::CONFIG_ISSUER_PIN_BYPASS_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_CVV_ON_MANUAL_ENTRY_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_CVV_ON_SWIPE_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_MANUAL_ENTRY_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_MERCHANT_COPY_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_CUSTOMER_COPY_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_EXPIRY_DATE_CHECK_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_LUHN_CHECK_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_ACCOUNT_SELECTION_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_MASK_EXPIRY_DATE_ON_MC_ENABLED));
		list.push_back(std::string(config::CONFIG_ISSUER_MASK_EXPIRY_DATE_ON_CC_ENABLED));
	}
	else if(this->TableName == std::string(config::CONFIG_HOST_MERCHANT_CONFIG)){
		view->addButton(generic::Button("MERCHANT ID",index++));
		list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID));

		view->addButton(generic::Button("BATCH NUMBER",index++));
		list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER));


		//view->addButton(generic::Button("ID",index++));
		//view->addButton(generic::Button("ACQUIRER ID",index++));
		//list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_ACQUIRER_ID));


		//view->addButton(generic::Button("BUSINESS DAY HOST",index++));
		//list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_HOST));

		//view->addButton(generic::Button("BUSINESS DAY TERMINAL",index++));
		//list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL));


		//view->addButton(generic::Button("FIRST LOGON TIME",index++));
		//list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_FIRST_LOGON_TIME));
		//view->addButton(generic::Button("PING IP",index++));
		//view->addButton(generic::Button("SECOND PING IP",index++));

		//list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_ID));

		//list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_PINGIP));
		//list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_SECONDPINGIP));
	}
	else if(this->TableName == std::string(config::CONFIG_MERCHANT)){
		view->addButton(generic::Button("MERCHANT NAME",index++));
		list.push_back(std::string(config::CONFIG_MERCHANT_MERCHANT_NAME));

		view->addButton(generic::Button("MERCHANT ADDRESS",index++));
		list.push_back(std::string(config::CONFIG_MERCHANT_MERCHANT_ADDRESS));
		/*
		 view->addButton(generic::Button("ID",index++));
		view->addButton(generic::Button("MERCHANT NAME",index++));
		view->addButton(generic::Button("MERCHANT ADDRESS",index++));
		view->addButton(generic::Button("MERCHANT PASSWORD",index++));
		view->addButton(generic::Button("ADVERTISING TEXT",index++));
		view->addButton(generic::Button("RECEIPT HEADER LOGO FILE_NAME",index++));
		view->addButton(generic::Button("RECEIPT FOOTER LOGO FILE_NAME",index++));
		view->addButton(generic::Button("INVOICE NUMBER",index++));
		view->addButton(generic::Button("MAX TIP PERCENTAGE",index++));
		view->addButton(generic::Button("MAX REFUND LIMIT",index++));
		view->addButton(generic::Button("CREDIT TXN LIMIT",index++));
		view->addButton(generic::Button("DEBIT TXN LIMIT",index++));
		view->addButton(generic::Button("MANUAL ENTRY ENABLED",index++));
		view->addButton(generic::Button("PURCHASE ENABLED",index++));
		view->addButton(generic::Button("VOID ENABLED",index++));
		view->addButton(generic::Button("TIP ADJ ENABLED",index++));
		view->addButton(generic::Button("SUCHARGE ENABLED",index++));
		view->addButton(generic::Button("TECHNICAL FALLBACK ENABLED",index++));
		view->addButton(generic::Button("LOGON STATE",index++));
		view->addButton(generic::Button("MERCHANT CATEGORY CODE",index++));
		view->addButton(generic::Button("MAX TIP ALLOWED",index++));
		view->addButton(generic::Button("RECEIPT FOOTER",index++));
		view->addButton(generic::Button("RECEIPT HEADER",index++));
		view->addButton(generic::Button("PROMPT CUSTOMER COPY",index++));
		view->addButton(generic::Button("ALLOW PRE AUTHORISATION",index++));
		view->addButton(generic::Button("ALLOW EFB",index++));
		view->addButton(generic::Button("ALLOW SALE",index++));
		view->addButton(generic::Button("ALLOW REFUND ONLINE",index++));
		view->addButton(generic::Button("ALLOW REFUND OFFLINE",index++));
		view->addButton(generic::Button("ALLOW_TIPPING",index++));
		view->addButton(generic::Button("ALLOW VOID ADJUSTMENT",index++));
		view->addButton(generic::Button("ALLOW VOID OFFLINE",index++));
		view->addButton(generic::Button("ALLOW VOID SALE",index++));
		view->addButton(generic::Button("ALLOW VOID REFUND",index++));


		view->addButton(generic::Button("ALLOW VOID TIP",index++));
		view->addButton(generic::Button("ALLOW MERCHANT DEPOSIT",index++));
		view->addButton(generic::Button("ALLOW TXN ADJUST",index++));
		view->addButton(generic::Button("ALLOW CASH BACK",index++));
		view->addButton(generic::Button("PASSWORD ADJUST",index++));
		view->addButton(generic::Button("PASSWORD MANAGER",index++));
		view->addButton(generic::Button("PASSWORD OFFLINE",index++));
		view->addButton(generic::Button("PASSWORD REFUND",index++));
		view->addButton(generic::Button("PASSWORD SETTLEMENT",index++));
		view->addButton(generic::Button("PASSWORD SUPERVISOR",index++));
		view->addButton(generic::Button("PASSWORD TERMINAL",index++));
		view->addButton(generic::Button("PASSWORD TERMINAL STATISTICS",index++));
		view->addButton(generic::Button("PASSWORD TIP",index++));
		view->addButton(generic::Button("PASSWORD VOID",index++));
		view->addButton(generic::Button("LIMIT MAX CASH AMOUNT",index++));
		view->addButton(generic::Button("LIMIT REFUND FLOOR",index++));
		view->addButton(generic::Button("LIMIT REFUND MAX",index++));
		view->addButton(generic::Button("LIMIT REFUND PASSWORD",index++));
		view->addButton(generic::Button("LIMIT SALE FLOOR",index++));
		view->addButton(generic::Button("LIMIT MAX DAILY OFFLINE",index++));
		view->addButton(generic::Button("ENABLE MOTO",index++));
		view->addButton(generic::Button("SETTLEMENT STATE",index++));
		view->addButton(generic::Button("LAST AUTO SETTLE DATE",index++));
		view->addButton(generic::Button("LAST SETTLEMENT INFO",index++));
		view->addButton(generic::Button("CONFIG IMPL INDICATOR",index++));

		list.push_back(std::string(config::CONFIG_MERCHANT_ID));
		list.push_back(std::string(config::CONFIG_MERCHANT_MERCHANT_PASSWORD));
		list.push_back(std::string(config::CONFIG_MERCHANT_ADVERTISING_TEXT));
		list.push_back(std::string(config::CONFIG_MERCHANT_RECEIPT_HEADER_LOGO_FILE_NAME));
		list.push_back(std::string(config::CONFIG_MERCHANT_RECEIPT_FOOTER_LOGO_FILE_NAME));
		list.push_back(std::string(config::CONFIG_MERCHANT_INVOICE_NUMBER));
		list.push_back(std::string(config::CONFIG_MERCHANT_MAX_TIP_PERCENTAGE));
		list.push_back(std::string(config::CONFIG_MERCHANT_MAX_TIP_PERCENTAGE));
		list.push_back(std::string(config::CONFIG_MERCHANT_MAX_REFUND_LIMIT));
		list.push_back(std::string(config::CONFIG_MERCHANT_CREDIT_TXN_LIMIT));
		list.push_back(std::string(config::CONFIG_MERCHANT_DEBIT_TXN_LIMIT));
		list.push_back(std::string(config::CONFIG_MERCHANT_MANUAL_ENTRY_ENABLED));
		list.push_back(std::string(config::CONFIG_MERCHANT_PURCHASE_ENABLED));
		list.push_back(std::string(config::CONFIG_MERCHANT_VOID_ENABLED));
		list.push_back(std::string(config::CONFIG_MERCHANT_TIP_ADJ_ENABLED));
		list.push_back(std::string(config::CONFIG_MERCHANT_SUCHARGE_ENABLED));
		list.push_back(std::string(config::CONFIG_MERCHANT_TECHNICAL_FALLBACK_ENABLED));
		list.push_back(std::string(config::CONFIG_MERCHANT_LOGON_STATE));
		list.push_back(std::string(config::CONFIG_MERCHANT_MERCHANT_CATEGORY_CODE));
		list.push_back(std::string(config::CONFIG_MERCHANT_MAX_TIP_ALLOWED));
		list.push_back(std::string(config::CONFIG_MERCHANT_RECEIPT_FOOTER));
		list.push_back(std::string(config::CONFIG_MERCHANT_RECEIPT_HEADER));
		list.push_back(std::string(config::CONFIG_MERCHANT_PROMPT_CUSTOMER_COPY));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_PRE_AUTHORISATION));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_EFB));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_SALE));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_REFUND_ONLINE));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_REFUND_OFFLINE));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_TIPPING));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_VOID_ADJUSTMENT));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_VOID_OFFLINE));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_VOID_SALE));

		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_VOID_REFUND));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_VOID_TIP));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_MERCHANT_DEPOSIT));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_TXN_ADJUST));
		list.push_back(std::string(config::CONFIG_MERCHANT_ALLOW_CASH_BACK));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_ADJUST));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_MANAGER));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_OFFLINE));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_REFUND));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_SETTLEMENT));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_SUPERVISOR));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_TERMINAL));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_TERMINAL_STATISTICS));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_TIP));
		list.push_back(std::string(config::CONFIG_MERCHANT_PASSWORD_VOID));
		list.push_back(std::string(config::CONFIG_MERCHANT_LIMIT_MAX_CASH_AMOUNT));
		list.push_back(std::string(config::CONFIG_MERCHANT_LIMIT_REFUND_FLOOR));
		list.push_back(std::string(config::CONFIG_MERCHANT_LIMIT_REFUND_MAX));
		list.push_back(std::string(config::CONFIG_MERCHANT_LIMIT_REFUND_PASSWORD));
		list.push_back(std::string(config::CONFIG_MERCHANT_LIMIT_SALE_FLOOR));
		list.push_back(std::string(config::CONFIG_MERCHANT_LIMIT_MAX_DAILY_OFFLINE));
		list.push_back(std::string(config::CONFIG_MERCHANT_ENABLE_MOTO));
		list.push_back(std::string(config::CONFIG_MERCHANT_SETTLEMENT_STATE));
		list.push_back(std::string(config::CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE));
		list.push_back(std::string(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO));
		list.push_back(std::string(config::CONFIG_MERCHANT_CONFIG_IMPL_INDICATOR));
		 */

	}
	else if(this->TableName == std::string(config::CONFIG_TERMINAL)){

		view->addButton(generic::Button("Country Code",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_COUNTRY_CODE));

		view->addButton(generic::Button("Currency Code",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_CODE));

		view->addButton(generic::Button("Software Version",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_SW_VER));

		view->addButton(generic::Button("Currency Sign",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_SIGN));

		view->addButton(generic::Button("Currency Name",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_NAME));

		view->addButton(generic::Button("Currency Decimal",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_DECIMALS));

		view->addButton(generic::Button("Idle Timeout",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT));

		//view->addButton(generic::Button("Sale Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_PURCHASE_ENABLED));
		view->addButton(generic::Button("Sale Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_PURCHASE_PWD));

		//view->addButton(generic::Button("Void Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_VOID_ENABLED));
		view->addButton(generic::Button("Void Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_VOID_PWD));

		//view->addButton(generic::Button("Refund Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_REFUND_ENABLED));
		view->addButton(generic::Button("Refund Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_REFUND_PWD));

		//view->addButton(generic::Button("Pre-Auth Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_PREAUTH_ENABLED));
		view->addButton(generic::Button("Pre-Auth Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_PREAUTH_PWD));

		//view->addButton(generic::Button("Offline Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_PURCHASE_OFFLINE_ENABLED));
		view->addButton(generic::Button("Offline Sale Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_OFFLINE_PWD));

		//view->addButton(generic::Button("Sale Completion Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_COMPLETION_ENABLED));
		view->addButton(generic::Button("Sale Completion Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_COMPLETION_PWD));

		//view->addButton(generic::Button("Installment Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_INSTALLMENT_ENABLED));
		view->addButton(generic::Button("Installment Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_INSTALLMENT_PWD));

		//view->addButton(generic::Button("Key Entry Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_MANUAL_ENTRY_ENABLED));

		view->addButton(generic::Button("Settelment Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_SETTLE_PWD));

		view->addButton(generic::Button("Functions Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_SUPER_PWD));

		view->addButton(generic::Button("DCC Enable",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_DCC_ON));

		view->addButton(generic::Button("Consecutive Enable",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONSECUTIVE_ENABLED));

		view->addButton(generic::Button("Globale Services",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES));

		view->addButton(generic::Button("MCC",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_MCC));

		view->addButton(generic::Button("Keyed Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_MANUAL_PWD));

		view->addButton(generic::Button("Auto Settlement",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME));

		//view->addButton(generic::Button("Cashout Enable",index++));
		//list.push_back(std::string(config::CONFIG_TERMINAL_CASHOUT_ENABLED));
		//view->addButton(generic::Button("ENABLE_SETTLEMENT",index++));
		//view->addButton(generic::Button("ID",index++));
		//view->addButton(generic::Button("MODEL",index++));

		//view->addButton(generic::Button("IDLE LOGO FILE NAME",index++));
		//view->addButton(generic::Button("IDLE DISPLAY TXT",index++));
		//view->addButton(generic::Button("TERM PWD",index++));
		//view->addButton(generic::Button("MERCHANT PWD",index++));

		//view->addButton(generic::Button("TIP ADJUST PWD",index++));
		//view->addButton(generic::Button("DEMO PWD",index++));

		/*view->addButton(generic::Button("SETUP PWD",index++));

		view->addButton(generic::Button("MAX OFFLINE TXN COUNT",index++));
		view->addButton(generic::Button("AUTO TXN_BACK OFF TIME",index++));
		view->addButton(generic::Button("USER ENTRY TIMEOUT",index++));
		view->addButton(generic::Button("ERR MSG TIMEOUT",index++));
		view->addButton(generic::Button("OOB_CONFIG REQUIRED",index++));
		view->addButton(generic::Button("TERM_BEEP_ENABLED",index++));
		view->addButton(generic::Button("KBD_LOCK ENABLED",index++));
		view->addButton(generic::Button("ERR_BEEP ENABLED",index++));
		view->addButton(generic::Button("PREDIAL ENABLED",index++));
		view->addButton(generic::Button("DEMO_MODE ENABLED",index++));
		view->addButton(generic::Button("EXTENDED_PWD ENABLED",index++));




		view->addButton(generic::Button("TIP_ADJ_ENABLED",index++));
		view->addButton(generic::Button("TIP_AT_TABLE_ENABLED",index++));
		view->addButton(generic::Button("UMT_OFFSET_ACTION",index++));
		view->addButton(generic::Button("UMT_OFFSET_IN_MINUTES",index++));
		view->addButton(generic::Button("AUTO_SETTLE_TIME",index++));
		view->addButton(generic::Button("CONF_CHECK_TIME",index++));

		view->addButton(generic::Button("PRIVACY_LEVEL",index++));
		view->addButton(generic::Button("BAUD_RATE",index++));
		view->addButton(generic::Button("SIGNATURE_CHECK_TIMEOUT",index++));
		view->addButton(generic::Button("DATE_FORMAT",index++));
		view->addButton(generic::Button("ZERO_SETTLEMENT_ENABLED",index++));

		view->addButton(generic::Button("MAX_PIN_SIZE",index++));
		view->addButton(generic::Button("MIN_PIN_SIZE",index++));
		view->addButton(generic::Button("PIN_ENTRY_TIMEOUT",index++));
		view->addButton(generic::Button("TRANSACTION_TIMEOUT",index++));
		view->addButton(generic::Button("TRICKLE_FEED",index++));
		view->addButton(generic::Button("TERMINAL_MESSAGE",index++));
		view->addButton(generic::Button("TERMINAL_MESSAGE_ACTION",index++));
		view->addButton(generic::Button("ALLOW_FULL_PAN_PRINT",index++));
		view->addButton(generic::Button("DEMO_MODE_TIMEOUT",index++));

		view->addButton(generic::Button("MERCHANT_PWD_ENABLED",index++));
		view->addButton(generic::Button("LAST_CONFIG_DOWNLOAD_TIME",index++));
		view->addButton(generic::Button("CONFIG_UPDATE_TYPE",index++));
		view->addButton(generic::Button("CONFIG_UPDATE_STATE",index++));
		view->addButton(generic::Button("CONFIG_REQUIRED",index++));
		view->addButton(generic::Button("TIP_ENTRY_METHOD",index++));
		view->addButton(generic::Button("SETTLEMENT_BACK_OFF_TIME",index++));
		view->addButton(generic::Button("MAX_SETTLEMENT_RETRIES",index++));
		view->addButton(generic::Button("FAILED_SETTLEMENT_RETRY_COUNT",index++));


		view->addButton(generic::Button("SCREEN_SAVER_TIMEOUT",index++));
		view->addButton(generic::Button("FALLBACK_TRY_COUNT",index++));
		view->addButton(generic::Button("MAX_CONFIG_DLD_RETRIES",index++));
		view->addButton(generic::Button("CONFIG_DLD_RETRY_CNT",index++));
		view->addButton(generic::Button("CONFIG_DWD_BACKOFF_TIME",index++));
		view->addButton(generic::Button("BACKLIGHT_TIME",index++));
		view->addButton(generic::Button("SLEEP_TIME",index++));
		view->addButton(generic::Button("POWER_OFF_TIME",index++));
		view->addButton(generic::Button("PROMPT_SERVER_PASSWORD",index++));
		view->addButton(generic::Button("SOFTWARE_DOWNLOAD_TIME",index++));
		view->addButton(generic::Button("SOFTWARE_IMPLEMENTATION_TIME",index++));
		view->addButton(generic::Button("APP_INSTALLATION_DATE_TIME",index++));
		view->addButton(generic::Button("CANCELLED_ENTRY_TIME_OUT",index++));
		view->addButton(generic::Button("PAN_TRUNC_FORMAT_DISPLAY",index++));
		view->addButton(generic::Button("WARNING_MESSAGE_TIMEOUT",index++));
		view->addButton(generic::Button("LOGGING_ENABLED",index++));*/
		/*view->addButton(generic::Button("SUPPORTED_INTERFACES",index++));
		view->addButton(generic::Button("CONFIG_IMPL_INDICATOR",index++));
		view->addButton(generic::Button("ENABLE_CONSECUTIVE",index++));
		view->addButton(generic::Button("LAST_PAN",index++));
		view->addButton(generic::Button("PAN_CASHBACK_RANGES",index++));
		view->addButton(generic::Button("INSTALLMENT_PERIODS",index++));

		list.push_back(std::string(config::CONFIG_TERMINAL_ID));
		list.push_back(std::string(config::CONFIG_TERMINAL_MODEL));

		list.push_back(std::string(config::CONFIG_TERMINAL_IDLE_LOGO_FILE_NAME));
		list.push_back(std::string(config::CONFIG_TERMINAL_IDLE_DISPLAY_TXT));
		list.push_back(std::string(config::CONFIG_TERMINAL_TERM_PWD));
		list.push_back(std::string(config::CONFIG_TERMINAL_MERCHANT_PWD));


		list.push_back(std::string(config::CONFIG_TERMINAL_TIP_ADJUST_PWD));
		list.push_back(std::string(config::CONFIG_TERMINAL_DEMO_PWD));

		list.push_back(std::string(config::CONFIG_TERMINAL_MAX_OFFLINE_TXN_COUNT));
		list.push_back(std::string(config::CONFIG_TERMINAL_AUTO_TXN_BACK_OFF_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_USER_ENTRY_TIMEOUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_ERR_MSG_TIMEOUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_OOB_CONFIG_REQUIRED));
		list.push_back(std::string(config::CONFIG_TERMINAL_TERM_BEEP_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_KBD_LOCK_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_ERR_BEEP_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_PREDIAL_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_DEMO_MODE_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_EXTENDED_PWD_ENABLED));


		list.push_back(std::string(config::CONFIG_TERMINAL_TIP_ADJ_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_TIP_AT_TABLE_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_UMT_OFFSET_ACTION));
		list.push_back(std::string(config::CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES));
		list.push_back(std::string(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONF_CHECK_TIME));

		list.push_back(std::string(config::CONFIG_TERMINAL_PRIVACY_LEVEL));
		list.push_back(std::string(config::CONFIG_TERMINAL_BAUD_RATE));
		list.push_back(std::string(config::CONFIG_TERMINAL_SIGNATURE_CHECK_TIMEOUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_DATE_FORMAT));
		list.push_back(std::string(config::CONFIG_TERMINAL_ZERO_SETTLEMENT_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_ENABLE_SETTLEMENT));
		list.push_back(std::string(config::CONFIG_TERMINAL_MAX_PIN_SIZE));
		list.push_back(std::string(config::CONFIG_TERMINAL_MIN_PIN_SIZE));
		list.push_back(std::string(config::CONFIG_TERMINAL_PIN_ENTRY_TIMEOUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_TRANSACTION_TIMEOUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_TRICKLE_FEED));
		list.push_back(std::string(config::CONFIG_TERMINAL_TERMINAL_MESSAGE));
		list.push_back(std::string(config::CONFIG_TERMINAL_TERMINAL_MESSAGE_ACTION));
		list.push_back(std::string(config::CONFIG_TERMINAL_ALLOW_FULL_PAN_PRINT));
		list.push_back(std::string(config::CONFIG_TERMINAL_DEMO_MODE_TIMEOUT));

		list.push_back(std::string(config::CONFIG_TERMINAL_MERCHANT_PWD_ENABLED));
		list.push_back(std::string(config::CONFIG_TERMINAL_LAST_CONFIG_DOWNLOAD_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONFIG_UPDATE_TYPE));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONFIG_UPDATE_STATE));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONFIG_REQUIRED));
		list.push_back(std::string(config::CONFIG_TERMINAL_TIP_ENTRY_METHOD));
		list.push_back(std::string(config::CONFIG_TERMINAL_SETTLEMENT_BACK_OFF_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_MAX_SETTLEMENT_RETRIES));
		list.push_back(std::string(config::CONFIG_TERMINAL_FAILED_SETTLEMENT_RETRY_COUNT));

		list.push_back(std::string(config::CONFIG_TERMINAL_SCREEN_SAVER_TIMEOUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_FALLBACK_TRY_COUNT));
		list.push_back(std::string(config::CONFIG_TERMINAL_MAX_CONFIG_DLD_RETRIES));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONFIG_DLD_RETRY_CNT));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONFIG_DWD_BACKOFF_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_BACKLIGHT_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_SLEEP_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_POWER_OFF_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_PROMPT_SERVER_PASSWORD));
		list.push_back(std::string(config::CONFIG_TERMINAL_SOFTWARE_DOWNLOAD_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_SOFTWARE_IMPLEMENTATION_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_APP_INSTALLATION_DATE_TIME));
		list.push_back(std::string(config::CONFIG_TERMINAL_CANCELLED_ENTRY_TIME_OUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_PAN_TRUNC_FORMAT_DISPLAY));
		list.push_back(std::string(config::CONFIG_TERMINAL_WARNING_MESSAGE_TIMEOUT));
		list.push_back(std::string(config::CONFIG_TERMINAL_LOGGING_ENABLED));
		/*list.push_back(std::string(config::CONFIG_TERMINAL_SUPPORTED_INTERFACES));
		list.push_back(std::string(config::CONFIG_TERMINAL_CONFIG_IMPL_INDICATOR));
		list.push_back(std::string(config::CONFIG_TERMINAL_ENABLE_CONSECUTIVE));
		list.push_back(std::string(config::CONFIG_TERMINAL_LAST_PAN));
		list.push_back(std::string(config::CONFIG_TERMINAL_PAN_CASHBACK_RANGES));
		list.push_back(std::string(config::CONFIG_TERMINAL_INSTALLMENT_PERIODS));*/
	}	else if(this->TableName == std::string(config::CONFIG_INSTALLMENT)){

		view->addButton(generic::Button("Name",index++));
		list.push_back(std::string(config::CONFIG_INSTALLMENT_NAME));

		view->addButton(generic::Button("Fees",index++));
		list.push_back(std::string(config::CONFIG_INSTALLMENT_FEES));

		view->addButton(generic::Button("Period",index++));
		list.push_back(std::string(config::CONFIG_INSTALLMENT_PERIOD));

		view->addButton(generic::Button("Beneficiary",index++));
		list.push_back(std::string(config::CONFIG_INSTALLMENT_BENEFICIARY));
	}
}
int EditConfig::getValue(int retCode, std::string &value){

	if(retCode < 0  || retCode > list.size())
		return -1;
	value = list[retCode];
	if(value == std::string(config::CONFIG_CARD) || value == std::string(config::CONFIG_ISSUER) ||
	   value == std::string(config::CONFIG_ACQUIRER) || value == std::string(config::CONFIG_HOST_MERCHANT_CONFIG) ||
	   value == std::string(config::CONFIG_MERCHANT) || value == std::string(config::CONFIG_TERMINAL) ||
	   value == std::string(config::CONFIG_INSTALLMENT))
		return 1;
	else if(this->TableRecord== "" || configurationBack == "displayTables")
		return 2;
	else
		return 3;
}
void EditConfig::editParm(std::string name, std::string parm,std::string level){
	//configurationBack = "displayTableParamters";
	std::string sVal="";
	bool ret = false;

	config::ConfigManager* configManager = dynamic_cast<config::ConfigManager*>(AppComponents::getInstance()->getConfig());
	ret =configManager->getByIndex(parm, sVal,std::stoi(level));
	//ret  = AppComponents::getInstance()->getConfig()->get(parm, sVal);
	std::stringstream ss(name);
	std::string header;
  while (std::getline(ss, header, '.'));
	if(ret){
		std::string newValue = getConfig(header,sVal);
		if(newValue!= "###***####"){
			ret = configManager->setByIndex(parm, newValue,std::stoi(level));
			if(ret)
				generic::AlertMessageViewController::displayNotification("Edit Config", "Success To update "+ header);
			else
				generic::AlertMessageViewController::displayError("Edit Config", "Failed To Update "+ header);
		}
	}else{
		generic::AlertMessageViewController::displayError(parm, "Failed To Get this Parameter");
	}
}


std::string EditConfig::getConfig(std::string header, std::string value)
{
	generic::TextInputViewController config;
	config.setHeader(header);
	config.setData(value);
	config.execute();
	if(config.getReturnType() == VC_EVT_RET_YES)
	{
		return config.getData();

	}
	return "###***####";
}

int EditConfig::handleUIEvent(int retcode)
{
	DBGF_TRACE("EditConfig %d", retcode);

	if(retcode == VC_EVT_RET_CANCEL)
	{
		if(isComm!=1){
			if(configurationBack == "displayTables"){
				displayTables();
			} else if(configurationBack == "displayTableRecords"){
				displayTableRecords();
			} else if(configurationBack == "displayTableParamters"){
				displayTableParamters();
			}else{
				setReturnType(VC_EVT_RET_CANCEL);
				return TerminateExecution;
			}

		}else{
			if(comStack.size()>1){
				comStack.pop();
				fullPath = comStack.top();
				std::vector<std::string> menu = readTree(fullPath, false);
				if(menu.size()>0){
					//comStack.push(fullPath);
					vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();
					list.clear();
					for(int i = 0; i < menu.size();i++){
						view->addButton(generic::Button(menu[i],i));
						list.push_back(menu[i]);
					}
					BViewController::scheduleRefreshView();
				}else{
					setReturnType(VC_EVT_RET_CANCEL);
					return TerminateExecution;
				}
			}else{
				setReturnType(VC_EVT_RET_CANCEL);
				return TerminateExecution;
			}

		}
	}

	BaseView *activeView = getActiveView();

	DBGF_TRACE("ActiveView %x", (int)activeView);

	if(activeView == m_EditConfigView)
	{
		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE)
		{
			if(isComm==1){
				std::string retPath ="";
				retPath  = list[retcode];
				if(retPath != ""){
					fullPath = fullPath + "/"+ retPath;
					std::vector<std::string> menu = readTree(fullPath, false);
					if(menu.size()>0){
						comStack.push(fullPath);
						vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
						view->cleanButtonsList();
						list.clear();
						for(int i = 0; i < menu.size();i++){
							view->addButton(generic::Button(menu[i],i));
							list.push_back(menu[i]);
						}
						//retVal = commSettings.displayCommCategories(menu);
						BViewController::scheduleRefreshView();
					}else{
						//comStack.push(fullPath);
						editParm(fullPath);
						//comStack.pop();
						fullPath = comStack.top();
						//editParm(this->TableName,this->TableParamter,this->TableRecord);
						//comStack.pop();
						BViewController::scheduleRefreshView();
						//return TerminateExecution;
					}
				}
			}else
			{
				std::string value="";
				int retVal = getValue(retcode,value);
				switch(retVal){
					case 1:{
						this->TableName = value;
						this->TableRecord = "";
						displayTableRecords();
						BViewController::scheduleRefreshView();
					}
					break;
					case 2:{
						this->TableRecord = value;
						displayTableParamters();
						BViewController::scheduleRefreshView();
						}
						break;
					case 3:{
						this->TableParamter = value;
						editParm(this->TableName,this->TableParamter,this->TableRecord);
						//return TerminateExecution;
						BViewController::scheduleRefreshView();
							}
							break;
					default:
						return TerminateExecution;
				}
			}

		}//if
		else
		{

			if(retcode == VC_EVT_RET_NEXT_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_NEXT_PAGE_BUTTON");
				vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToNextPage();


			}
			else if(retcode == VC_EVT_RET_PREV_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_PREV_PAGE_BUTTON");
				vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToPrevPage();
			}

		}

	}//if m_EditConfigView

	setActiveViewByName(EditConfigId);
	scheduleRefreshView();
	return ContinueExecution;
}


// Comm

int callback_types(void *data, const char *path, struct InfoReference *info)
{
    InfoResult rc;
    InfoType type;
    int ival;
    double dval;
    char *str;
    char *bin;
    int size;
    //get type of a current node
    info_nodeGetType(info, &type);
    switch(type)
    {
    case INFO_VOID: break;
    case INFO_INTEGER:
        rc = info_nodeReadInt(info, &ival);
        printf("%d\n", ival);
        break;
    case INFO_NUMBER:
        rc = info_nodeReadDouble(info, &dval);
        printf("%f\n", dval);
        break;
    case INFO_STRING:
        rc = info_nodeReadString(info, &str);
        //addFlatMenuItem(std::string(str), "1", "");
        communicationTree.insert(std::string(path));
        //myData.push_back(std::string(path));
        break;
    case INFO_BINARY:
        rc = info_nodeReadBinary(info, (void **)&bin, &size);
        printf("Got binary of size :%d\n", size);
        break;
    }
    return 0;
}

std::vector<std::string> EditConfig::readTree(std::string path,bool readDB){
	if(readDB){
		InfoNode node;
		InfoResult rc;
		InfoDBHandle* handle;
		handle = info_opendb(DB_FILE_NAME_COMMS.c_str(), INFO_READ_WRITE);

		rc = info_walkTree(handle, INFO_ROOT, "", callback_types, NULL);


		info_closedb(handle);
	}
	this->fullPath = path;
	return communicationTree.getSubItems(this->fullPath);

	//return menu;
}
void EditConfig::displayCommTree(std::vector<std::string> menu){

	vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();

	list.clear();
	for(int i = 0; i < menu.size();i++){
		view->addButton(generic::Button(menu[i],i));
		list.push_back(menu[i]);
	}

	addView(listView);
	setActiveViewByName(m_EditConfigView->getID());
}

void EditConfig::editParm(std::string parm){
	std::string sVal="";
	bool ret = false;
	ret  = AppComponents::getInstance()->getConfig()->get(parm, sVal);
	if(ret){
		std::string newValue = getConfig(sVal);
		if(newValue!= "###***####"){
			ret = AppComponents::getInstance()->getConfig()->set(parm, newValue);
			if(ret)
				generic::AlertMessageViewController::displayNotification("Edit Config", "Success To update ");
			else
				generic::AlertMessageViewController::displayError("Edit Config", "Failed To Update ");
		}
	}else{
		generic::AlertMessageViewController::displayError(parm, "Failed To Get this Parameter");
	}
}


std::string EditConfig::getConfig( std::string value)
{
	generic::TextInputViewController config;
	//config.setHeader(header);
	config.setInputType(presentation::INPUT_ALL);
	config.setData(value);
	config.execute();
	if(config.getReturnType() == VC_EVT_RET_YES)
	{
		return config.getData();

	}
	return "###***####";
}
