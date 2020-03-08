/*
 * UPGDetails.cpp
 *
 *  Created on: Sep 19, 2019
 *      Author: Lenovo
 */

#include "UPGDetails.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include <log/liblog.h>
#include <html/prt.h>
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\bcd_utils.h"//--HSHM--071117--
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--

#include "Framework\AppComponents\Acquirer\IAcquirer.h"


#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

namespace RefPayApp {

UPGDetails::UPGDetails(): BaseFlow() {
	//	m_ptr_GenerateQR=NULL;
	    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_DETAILS);//--HSHM--071117--use container

	    config::IConfigProvider* mConfigProvider=AppComponents::getInstance()->getConfig();
	    std::string strConfigParam;
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
		{

			m_FlowContainer.SetDataString(TAG_MER_NAME, strConfigParam);
			// CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

		}
		strConfigParam.clear();
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
		{

			m_FlowContainer.SetDataString(TAG_MER_ADDRESS,strConfigParam); // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

		}

	    m_FlowContainer.SetDataString(TAG_TXN_RECEIPT_FOOTER, tr(UI_STR_RECEIPTFOOTER));

	    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_DETAILS));//--HSHM--071117--use container
	    params.name=tr(UI_STR_TRANSACTION_UPG_DETAILS);
}

UPGDetails::~UPGDetails() {
	// TODO Auto-generated destructor stub
}

FlowReturn UPGDetails::execute(){
	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;
	 transaction::GenericDataContainer AdviceTxnData;
		 int result=0;
		 int totalCount=-1;
			journal::IJournal* journal = AppComponents::getInstance()->getUPGJournal();
		//check if the transaction is already saved
		std::map<std::string, std::string> txnReference;
		txnReference[TAG_TXN_TRN_STATUS] = utility::inttostr(common::APPROVED);

		if (((result = journal->GetTxn(txnReference, AdviceTxnData, totalCount))
				!= SUCCESS)||(totalCount==0)) {
			//then update
			showError(tr(UI_STR_BATCH_EMPTY));
		}
		else{
//			int recremaining=totalCount;
//			if(recremaining>0){
//			PrintHeader(AdviceTxnData);
//			PrintTrxDetails(AdviceTxnData);
//			recremaining--;
//			while(recremaining>0){
//				AdviceTxnData.Reset();
//				if(SUCCESS != journal->GetTxn(txnReference, AdviceTxnData, totalCount,journal::Next_Record))
//					break;
//				PrintTrxDetails(AdviceTxnData);
//				recremaining--;
//			}
//
//			}
			PrintDetailedRprt();
		}
	return flowResult;
}
int UPGDetails::PrintHeader(transaction::GenericDataContainer& aDataContainer)
{

	std::map<std::string,std::string > lstringmap;
		std::string lData;

		lData.clear();
		lstringmap["logo_overflow"]      ="";
		lstringmap["mrch_name_overflow"]      ="height: 0px; overflow: hidden";
		lstringmap["merch_details_overflow"]   ="height: 0px; overflow: hidden";
		lstringmap["date_time_overflow"]   ="";
		lData.clear();
		aDataContainer.GetDataString(TAG_MER_NAME,lData);
		if(lData.length()>0)
		{
			lstringmap["mrch_name_overflow"]="";
			lstringmap["mrch_name"]=lData;
		}

		lData.clear();
		aDataContainer.GetDataString(TAG_UPG_TerminalId,lData);
		if(lData.length()>0)
		{
			lstringmap["qr_merch_details_overflow"]="";
			lstringmap["qr_term_id_val"]=lData;
			lData.clear();
			aDataContainer.GetDataString(TAG_UPG_MerchantId,lData);
			lstringmap["qr_merch_id_val"]=lData;
		}

		lData.clear();
		aDataContainer.GetDataString(TAG_ACQ_M_TID,lData);
		if(lData.length()>0)
		{
			lstringmap["merch_details_overflow"]="";
			lstringmap["term_id_val"]=lData;
			lData.clear();
			aDataContainer.GetDataString(TAG_ACQ_M_MID,lData);
			lstringmap["merch_id_val"]=lData;
		}

	   	time_t l_CurrTime = time(NULL);
	   	tm* l_LocTM = localtime(&l_CurrTime);
		char szTimeBuff[64];
		lData.clear();
		memset(szTimeBuff,0,sizeof(szTimeBuff));
		strftime(szTimeBuff, 64, "%H:%M:%S", l_LocTM);
		lData = szTimeBuff;

		lstringmap["time_val"]=lData;

		lData.clear();
		memset(szTimeBuff,0,sizeof(szTimeBuff));
		strftime(szTimeBuff, 64, "%d/%m/%Y", l_LocTM);
		lData = szTimeBuff;
		lstringmap["date_val"]=lData;

	//	if(vfiprt::PRT_OK !=vfiprt::prtHTML	(lstringmap,
	//	"<p>ref <?var ref_var?> </p>"))
		if(vfiprt::PRT_OK !=vfiprt::prtURL(lstringmap,"TXN_Header.html"))
			return -1;

		return SUCCESS;
}
int UPGDetails::PrintTrxDetails(transaction::GenericDataContainer& aDataContainer){

	std::map<std::string,std::string > lstringmap;
	std::string lData;

	lData.clear();
	aDataContainer.GetDataString(TAG_TXN_TRN_NAME,lData);
	lstringmap["trans_type"]=lData;

	lstringmap["payer_num_overflow"]      ="height: 0px; overflow: hidden";
	lstringmap["paid_through_overflow"]   ="height: 0px; overflow: hidden";
	lstringmap["trans_total1_overflow"]   ="height: 0px; overflow: hidden";
	lstringmap["system_refrence_overflow"]="height: 0px; overflow: hidden";
	lstringmap["refrence_overflow"]		  ="height: 0px; overflow: hidden";
	lstringmap["payername_overflow"]	  ="height: 0px; overflow: hidden";
	lData.clear();
	aDataContainer.GetDataString(TAG_UPG_Payer,lData);
	if(lData.length()>0)
	{
		lstringmap["payer_num_overflow"]="";
		lstringmap["payer_num_val"]=lData;
	}

	lData.clear();
	aDataContainer.GetDataString(TAG_UPG_PaidThrough,lData);
	if(lData.length()>0)
	{
		lstringmap["paid_through_overflow"]="";
		lstringmap["paid_through_val"]=lData;
	}
	lData.clear();
	aDataContainer.GetDataString(TAG_UPG_AmountTrxn,lData);
	if(lData.length()>0)
	{
		common::Amount totalAmt;
		totalAmt.SetValue(lData);
		lstringmap["trans_total1_overflow"]="";
		lstringmap["trans_total1"]="Amount: ";
		lstringmap["trans_total1_val"]=totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);


	}

	std::string lStr_dateTime;
	aDataContainer.GetDataString(TAG_UPG_DateTimeLocalTrxn, lStr_dateTime);

	if(lStr_dateTime.length()==12){
	int IData_year,IData_mon,IData_day,IData_hour,IData_min,IData_sec=0;
	std::sscanf(lStr_dateTime.c_str(),"%2d%2d%2d%2d%2d%2d",&IData_year,&IData_mon,&IData_day,&IData_hour,&IData_min,&IData_sec);


	tm ltm;
	ltm.tm_year=(IData_year+2000)-1900;
	ltm.tm_mon=IData_mon-1;
	ltm.tm_mday=IData_day;
	ltm.tm_hour=IData_hour;
	ltm.tm_min=IData_min;
	ltm.tm_sec=IData_sec;
	char szTimeBuff[64];
	lData.clear();
	memset(szTimeBuff,0,sizeof(szTimeBuff));
	strftime(szTimeBuff, 64, "%H:%M:%S", &ltm);
	lData = szTimeBuff;

	lstringmap["time_val"]=lData;

	lData.clear();
	memset(szTimeBuff,0,sizeof(szTimeBuff));
	strftime(szTimeBuff, 64, "%d/%m/%Y", &ltm);
	lData = szTimeBuff;
	lstringmap["date_val"]=lData;
	}

	lData.clear();
	aDataContainer.GetDataString(TAG_UPG_QR_TXN_SystemReference,lData);
	if(lData.length()>0){

		lstringmap["system_refrence_overflow"]="";
	lstringmap["system_refrence_val"]=lData;
	}

	lData.clear();
	aDataContainer.GetDataString(TAG_UPG_SystemReference,lData);
	if(lData.length()>0){

	lstringmap["refrence_overflow"]="";
	lstringmap["refnum_val"]=lData;
	}

	lData.clear();
	aDataContainer.GetDataString(TAG_UPG_PayerName,lData);
	if(lData.length()>0){

		lstringmap["payername_overflow"]="";
	lstringmap["payername_val"]=lData;
	}
//	if(vfiprt::PRT_OK !=vfiprt::prtHTML	(lstringmap,
//	"<p>ref <?var ref_var?> </p>"))
	if(vfiprt::PRT_OK !=vfiprt::prtURL(lstringmap,"UPG_TRX_Details.html"))
		return -1;

	return SUCCESS;
}

int UPGDetails::PrintDetailedRprt(){
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

	if(!acquirer)
		return -1;

	return	acquirer->FetchUPGReport(common::DETAILED_REPORT);

}
} /* namespace RefPayApp */
