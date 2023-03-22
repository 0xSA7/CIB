
#include "LogInViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\presentation\UI\Translation.h"
#include "Framework\presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\presentation\Views\LogInView.h"

#include "Framework\presentation\Controllers\AlertMessageViewController.h"
#include <unistd.h>

namespace generic
{

const int positiveButtonRetcode = -113;
const int negativeButtonRetcode = -114;


LogInViewController::LogInViewController() : BViewController(view_controller::vcIDDataEntry),
		mOrigUpdateEventProp(0),m_minInputLen(0),m_minInputLen_2(0)
{
    init();
}

void LogInViewController::init()
{
	presentationLogin::LogInView *logInView = new presentationLogin::LogInView();
    view = logInView;

    logInView->setPositiveButtonRetcode(VC_EVT_RET_YES);
    logInView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);

    logInView->setPositiveButtonCaption("OK");
    logInView->setClearButtonRetcode(VC_EVT_RET_CLEAR);

    addView("main", view);
    setActiveViewByName("main");
}

LogInViewController::~LogInViewController()
{
}

void LogInViewController::setTitle(const std::string &title)
{
	view->setTitle(title);
}

void LogInViewController::setValues(const std::string &value1,const std::string value2, const std::string alignment)
{
	presentationLogin::LogInView*tv = (presentationLogin::LogInView*)view;
	tv->setValues(value1,value2,alignment);
}

void LogInViewController::setInputMaxlength(const int aMaxLen)
{
	((presentationLogin::LogInView *)view)->setMaxSize(aMaxLen);
}
void LogInViewController::setInputMaxlength_2(const int aMaxLen)
{
	((presentationLogin::LogInView *)view)->setMaxSize_2(aMaxLen);
}

void LogInViewController::setInputMinlength(const int aMinLen)
{
	m_minInputLen=aMinLen;
}
void LogInViewController::setInputMinlength_2(const int aMinLen)
{
	m_minInputLen_2=aMinLen;
}

void LogInViewController::setInputMaxVal( std::string aMaxVal)
{
	if(m_strFrmt.length())
	{
		if((m_strFrmt.length()!=aMaxVal.length())/*||(!deformatInputData(aMaxVal))*/){
			return;
		}
		splitInputData(aMaxVal,m_MaxVal);

	}
	else
	{

		m_MaxVal.push_back(aMaxVal);
	}
}
void LogInViewController::setInputMaxVal_2( std::string aMaxVal)
{
	if(m_strFrmt_2.length())
	{
		if((m_strFrmt_2.length()!=aMaxVal.length())/*||(!deformatInputData(aMaxVal))*/){
			return;
		}
		splitInputData_2(aMaxVal,m_MaxVal_2);

	}
	else
	{

		m_MaxVal_2.push_back(aMaxVal);
	}
}

void LogInViewController::setInputMinVal( std::string aMinVal)
{
	if(m_strFrmt.length())
	{
		if((m_strFrmt.length()!=aMinVal.length())/*||(!deformatInputData(aMinVal))*/){
			return;
		}
		splitInputData(aMinVal,m_MinVal);

	}
	else
	{

		m_MinVal.push_back(aMinVal);
	}
}
void LogInViewController::setInputMinVal_2( std::string aMinVal)
{
	if(m_strFrmt_2.length())
	{
		if((m_strFrmt_2.length()!=aMinVal.length())/*||(!deformatInputData(aMinVal))*/){
			return;
		}
		splitInputData_2(aMinVal,m_MinVal_2);

	}
	else
	{

		m_MinVal_2.push_back(aMinVal);
	}
}

void LogInViewController::splitInputData( std::string aData,std::vector<std::string> &aSplittedData)
{
	std::string lStringItem;
	if((!aData.length())|| (!m_strFrmt.length()))
		return;
	int lIndx=0;
	while(lIndx<aData.length()){
		char lCharType=m_strFrmt.at(lIndx);
		switch(lCharType)
		{
		case 'N':
		case 'C':
		case 'A':
		case 'T':
		case 'B':
			lStringItem+=aData.at(lIndx);
			break;
		default:
			//it is a seperator
			aSplittedData.push_back(lStringItem);
			lStringItem.clear();
			break;
		}
		lIndx++;
	}
	if(lStringItem.length()>0){
	aSplittedData.push_back(lStringItem);
	}
}
void LogInViewController::splitInputData_2( std::string aData,std::vector<std::string> &aSplittedData)
{
	std::string lStringItem;
	if((!aData.length())|| (!m_strFrmt_2.length()))
		return;
	int lIndx=0;
	while(lIndx<aData.length()){
		char lCharType=m_strFrmt_2.at(lIndx);
		switch(lCharType)
		{
		case 'N':
		case 'C':
		case 'A':
		case 'T':
		case 'B':
			lStringItem+=aData.at(lIndx);
			break;
		default:
			//it is a seperator
			aSplittedData.push_back(lStringItem);
			lStringItem.clear();
			break;
		}
		lIndx++;
	}
	if(lStringItem.length()>0){
	aSplittedData.push_back(lStringItem);
	}
}

void LogInViewController::setHeader(const std::string &header)
{
    view->setHeader(header);
}


void LogInViewController::setData(std::string data){
	presentationLogin::LogInView*tv = (presentationLogin::LogInView*)view;
	tv->setDataStr(data);
}
void LogInViewController::setData_2(std::string data){
	presentationLogin::LogInView*tv = (presentationLogin::LogInView*)view;
	tv->setDataStr_2(data);
}

void LogInViewController::setInputType(presentationLogin::INPUT_ALLOWED_DATA_TYPES type){
	presentationLogin::LogInView*tv = (presentationLogin::LogInView*)view;
	tv->setInputDataType(type);
}
void LogInViewController::setInputType_2(presentationLogin::INPUT_ALLOWED_DATA_TYPES type){
	presentationLogin::LogInView*tv = (presentationLogin::LogInView*)view;
	tv->setInputDataType_2(type);
}

int LogInViewController::handleUIEvent(int retcode)
{
	DBGF_TRACE("LogInViewController:handleUIEvent = [%d]", retcode);

    int returnVal = ContinueExecution;

    switch (retcode)
    {
		// System values
		case vfigui::UI_ERR_WAIT_TIMEOUT:
			DBGF_TRACE("handleUIEvent skip this event (do nothing)")
			;
			break;
		case vfigui::UI_ERR_TIMEOUT:
		{
			setReturnType(VC_EVT_RET_TIMEOUT);
			returnVal = TerminateExecution;
			break;
		}
		case VC_EVT_RET_YES: //positiveButtonRetcode
			{
				DBGF_TRACE("handleUIEvent: Positive button has been pressed");

				presentationLogin::LogInView*tv = (presentationLogin::LogInView*)view;

				std::string lCurrentData=((presentationLogin::LogInView*)view)->getDataStr();

				std::string lCurrentData_2=((presentationLogin::LogInView*)view)->getDataStr_2();
				if((( (m_minInputLen==0) || (lCurrentData.length()>=m_minInputLen)) && isInRange(lCurrentData) &&deformatInputData(lCurrentData))
						&&
				   (( (m_minInputLen_2==0) || (lCurrentData_2.length()>=m_minInputLen_2)) && isInRange_2(lCurrentData_2) &&deformatInputData_2(lCurrentData_2)))
				{

					m_strData = lCurrentData;
					m_strData_2 = lCurrentData_2;

				setReturnType(VC_EVT_RET_YES);
				returnVal = TerminateExecution;
				}
				else
				{
		       		generic::AlertMessageViewController::displayError(tr(UI_STR_INVALID_INPUT),tr(UI_STR_INVALID_INPUT));
		       	    checkInputUpdate(lCurrentData);
		       	    checkInputUpdate_2(lCurrentData_2);
					((presentationLogin::LogInView*)view)->setDataStr(lCurrentData);
					((presentationLogin::LogInView*)view)->setDataStr_2(lCurrentData_2);
				    vfigui::uiSetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, 1);
					scheduleRefreshView();
				}
			}
			break;
		case VC_EVT_RET_CANCEL:
			{
				DBGF_TRACE("handleUIEvent: Negative button has been pressed");
				setReturnType(VC_EVT_RET_NO);
				returnVal = TerminateExecution;
			}
 
			break;

		case VC_EVT_RET_UPDATE_EVT:
		{
			DBGF_TRACE("handleUIEvent: LogInViewController VC_EVT_RET_UPDATE_EVT received!! val: %s",((presentationLogin::LogInView*)view)->getDataStr().c_str());

			std::string lCurrentData=((presentationLogin::LogInView*)view)->getDataStr();
			std::string lCurrentData_2=((presentationLogin::LogInView*)view)->getDataStr_2();
			if( checkInputUpdate(lCurrentData) && checkInputUpdate_2(lCurrentData_2))
			{
				((presentationLogin::LogInView*)view)->setDataStr(lCurrentData);
				((presentationLogin::LogInView*)view)->setDataStr_2(lCurrentData_2);
				scheduleRefreshView();
			}
		}

		break;
		default:
		{
			DBGF_TRACE("handleUIEvent unexpected retcode. refreshing... %d", retcode);
			scheduleRefreshView();
			break;
		}
	
    }

    return returnVal;
}

int LogInViewController::handleTimerEvent(long timerId)
{
    DBGF_TRACE("received a timer event. handle %ld", timerId);

    return ContinueExecution;
}
void LogInViewController::preExecute() {

	vfigui::uiGetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, &mOrigUpdateEventProp);
    vfigui::uiSetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, 1);
    vfigui::uiSetPropertyInt(vfigui::UI_PROP_PASSWORD_SHOW_CHAR,2000);//for password input show the char for 2 sec before being masked
	DBGF_TRACE("LogInViewController::preExecute()");
}

void LogInViewController::postExecute() {
	vfigui::uiSetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, mOrigUpdateEventProp);
	DBGF_TRACE("LogInViewController::postExecute()");
}

/**
 * checks the updated input against its format
 * @param[in/out ] aInputUpdate: the user input data and the newly formatted value if needed
 * @return true/false if view refresh is needed or not.
 */
bool LogInViewController::checkInputUpdate(std::string &aInputUpdate){
std::string lData=aInputUpdate;
deformatInputData(lData);
formatInputData(lData);
if(lData!=aInputUpdate)
{
	DBGF_TRACE("LogInViewController::checkInputUpdate new value:%s ",lData.c_str());
	aInputUpdate=lData;
	return true;
}
return false;
}
bool LogInViewController::checkInputUpdate_2(std::string &aInputUpdate){
	std::string lData=aInputUpdate;
	deformatInputData_2(lData);
	formatInputData_2(lData);
	if(lData!=aInputUpdate)
	{
		DBGF_TRACE("LogInViewController::checkInputUpdate new value:%s ",lData.c_str());
		aInputUpdate=lData;
		return true;
	}
	return false;
}

bool LogInViewController::isInRange(std::string &aInputData){
	bool lMinChck=false,lMaxChck=false;
	std::vector<std::string> lInputDataSplitted;
	if(!m_strFrmt.length())
		return true;
	if((!aInputData.length())||(aInputData.length()<m_strFrmt.length()))
		return false;
	splitInputData(aInputData,lInputDataSplitted);
	if(m_MaxVal.size())
	{
		 if(cmpSplittedData(lInputDataSplitted,m_MaxVal)>0)
		 {
			 lMaxChck=false;
		 }
		 else
		 {
			 lMaxChck=true;
		 }

	}
	else{
		lMaxChck=true;
	}
	if(m_MinVal.size())
	{
		 if(cmpSplittedData(lInputDataSplitted,m_MinVal)<0)
		 {
			 lMinChck=false;
		 }
		 else{
			 lMinChck=true;
		 }

	}
	else{
		lMinChck=true;
	}
	return lMaxChck&&lMinChck;
}
bool LogInViewController::isInRange_2(std::string &aInputData){
	bool lMinChck=false,lMaxChck=false;
	std::vector<std::string> lInputDataSplitted;
	if(!m_strFrmt_2.length())
		return true;
	if((!aInputData.length())||(aInputData.length()<m_strFrmt_2.length()))
		return false;
	splitInputData_2(aInputData,lInputDataSplitted);
	if(m_MaxVal_2.size())
	{
		 if(cmpSplittedData(lInputDataSplitted,m_MaxVal_2)>0)
		 {
			 lMaxChck=false;
		 }
		 else
		 {
			 lMaxChck=true;
		 }

	}
	else{
		lMaxChck=true;
	}
	if(m_MinVal_2.size())
	{
		 if(cmpSplittedData(lInputDataSplitted,m_MinVal_2)<0)
		 {
			 lMinChck=false;
		 }
		 else{
			 lMinChck=true;
		 }

	}
	else{
		lMinChck=true;
	}
	return lMaxChck&&lMinChck;
}

int LogInViewController::cmpSplittedData(std::vector<std::string> &aSplittedInputData_1,std::vector<std::string> &aSplittedInputData_2){

	if(aSplittedInputData_1.size()!=aSplittedInputData_2.size())
	{
		return aSplittedInputData_1.size()-aSplittedInputData_2.size();
	}

	if(!aSplittedInputData_1.size())
	{
		return 0;
	}
	std::vector<int> res;
	for(int i=0;i<aSplittedInputData_1.size();i++)
	{
		if(aSplittedInputData_1.at(i).compare(aSplittedInputData_2.at(i))>0)
		res.push_back( 1);
		else if((aSplittedInputData_1.at(i).compare(aSplittedInputData_2.at(i))<0))
			res.push_back( -1);
		else
			res.push_back( 0);

	}
//has 1
	for(int i=0;i<res.size();i++)
	{
		if(res.at(i)==1)
			return 1;
	}
//has -1
	for(int i=0;i<res.size();i++)
	{
		if(res.at(i)==-1)
			return -1;
	}
//then all zeors
	return 0;
}
/**
 * deformat the input against its format
 * @param[in/out ] aInputUpdate: formatted input data and the newly deformatted value if needed
 * @return true/false for valid/invalid input data.
 */
bool LogInViewController::deformatInputData(std::string &aInputUpdate){
	DBGF_TRACE("LogInViewController::deformatInputdata() ");
	std::string lDeformattedData;
	bool res=true;
	for(int i=0,j=0;(i<m_strFrmt.length()) && (j<aInputUpdate.length());i++)
	{
		char lCharType=m_strFrmt.at(i);
		switch(lCharType)
		{
		case 'N':
			if(std::isdigit(aInputUpdate.at(j)))
			{
				lDeformattedData+=aInputUpdate.at(j);
			}
			else
			{
				res=false;
			}
			j++;
			break;
		case 'C':
			if(std::isalpha(aInputUpdate.at(j)))
				{
					lDeformattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'A':
			if(std::isalnum(aInputUpdate.at(j)))
				{
					lDeformattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'T':
			lDeformattedData+=aInputUpdate.at(j);

			j++;
			break;

		case 'B':
			if((std::isdigit(aInputUpdate.at(j)))&& ( ((aInputUpdate.at(j)-30)==0)||((aInputUpdate.at(j)-30)==1)))
				{
					lDeformattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		default:
			//it is a seperator
			if(aInputUpdate.at(j)==lCharType)
			{
				j++;
			}

			break;
		}

	}

	if(lDeformattedData.length()&&(lDeformattedData!=aInputUpdate))
	{

		DBGF_TRACE("deformatted  value: %s orig value: %s",lDeformattedData.c_str(),aInputUpdate.c_str());
		aInputUpdate=lDeformattedData;
	}
	return res;

}
bool LogInViewController::deformatInputData_2(std::string &aInputUpdate){
	DBGF_TRACE("LogInViewController::deformatInputdata_2() ");
	std::string lDeformattedData;
	bool res=true;
	for(int i=0,j=0;(i<m_strFrmt_2.length()) && (j<aInputUpdate.length());i++)
	{
		char lCharType=m_strFrmt_2.at(i);
		switch(lCharType)
		{
		case 'N':
			if(std::isdigit(aInputUpdate.at(j)))
			{
				lDeformattedData+=aInputUpdate.at(j);
			}
			else
			{
				res=false;
			}
			j++;
			break;
		case 'C':
			if(std::isalpha(aInputUpdate.at(j)))
				{
					lDeformattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'A':
			if(std::isalnum(aInputUpdate.at(j)))
				{
					lDeformattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'T':
			lDeformattedData+=aInputUpdate.at(j);

			j++;
			break;

		case 'B':
			if((std::isdigit(aInputUpdate.at(j)))&& ( ((aInputUpdate.at(j)-30)==0)||((aInputUpdate.at(j)-30)==1)))
				{
					lDeformattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		default:
			//it is a seperator
			if(aInputUpdate.at(j)==lCharType)
			{
				j++;
			}

			break;
		}

	}

	if(lDeformattedData.length()&&(lDeformattedData!=aInputUpdate))
	{

		DBGF_TRACE("deformatted  value: %s orig value: %s",lDeformattedData.c_str(),aInputUpdate.c_str());
		aInputUpdate=lDeformattedData;
	}
	return res;

}
/**
 * format the input against its format
 * @param[in/out ] aInputUpdate: deformatted input data and the newly formatted value if needed
 * @return true/false for valid/invalid input data.
 */
bool LogInViewController::formatInputData(std::string &aInputUpdate){
//N numbers
//C characters
//A alphanumeric
//T text
//B binary (0 or 1)

	DBGF_TRACE("LogInViewController::formatInputdata() ");
	std::string lFormattedData;
	int lInstChr=0;
	bool res=true;
	for(int i=0,j=0;(i<m_strFrmt.length()) && (j<m_strFrmt.length());i++)
	{
		char lCharType=m_strFrmt.at(i);
		switch(lCharType)
		{
		case 'N':
			if((j<aInputUpdate.length())&&std::isdigit(aInputUpdate.at(j)))
			{
				lFormattedData+=aInputUpdate.at(j);

			}
			else
			{
				res=false;
			}
			j++;
			break;
		case 'C':
			if((j<aInputUpdate.length())&&std::isalpha(aInputUpdate.at(j)))
				{
				lFormattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'A':
			if((j<aInputUpdate.length())&&std::isalnum(aInputUpdate.at(j)))
				{
				lFormattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'T':
			if(j<aInputUpdate.length())
			{
			lFormattedData+=aInputUpdate.at(j);
			}
			j++;

			break;

		case 'B':
			if((j<aInputUpdate.length())&&(std::isdigit(lCharType))&& ( ((aInputUpdate.at(j)-30)==0)||((aInputUpdate.at(j)-30)==1)))
				{
				lFormattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		default:
			if((lFormattedData.length()==i)&&((aInputUpdate.length()+lInstChr) > i)){
			lFormattedData+=lCharType;
			lInstChr++;
			}
			break;
		}

	}

	if(lFormattedData.length()&&(lFormattedData!=aInputUpdate))
	{

		DBGF_TRACE("formatted  value: %s orig value: %s",lFormattedData.c_str(),aInputUpdate.c_str());
		aInputUpdate=lFormattedData;
	}
	return res;
}
bool LogInViewController::formatInputData_2(std::string &aInputUpdate)
{

	DBGF_TRACE("LogInViewController::formatInputdata() ");
	std::string lFormattedData;
	int lInstChr=0;
	bool res=true;
	for(int i=0,j=0;(i<m_strFrmt_2.length()) && (j<m_strFrmt_2.length());i++)
	{
		char lCharType=m_strFrmt_2.at(i);
		switch(lCharType)
		{
		case 'N':
			if((j<aInputUpdate.length())&&std::isdigit(aInputUpdate.at(j)))
			{
				lFormattedData+=aInputUpdate.at(j);

			}
			else
			{
				res=false;
			}
			j++;
			break;
		case 'C':
			if((j<aInputUpdate.length())&&std::isalpha(aInputUpdate.at(j)))
				{
				lFormattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'A':
			if((j<aInputUpdate.length())&&std::isalnum(aInputUpdate.at(j)))
				{
				lFormattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		case 'T':
			if(j<aInputUpdate.length())
			{
			lFormattedData+=aInputUpdate.at(j);
			}
			j++;

			break;

		case 'B':
			if((j<aInputUpdate.length())&&(std::isdigit(lCharType))&& ( ((aInputUpdate.at(j)-30)==0)||((aInputUpdate.at(j)-30)==1)))
				{
				lFormattedData+=aInputUpdate.at(j);
				}
			else
			{
				res=false;
			}

			j++;
			break;
		default:
			if((lFormattedData.length()==i)&&((aInputUpdate.length()+lInstChr) > i)){
			lFormattedData+=lCharType;
			lInstChr++;
			}
			break;
		}

	}

	if(lFormattedData.length()&&(lFormattedData!=aInputUpdate))
	{

		DBGF_TRACE("formatted  value: %s orig value: %s",lFormattedData.c_str(),aInputUpdate.c_str());
		aInputUpdate=lFormattedData;
	}
	return res;
}
}

