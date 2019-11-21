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
		view->addButton(generic::Button("ID",index++));
		list.push_back(std::string(config::CONFIG_CARD_ID));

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

		view->addButton(generic::Button("MASK EXPIRY DATE ENABLED",index++));
		list.push_back(std::string(config::CONFIG_CARD_MASK_EXPIRY_DATE_ENABLED));

		view->addButton(generic::Button("QUICK PAYMENT",index++));
		list.push_back(std::string(config::CONFIG_CARD_QUICK_PAYMENT));

		view->addButton(generic::Button("GLOBAL SERVICES",index++));
		list.push_back(std::string(config::CONFIG_CARD_GLOBAL_SERVICES));
	}
	else if(this->TableName == std::string(config::CONFIG_ISSUER)){

		view->addButton(generic::Button("ISSUER NAME",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_ISSUER_NAME));

		view->addButton(generic::Button("ISSUER ABBREVATION",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_ISSUER_ABBREVATION));

		view->addButton(generic::Button("PAN TRUNC FORMAT SWIPE MC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_MC));

		view->addButton(generic::Button("PAN TRUNC FORMAT SWIPE CC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_CC));

		view->addButton(generic::Button("PAN TRUNC FORMAT EMV MC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_MC));

		view->addButton(generic::Button("PAN TRUNC FORMAT EMV CC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_CC));

		view->addButton(generic::Button("PAN TRUNC FORMAT MANUAL MC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_MC));

		view->addButton(generic::Button("PAN TRUNC FORMAT MANUA _CC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_CC));

		view->addButton(generic::Button("PAN TRUNC FORMAT CTLS MC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_MC));

		view->addButton(generic::Button("PAN TRUNC FORMAT CTLS CC",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_CC));

		view->addButton(generic::Button("PIN BYPASS ENABLED",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_PIN_BYPASS_ENABLED));
		view->addButton(generic::Button("CVV ON MANUAL ENTRY ENABLED",index++));
		list.push_back(std::string(config::CONFIG_ISSUER_CVV_ON_MANUAL_ENTRY_ENABLED));

	}
	else if(this->TableName == std::string(config::CONFIG_HOST_MERCHANT_CONFIG)){
		view->addButton(generic::Button("MERCHANT ID",index++));
		list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID));

		view->addButton(generic::Button("BATCH NUMBER",index++));
		list.push_back(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER));
	}
	else if(this->TableName == std::string(config::CONFIG_MERCHANT)){
		view->addButton(generic::Button("MERCHANT NAME",index++));
		list.push_back(std::string(config::CONFIG_MERCHANT_MERCHANT_NAME));

		view->addButton(generic::Button("MERCHANT ADDRESS",index++));
		list.push_back(std::string(config::CONFIG_MERCHANT_MERCHANT_ADDRESS));

	}
	else if(this->TableName == std::string(config::CONFIG_TERMINAL)){

		view->addButton(generic::Button("Country Code",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_COUNTRY_CODE));

		view->addButton(generic::Button("Currency Code",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_CODE));


		view->addButton(generic::Button("Currency Sign",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_SIGN));

		view->addButton(generic::Button("Currency Name",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_NAME));

		view->addButton(generic::Button("Currency Decimal",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_CURRENCY_DECIMALS));

		view->addButton(generic::Button("Idle Timeout",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT));

		view->addButton(generic::Button("Sale Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_PURCHASE_PWD));

		view->addButton(generic::Button("Void Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_VOID_PWD));

		view->addButton(generic::Button("Refund Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_REFUND_PWD));

		view->addButton(generic::Button("Pre-Auth Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_PREAUTH_PWD));

		view->addButton(generic::Button("Offline Sale Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_OFFLINE_PWD));


		view->addButton(generic::Button("Sale Completion Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_COMPLETION_PWD));

		view->addButton(generic::Button("Installment Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_INSTALLMENT_PWD));

		view->addButton(generic::Button("Settelment Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_SETTLE_PWD));

		view->addButton(generic::Button("Functions Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_SUPER_PWD));

		view->addButton(generic::Button("DCC Enable",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_DCC_ON));

		view->addButton(generic::Button("Globale Services",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES));

		view->addButton(generic::Button("MCC",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_MCC));

		view->addButton(generic::Button("Keyed Password",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_MANUAL_PWD));

		view->addButton(generic::Button("Auto Settlement",index++));
		list.push_back(std::string(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME));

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
