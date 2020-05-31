/*
 * EditCinfigParam.cpp
 *
 *  Created on: Nov 9, 2019
 *      Author: Lenovo
 */

#include "EditConfigParam.h"
#include <bits/stdc++.h>
#include <log/liblog.h>
#include "Framework/AppComponents/AppComponents.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/Core/TMS/DBParams.h"


#include <algorithm>
#include <string.h>
#include "EditConfig.h"
#include "Framework/Presentation/Views/ScrollListView.h"
#include "Framework/Presentation/Controllers/ButtonsVC.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "Framework/AppComponents/Config/ConfigINI/ConfigINI.h"

namespace vfiafc {
std::string getConfig(std::string header, std::string value)
{
	generic::TextInputViewController config;
	config.setHeader(header);
	config.setData(value);
	config.execute();
	if(config.getReturnType() == VC_EVT_RET_YES)
	{
		return config.getData();

	}
	return "";
}
EditConfigParam::EditConfigParam(std::string aParamName):m_ParamName(aParamName) {
	// TODO Auto-generated constructor stub

}

EditConfigParam::~EditConfigParam() {
	// TODO Auto-generated destructor stub
}

void EditConfigParam::execute(){
	std::string lParamName ="";
	std::string lParamDBName="";
	std::string lRowId="";
	bool lIsComm;
	//std::string sTempParam ;
	int ret = -1;
	do{
		if(VC_EVT_RET_YES==getParamName(lParamName,lParamDBName,lRowId,lIsComm))
		{
			ret = editParamValue(lParamName,lParamDBName,lRowId,lIsComm);
		}else{
			break;
		}
	}
	while(ret == SUCCESS);
return;
}


int EditConfigParam::getParamName(std::string& aParamName,std::string& aDBParamName,std::string &aRowId,bool& aIsComm){
	generic::TextInputViewController config;
	std::string lParamName;
	std::string lParamDBName;

	int res=-1;
	bool lIsComm=false;
	std::string lRowId;
	config.setHeader("Enter parameter name:");
	do{
		lIsComm=false;
		lRowId="";
		lParamName.clear();
		lParamDBName.clear();
		config.setData(m_ParamName);
		config.execute();
		if(config.getReturnType() == VC_EVT_RET_YES)
		{
			lParamName= config.getData();
		}
		else{

			return VC_EVT_RET_CANCEL;
		}
		res=DBParams().TranslateParmeterName(lParamName,lParamDBName,lIsComm,lRowId);
		if(res<0){
             std::string strMessage;

             if(res==-2)
            	 strMessage="param name too short !";

             if(res==-1)
            	 strMessage="invalid param name !";
		     generic::AlertMessageViewController::displayError(lParamName, strMessage);
		}
	}while(res<0);

	aRowId=lRowId;
	aIsComm=lIsComm;
	aParamName=lParamName;
	aDBParamName=lParamDBName;
	return VC_EVT_RET_YES;

}
int EditConfigParam::editParamValue(std::string aParamName,std::string aDBParamName,std::string aRowId,bool aIsComm){
	std::string sVal="";
	bool ret = false;

	config::ConfigManager* configManager = dynamic_cast<config::ConfigManager*>(AppComponents::getInstance()->getConfig());

	if(!configManager)
		return -1;
	if(!aIsComm)
	{
		std::string lDatabasename;
	    std::string lTableName;
	    std::string lTableFieldName;

	    std::map<std::string, std::string> searchContext;

	    configManager->getFielTabledAndDatabaseNameFromKey(aDBParamName,lTableFieldName,lTableName,lDatabasename);


	    searchContext.clear();
	    searchContext[lTableName+".ID"] = aRowId;
	   int result = configManager->loadConfig(lTableName, searchContext);
	    if (!result)
	    {
	        DBGF_TRACE("%s table entry is missing ID: %s",lTableName.c_str(), aRowId.c_str());
			generic::AlertMessageViewController::displayError("Edit Config",  aParamName+" Not found!");
			return -1;
	    }
	}
	ret=configManager->get(aDBParamName, sVal);
	//ret  = AppComponents::getInstance()->getConfig()->get(parm, sVal);
	if(ret){
		std::string newValue = getConfig(aParamName,sVal);
		if(newValue!= ""){
			ret = configManager->set(aDBParamName, newValue);
			if(ret){
				generic::AlertMessageViewController::displayNotification("Edit Config", "Success To update "+ aDBParamName);
				return SUCCESS;
			}
			else{
				generic::AlertMessageViewController::displayError("Edit Config", "Failed To Update "+ aDBParamName);
				return -1;
			}
		}
	}else{
		generic::AlertMessageViewController::displayError(aDBParamName, "Failed To Get this Parameter");
		return -1;
	}
}

int GetsectionItems(std::string &aSectionName,
		std::map<std::string, std::string> & mapData)
{
	ConfigINI iniFile("./flash/cnf_dictionary.ini",true);

	if(iniFile.SelectSection(aSectionName))
    {
		mapData.clear();
		iniFile.GetStringParams(mapData);
		return 0;
    }
	else
	{
			int pos= aSectionName.find_last_of(".");
			if((pos!=std::string::npos)&&(pos<(aSectionName.length()-1)))
			{
				if(aSectionName[pos+1]=='*'){
					return -1;
				}
				aSectionName=aSectionName.substr(0,pos+1)+"*";

				if(iniFile.SelectSection(aSectionName))
			    {
					mapData.clear();
					iniFile.GetStringParams(mapData);
					return 0;
			    }
			}
	}
	return -1;
}

EditConfigParamList::EditConfigParamList():BViewController(view_controller::vcEditConfigList),EditConfigListId("EditConfigList"){
	isComm=0;
    m_EditConfigListView=NULL;
	list.clear();
	fullPath.clear();
	m_CurrentSectionName.clear();
}

EditConfigParamList::~EditConfigParamList(){

	}

int EditConfigParamList::displayTables(){
	vdefc::ScrollListView *listView = dynamic_cast<vdefc::ScrollListView *>(getActiveView());

	std::map<std::string, std::string> mapData;
	if(0==GetsectionItems(m_CurrentSectionName,mapData))
	{
		listView->cleanButtonsList();
		list.clear();
		int i=0;
		for(std::map<std::string,std::string>::iterator it = mapData.begin();it != mapData.end();++it,i++)
		{
			list.push_back(it->first);
			listView->addButton(generic::Button(it->first,i));
		}
		BViewController::scheduleRefreshView();
		setActiveViewByName(EditConfigListId);
		scheduleRefreshView();
		return ContinueExecution;
	}
	else{

		EditConfigParam edit_val(fullPath);
		edit_val.execute();
		return TerminateExecution;
	}
}

int EditConfigParamList::displayRecords(){
	vdefc::ScrollListView *listView = dynamic_cast<vdefc::ScrollListView *>(getActiveView());

	if(isComm == 0){
		if(std::count(m_CurrentSectionName.begin(),m_CurrentSectionName.end(),'.')==1){
			std::string row = getConfig("Enter Data","");
			if(row !=""){
				fullPath = m_CurrentSectionName+"."+row+".";
				EditConfigParam edit_val(fullPath);
				edit_val.execute();
			}
			return TerminateExecution;
		}else{
			displayTables();
		}
	}else{
		displayTables();
	}
}
int EditConfigParamList::handleUIEvent(int retcode){
	DBGF_TRACE("EditConfigParamList %d", retcode);

	if(retcode == VC_EVT_RET_CANCEL)
	{
		setReturnType(VC_EVT_RET_CANCEL);
		return TerminateExecution;
	}

	BaseView *activeView = getActiveView();

	DBGF_TRACE("ActiveView %x", (int)activeView);

	if(activeView == m_EditConfigListView)
	{
		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE)
		{

			if(m_CurrentSectionName.length()>0)
			{
                m_CurrentSectionName+=".";
                fullPath+=".";
			}
			else
			{
				if(list[retcode]=="2")
				{
					isComm=1;
				}
			}
			m_CurrentSectionName+=list[retcode];
			fullPath+=list[retcode];
			return displayRecords();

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

	setActiveViewByName(EditConfigListId);
	scheduleRefreshView();
	return ContinueExecution;
}
void EditConfigParamList::preExecute(){
	vdefc::ScrollListView *listView = new vdefc::ScrollListView(EditConfigListId);
	m_EditConfigListView = dynamic_cast<BaseView *>(listView);


	std::map<std::string, std::string> mapData;


	listView->SetTimeoutInMillisecs(-1);

	listView->setTitle("Edit Configuration");
	listView->setHeader("Select Item");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
	listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);


	if(GetsectionItems(m_CurrentSectionName,mapData)==0){
	int i=0;
	for(std::map<std::string,std::string>::iterator it = mapData.begin();it != mapData.end();++it,i++)
	{
		list.push_back(it->first);
		listView->addButton(generic::Button(it->first,i));
	}
	}
	addView(listView);
	setActiveViewByName(m_EditConfigListView->getID());
}
} /* namespace vfiafc */
