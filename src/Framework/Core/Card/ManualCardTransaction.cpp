/*
 * ManualCardTransaction.cpp
 *
 *  Created on: Jun 24, 2019
 *      Author: Lenovo
 */

#include <stdio.h>
#include <string>
#include <sstream>
#include <string.h>
#include <iomanip>
#include <time.h>



#include <log/liblog.h>
#include <stdio.h>
#include <string>
#include <tec/tec.h>
#include <sstream>
#include <iomanip>
#include <log/liblog.h>
#include "CardTags.h"
#include "Framework\Core\Shared\TransactionInfo.h"


#include "Framework/Core/Utilities/bcd_utils.h"
#include "Framework/Core/Utilities/string_utils.h"
#include "Framework/Presentation/UI/direct.h"
#include "Framework/Core/Card/CardTags.h"
#include "Framework/AppComponents/Card/MerchantTags.h"
#include "Framework/Core/Utilities/util.h"
#include "Framework/Core/Shared/TransactionInfo.h"
#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"
#include "Framework/AppComponents/Acquirer/AcquirerTags.h"
#include "html/gui.h"

#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "ManualCardTransaction.h"

#include "Framework\Presentation\Controllers\FlatMenuVC.h"
#include "Presentation\Controllers\MainMenuVC.h"
#ifdef _VRXEVO
#include <sec/libseccmd.h>
#endif
namespace card
{
ManualCardTransaction::ManualCardTransaction() {
	m_CardContainer=NULL;

}

ManualCardTransaction::~ManualCardTransaction() {
	 CloseSession();
}
int ManualCardTransaction::InitSession()
{
    return CARD_SUCCESS;
}

int ManualCardTransaction::CloseSession()
{
    return CARD_SUCCESS;
}
int ManualCardTransaction::GetPANFromUser()
{

	generic::TextInputViewController l_PANInputView;
	l_PANInputView.setTitle(tr(UI_STR_CARD_NUMBER_ENTRY_HEADER));
	l_PANInputView.setHeader(tr(UI_STR_CARD_NUMBER_ENTRY_HEADER));
	l_PANInputView.setInputType(presentation::INPUT_NUMBERS);
	l_PANInputView.setInputMaxlength(19);
	l_PANInputView.setInputMinlength(14);
	//l_PANInputView.setMessage(tr(UI_STR_CARD_NUMBER_ENTRY_HEADER));
	//l_PANInputView.setInputDataType(generic::INPUT_NUMBERS);
	l_PANInputView.execute();
	if(l_PANInputView.getReturnType() == VC_EVT_RET_YES)
	{
		m_CardContainer->SetDataString(TAG_CARD_PAN,l_PANInputView.getData());
		return CARD_SUCCESS;
	}
    return CARD_MANDATE_DATA_MISSING;
}
int ManualCardTransaction::GetEXPFromUser()
{
    generic::TextInputViewController l_EXPInputView;
	l_EXPInputView.setTitle(tr(UI_STR_CARD_EXPIRY_ENTRY_HEADER));
	l_EXPInputView.setHeader(tr(UI_STR_CARD_EXPIRY_ENTRY_HEADER) + "MM/YY");
	//l_EXPInputView.setMessage(tr(UI_STR_CARD_EXPIRY_ENTRY_HEADER));
	l_EXPInputView.setInputType(presentation::INPUT_NUMBERS);
	l_EXPInputView.setInputMaxlength(5);
	l_EXPInputView.setInputMinlength(5);
	l_EXPInputView.setInputFormat("NN/NN");
	l_EXPInputView.setInputMaxVal("12/99");
	l_EXPInputView.setInputMinVal("08/19");
	l_EXPInputView.execute();
	 if((l_EXPInputView.getReturnType() == VC_EVT_RET_YES)&&(l_EXPInputView.getData().length()==4))
	{
		 std::string lExpDate;
		 lExpDate+=l_EXPInputView.getData().substr(2,2)+l_EXPInputView.getData().substr(0,2);
		m_CardContainer->SetDataString(TAG_CARD_EXPIRY_DATE,lExpDate);
		return CARD_SUCCESS;
	}
    return CARD_MANDATE_DATA_MISSING;
}
int  ManualCardTransaction::GetCVVFromUser()
{
	generic::TextInputViewController l_CVVInputView;
	l_CVVInputView.setTitle(tr(UI_STR_CARD_CVV_ENTRY_HEADER));
	l_CVVInputView.setHeader(tr(UI_STR_CARD_CVV_ENTRY_HEADER));
	l_CVVInputView.setInputType(presentation::INPUT_NUMBERS);
	l_CVVInputView.setInputMaxlength(3);
	l_CVVInputView.setInputMinlength(3);
	l_CVVInputView.execute();
	 if(l_CVVInputView.getReturnType() == VC_EVT_RET_YES)
	 {
		 int l_intCVV=0;

		 if((!l_CVVInputView.getData().empty())&&(l_CVVInputView.getData().length()==3) )
		 {
			 sscanf(l_CVVInputView.getData().c_str(),"%3d",&l_intCVV);
			 if(l_intCVV>0)
			 {
			   m_CardContainer->SetDataString(TAG_CARD_CVV,l_CVVInputView.getData());
			 }
		 }
		 else
			return CARD_MANDATE_DATA_MISSING;

	 }
	 else
	 {
		 //Get cancel reason
			 generic::ButtonsVC l_selectCVVReason(generic::SCROLL_LIST_STYLE);
			std::string txnName = "";
			m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);
			l_selectCVVReason.setHeader(tr(UI_STR_ENTER_CVV_BYPASS_REASON));
			l_selectCVVReason.setTitle(txnName);
			l_selectCVVReason.setMessage(tr(UI_STR_ENTER_CVV_BYPASS_REASON));
			l_selectCVVReason.addButton(generic::Button("NOT PROVIDED",1));
			l_selectCVVReason.addButton(generic::Button("PRESENT BUT ILLEGIBLE",2));
			l_selectCVVReason.addButton(generic::Button("NO CVV2 VALUE IS PRESENT",3));
			l_selectCVVReason.execute();
			if (l_selectCVVReason.getReturnType() != VC_EVT_RET_VALUE)
			{
				ERROR_RETURN(CARD_MANDATE_DATA_MISSING);
			}
			else{
				switch(l_selectCVVReason.getSelectedButton().Retcode){
				case 1:
					m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"0");
					break;
				case 2:
					m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"2");
					break;
				case 3:
					m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"9");
					break;
				default:
					return CARD_MANDATE_DATA_MISSING;
				}
			}
	 }
	return CARD_SUCCESS;
}
int ManualCardTransaction::StartCardTransaction()
{


//    generic::TextInputViewController l_PANInputView;
//
//    l_PANInputView.setTitle(tr(UI_STR_CARD_NUMBER_ENTRY_HEADER));
//    l_PANInputView.setHeader(tr(UI_STR_CARD_NUMBER_ENTRY_HEADER));
//    l_PANInputView.setInputType(presentation::INPUT_NUMBERS);
//    l_PANInputView.setInputMaxlength(19);
//    //l_PANInputView.setMessage(tr(UI_STR_CARD_NUMBER_ENTRY_HEADER));
//    //l_PANInputView.setInputDataType(generic::INPUT_NUMBERS);
//    l_PANInputView.execute();
//	if(l_PANInputView.getReturnType() == VC_EVT_RET_YES)
//	{
//		m_CardContainer->SetDataString(TAG_CARD_PAN,l_PANInputView.getData());
//
//	    generic::TextInputViewController l_EXPInputView;
//	    l_EXPInputView.setTitle(tr(UI_STR_CARD_EXPIRY_ENTRY_HEADER));
//	    l_EXPInputView.setHeader(tr(UI_STR_CARD_EXPIRY_ENTRY_HEADER));
//	    //l_EXPInputView.setMessage(tr(UI_STR_CARD_EXPIRY_ENTRY_HEADER));
//	    l_EXPInputView.setInputType(presentation::INPUT_NUMBERS);
//	    l_EXPInputView.setInputMaxlength(5);
//	    l_EXPInputView.setInputMinlength(5);
//	    l_EXPInputView.setInputFormat("NN/NN");
//	    l_EXPInputView.execute();
//	     if(l_EXPInputView.getReturnType() == VC_EVT_RET_YES)
//		{
//		    m_CardContainer->SetDataString(TAG_CARD_EXPIRY_DATE,l_EXPInputView.getData());
//			generic::TextInputViewController l_CVVInputView;
//			l_CVVInputView.setTitle(tr(UI_STR_CARD_CVV_ENTRY_HEADER));
//			l_CVVInputView.setHeader(tr(UI_STR_CARD_CVV_ENTRY_HEADER));
//			l_CVVInputView.setInputType(presentation::INPUT_NUMBERS);
//			l_CVVInputView.setInputMaxlength(3);
//		//	l_EXPInputView.setMessage(tr(UI_STR_CARD_CVV_ENTRY_HEADER));
//		//	l_EXPInputView.setInputDataType(generic::INPUT_NUMBERS);
//			l_CVVInputView.execute();
//			 if(l_CVVInputView.getReturnType() == VC_EVT_RET_YES)
//			 {
//				 int l_intCVV=0;
//
//				 if((!l_CVVInputView.getData().empty())&&(l_CVVInputView.getData().length()==3) )
//				 {
//					 sscanf(l_CVVInputView.getData().c_str(),"%3d",&l_intCVV);
//					 if(l_intCVV>0)
//					 {
//				       m_CardContainer->SetDataString(TAG_CARD_CVV,l_CVVInputView.getData());
//					 }
//				 }
//				 else
//					return CARD_MANDATE_DATA_MISSING;
//
//			 }
//			 else
//			 {
//				 //Get cancel reason
//				    //generic::FlatMenuVC l_selectCVVReason;
//    				 generic::ButtonsVC l_selectCVVReason(generic::SCROLL_LIST_STYLE);
//				    std::string txnName = "";
//				    m_CardContainer->GetDataString(TAG_TXN_TRN_NAME, txnName);
//
//				    l_selectCVVReason.setHeader(tr(UI_STR_ENTER_CVV_BYPASS_REASON));
//				    l_selectCVVReason.setTitle(txnName);
//				    //applSelectVC.setStyle(generic::PAGINATED_LIST_STYLE);
//				    l_selectCVVReason.setMessage(tr(UI_STR_ENTER_CVV_BYPASS_REASON));
//				    l_selectCVVReason.addButton(generic::Button("NOT PROVIDED",1));
//				    l_selectCVVReason.addButton(generic::Button("PRESENT BUT ILLEGIBLE",2));
//				    l_selectCVVReason.addButton(generic::Button("NO CVV2 VALUE IS PRESENT",3));
//
////				    l_selectCVVReason.addFlatMenuItem(std::string("NOT PROVIDED"),std::string("1"), common::TransactionType::UNDEFINED);
////				    l_selectCVVReason.addFlatMenuItem(std::string("PRESENT BUT ILLEGIBLE"),std::string("2"), common::TransactionType::UNDEFINED);
////				    l_selectCVVReason.addFlatMenuItem(std::string("NO CVV2 VALUE IS PRESENT"),std::string("3"), common::TransactionType::UNDEFINED);
//
//				    l_selectCVVReason.execute();
//					if (l_selectCVVReason.getReturnType() != VC_EVT_RET_VALUE)
//					{
//						ERROR_RETURN(CARD_MANDATE_DATA_MISSING);
//					}
//					else{
//						switch(/*std::atoi(l_selectCVVReason.getSelectedUIButton()->getItemCode().c_str())*/
//								l_selectCVVReason.getSelectedButton().Retcode){
//						case 1:
//							m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"0");
//							break;
//						case 2:
//							m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"2");
//							break;
//						case 3:
//							m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"9");
//							break;
//						default:
//							return CARD_MANDATE_DATA_MISSING;
//						}
//					}
//
////				 CVVMenuVC l_selectCVVReason;
////				l_selectCVVReason.execute();
////				if (l_selectCVVReason.getReturnType() != VC_EVT_RET_VALUE)
////				{
////					ERROR_RETURN(CARD_MANDATE_DATA_MISSING);
////				}
////				else{
////					switch(l_selectCVVReason.getSelectedUIButton()){
////					case 1:
////						m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"0");
////						break;
////					case 2:
////						m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"2");
////						break;
////					case 3:
////						m_CardContainer->SetDataString(TAG_CARD_CVV_BYPASS_REASON,"9");
////						break;
////					default:
////						return CARD_MANDATE_DATA_MISSING;
////					}
////				}
//
//			 }
//		 }
//	     else
//	 		return CARD_MANDATE_DATA_MISSING;
//	 }
//	else
//		return CARD_MANDATE_DATA_MISSING;
	if(GetPANFromUser()||GetEXPFromUser()/*||GetCVVFromUser()*/)
		return CARD_MANDATE_DATA_MISSING;
    m_CardContainer->SetDataInt(TAG_CARD_ENTRY_MODE, MANUAL);
    m_CardContainer->SetDataInt(TAG_CARD_MANUAL_ENTRY_TYPE,CUSTOMER);
    return CARD_SUCCESS;
}

int ManualCardTransaction::GetOnlinePin()
{

	return CARD_SUCCESS;
}

int ManualCardTransaction::ContinueCardTransaction()
{

    return CARD_SUCCESS;
}

int ManualCardTransaction::CompleteCardTransaction()
{
	//-- check if the host approved the transaction or completed offline
//--HSHM--190418 mag card should reflect the same host decision

	long txnInfo=0;
	 m_CardContainer->GetDataLong(TAG_TXN_INFO, txnInfo);

	if((txnInfo & TXN_INFO_HOST_APPROVED)||
			(txnInfo & TXN_INFO_COMPLETED_OFFLINE))
	{
        return CARD_SUCCESS;
	}
	else
	{
		return CARD_DECLINED;
	}
}

int ManualCardTransaction::ExcuteCardTransaction(int transactionId, unsigned char *inData, unsigned short inDataSize, unsigned char *outData, unsigned short & outDataSize)
{
    return CARD_SUCCESS;
}

int ManualCardTransaction::CheckCard()
{
    return CARD_SUCCESS;
}
}
