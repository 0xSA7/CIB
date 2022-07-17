/*
 * Cashier.cpp
 *
 *  Created on: 4 Mar 2020
 *      Author: Eid
 */

//#include <string.h>
#include "Cashier.h"
#include <log/liblog.h>
#include "Framework/AppComponents/MessagePacker/controlchars.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework/Core/Shared/Amount.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework/Core/Utilities/util.h"
#include "Flows/PurchaseFlow.h"
#include "Flows/RefundFlow.h"
#include "Flows/PreAuthFlow.h"
#include "Flows/VoidFlow.h"
#include "Flows/SettlementFlow.h"
#include "Flows/LastTrxFlow.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Flows/DuplicateFlow.h"
#include "Flows/InstallmentFlow.h"

#include <unistd.h>
#include "Framework/Presentation/Controllers/PrinterViewController.h"
#include "Framework/Core/Shared/FileIO.h"

using namespace netutils;

using namespace  RefPayApp;

namespace cashier
{


CashierMngr* CashierMngr::obj;

CashierMngr::CashierMngr()
{
	m_bCashierTxn = false;

}

CashierMngr::~CashierMngr()
{

}

CashierMngr* CashierMngr::GetInstance()
{
	if (obj == NULL)
	{
		obj = new CashierMngr;
	}

	return obj;
}

bool CashierMngr::Validate(char* buff,int nRxSiz)
{
	if ((strlen(buff)<=4)||(memcmp(buff+nRxSiz-1,"\x06",1)==0) || (memcmp(buff+nRxSiz-1,"\x15",1)==0))
		{
			return false;
		}

	return true;
}

int CashierMngr::DsmRequest(char * a_buff, long a_bufSiz)
{
	DBGF_TRACE("Cashier Request [%s]", a_buff);
	char * pBgn;
	char * pEnd;
	char sTmp[30];
	short retval;

	memset(&m_cashierReqData,0,sizeof(m_cashierReqData));
	memset(mPOSText,0,sizeof(mPOSText));

	//	1.Request Type

	pBgn = a_buff + 1;
	pEnd = strchr( pBgn, ',' );
	if(NULL == pEnd)
	{
		LOGF_TRACE("Request Type is NULL");
		return -1;
	}

	strncpy(m_cashierReqData.sReqType, pBgn, pEnd - pBgn);
	m_cashierReqData.sReqType[pEnd - pBgn] = 0;

	  if (!strcmp(m_cashierReqData.sReqType,"09"))//Identification Request
	  {

		  pBgn = pEnd + 1;
		  pEnd = strchr( pBgn, ETX );
		  if(NULL == pEnd)
		  {
			  generic::AlertMessageViewController::displayError("Error","Error Identification Request");
			  LOGF_TRACE("Identification Request is NULL");
			  return -1;
		  }

		  strncpy(mPOSText, pBgn, pEnd - pBgn);
		  mPOSText[pEnd - pBgn] = 0;
		  return 1;
	  }
		if (!strcmp(m_cashierReqData.sReqType,"10")) //050613 add a new feature for cashier interface Data Request
	  {

			  std::string isEncryptEnabled = "";
			  AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncryptEnabled);

			  if(isEncryptEnabled == "1"){
				  pBgn = pEnd + 1;
				  pEnd = strchr( pBgn, ETX );
				  if(NULL == pEnd)
				  {
					  generic::AlertMessageViewController::displayError("Error","Error Invalid Reference Number");
					  LOGF_TRACE("InVoice Request is NULL");
					  return -1;
				  }

				  strncpy(m_cashierReqData.sReferenceNumber, pBgn, pEnd - pBgn);
				  m_cashierReqData.sReferenceNumber[pEnd - pBgn] = 0;


			  }
			  else{
				  pBgn = pEnd + 1;
				  pEnd = strchr( pBgn, ETX );
				  if(NULL == pEnd)
				  {
					  generic::AlertMessageViewController::displayError("Error","Error Invoice Request");
					  LOGF_TRACE("InVoice Request is NULL");
					  return -1;
				  }
				  strncpy(m_cashierReqData.sReceiptNo, pBgn, pEnd - pBgn);
				  m_cashierReqData.sReceiptNo[pEnd - pBgn] = 0;
			  }
		  return 1;
	  }
	  //	2. Amount

	  pBgn = pEnd + 1;
	  pEnd = strchr( pBgn, ',' );
	  if(NULL == pEnd)
	  {
		  LOGF_TRACE("Amount is NULL");
		  return -1;
	  }
	  strncpy(m_cashierReqData.sAmount, pBgn, pEnd - pBgn);
	  m_cashierReqData.sAmount[pEnd - pBgn] = 0;


	  //	3. Currency Code

	  pBgn = pEnd + 1;
	  pEnd = strchr( pBgn, ',' );
	  if(NULL == pEnd)
	  {
		  LOGF_TRACE("Currency Code is NULL");
		  return -1;
	  }


	  //	4. STAN (Receipt No)

	  pBgn = pEnd + 1;
	  pEnd = strchr( pBgn, ',' );
	  if(NULL == pEnd)
	  {
		  LOGF_TRACE("Receipt No is NULL");
		  return -1;
	  }

	  strncpy(m_cashierReqData.sReceiptNo, pBgn, pEnd - pBgn);
	  m_cashierReqData.sReceiptNo[pEnd - pBgn] = 0;

	  std::string isEncryptEnabled = "";
	  AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncryptEnabled);

	  if(isEncryptEnabled == "1"){
		  //	5. Authorization Code
		  pBgn = pEnd + 1;
		  pEnd = strchr( pBgn, ',' );
		  if(NULL == pEnd)
		  {
			  LOGF_TRACE("Authorization Code is NULL");
			  return -1;
		  }

		  strncpy(m_cashierReqData.sAuthCode, pBgn, pEnd - pBgn);
		  m_cashierReqData.sAuthCode[pEnd - pBgn] = 0;


		  //	6. ECR Reference Number
		  pBgn = pEnd + 1;
		  pEnd = strchr( pBgn, ETX );
		  if(NULL == pEnd)
		  {
			  return -1;
		  }
		  memset(m_cashierReqData.sReferenceNumber,0,sizeof(m_cashierReqData.sReferenceNumber));
		  strncpy(m_cashierReqData.sReferenceNumber, pBgn, pEnd - pBgn);
		  m_cashierReqData.sReferenceNumber[pEnd - pBgn] = 0;

	  }else{
		  //	5. Authorization Code
		  pBgn = pEnd + 1;
		  pEnd = strchr( pBgn, ETX );
		  if(NULL == pEnd)
		  {
			  return -1;
		  }
		  strncpy(m_cashierReqData.sAuthCode, pBgn, pEnd - pBgn);
		  m_cashierReqData.sAuthCode[pEnd - pBgn] = 0;
		  memset(m_cashierReqData.sReferenceNumber,0,sizeof(m_cashierReqData.sReferenceNumber));
	  }



	   pBgn = pEnd + 1;
	   int l=strlen(pBgn);
		if(l>0)
		{
			return -1;
		}

	return 1;

}//	DsmRequest

bool CashierMngr::ConfirmAmount()
{
	std::string isEncryptEnabled = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncryptEnabled);
	if(isEncryptEnabled == "1"){
		SerialComm* lSerCom = SerialComm::GetInstance();
		lSerCom->SendMessage("Confirm Cashier Transaction ?");
	}



	generic::AlertYesNoViewController vc;
	vc.setTitle("Amount");


	unsigned long long amount;
	string str(m_cashierReqData.sAmount);
	size_t found = str.find(".");
	if(found != string::npos)
		amount = (unsigned long long)atof(m_cashierReqData.sAmount)*100;
	else
		amount = (unsigned long long)atol(m_cashierReqData.sAmount);


	common::Amount txnAmount(amount);
	std::string CurrName;
	if( AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_NAME, CurrName) && CurrName!="NA")
	{
		txnAmount.SetCurrencySymbol(CurrName);
	}
	vc.setHeader(txnAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	vc.setMessage("Confirm Cashier Transaction ?");
	vc.setTimeout(60);



	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}
	return false;

}

int CashierMngr::Execute()
{
	SerialComm* lSerCom = SerialComm::GetInstance();
	int nReqType1 = atoi(m_cashierReqData.sReqType);
	//--EMAD--070722-- add some Request types to not show the ConfirmAmount
	if ((nReqType1 != 9)&&(nReqType1 != 10)&&(nReqType1 != 5)&&(nReqType1 != SETTLEMENT)&&(nReqType1 != DUPLICATE)
			&&(nReqType1 != PRINT_DETAILED) &&(nReqType1 != PRINT_SUMMARY)&&(nReqType1 != BATCH_HISTORY)&&(nReqType1 != 16)&&(nReqType1 != PRINT_LAST_TRX) )

	{
		if(false == ConfirmAmount())
		{
			lSerCom->SendErrorResponse();
			return -1;
		}

	}

	int nReqType = atoi(m_cashierReqData.sReqType);
	//int nDefaultTrxId = utility::util::CheckDefaultTxn();

	std::string defaultTrx="0";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX,defaultTrx);


	int nDefaultTrxId;
	if(defaultTrx =="1")
		nDefaultTrxId = common::INSTALLMENT;
	else
		nDefaultTrxId = common::PURCHASE;

	if(nDefaultTrxId < 0)
	{
		lSerCom->SendErrorResponse();
		return -1;
	}


	int iResult = -1;
	unsigned long long amount;
	string str(m_cashierReqData.sAmount);
	size_t found = str.find(".");
	if(found != string::npos)
		amount = (unsigned long long)atof(m_cashierReqData.sAmount)*100;
	else
		amount = (unsigned long long)atol(m_cashierReqData.sAmount);

	m_bCashierTxn = true;
	FlowReturn flowret = FLOW_RET_OK;
	char buff[300];
	memset(buff,0,sizeof(buff));
	int resLen = 0;
	std::string isEncryptEnabled = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncryptEnabled);
	switch(nReqType)
	{
	case 1:	//	Purchase  Request
		{
			if(nDefaultTrxId == common::PURCHASE)
			{
				PurchaseFlow saleTxn(false);
				saleTxn.setBaseAmount(amount);
				if(isEncryptEnabled=="1"){
					saleTxn.setECRRefNum(GetCashierData(CASHIER_DATA_REFERENCE_NUMBER));
				}
				iResult = saleTxn.execute();
				//if(iResult == FLOW_RET_OK)

				if(isEncryptEnabled == "1")
					resLen =  saleTxn.asmCahsierResponse_Americana(common::PURCHASE,buff,sizeof(buff));
				else
					resLen =  saleTxn.asmCahsierResponse(common::PURCHASE,buff,sizeof(buff));
			}
			else if (nDefaultTrxId == common::INSTALLMENT) //--EMAD--070722-- Add installment
			{

				InstallmentFlow installmentFlow;
				installmentFlow.setBaseAmount(amount);

				if (isEncryptEnabled == "1")
				installmentFlow.setECRRefNum(GetCashierData(CASHIER_DATA_REFERENCE_NUMBER));

				installmentFlow.execute();

				if (isEncryptEnabled == "1")
				resLen = installmentFlow.asmCahsierResponse_Americana(common::INSTALLMENT, buff, sizeof(buff));
				else
					resLen = installmentFlow.asmCahsierResponse(common::INSTALLMENT,buff, sizeof(buff));

			}
			else
			{
				m_bCashierTxn = false;
				return 0;
			}
			break;
		}
	case 3:	//	Refund Request
			{
				RefundFlow refundflow;
				refundflow.setBaseAmount(amount);
				if(isEncryptEnabled=="1"){
					refundflow.setECRRefNum(GetCashierData(CASHIER_DATA_REFERENCE_NUMBER));
				}
				iResult = refundflow.execute();
				//if(iResult == FLOW_RET_OK)
				if(isEncryptEnabled == "1")
					resLen =  refundflow.asmCahsierResponse_Americana(common::REFUND,buff,sizeof(buff));
				else
					resLen =  refundflow.asmCahsierResponse(common::REFUND,buff,sizeof(buff));
			}
			break;
	case 4:	//	PreAuth Request
			{
				PreAuthFlow preflow;
				if(isEncryptEnabled=="1"){
					preflow.setECRRefNum(GetCashierData(CASHIER_DATA_REFERENCE_NUMBER));
				}
				iResult = preflow.execute();

				//if(iResult == FLOW_RET_OK)
				if(isEncryptEnabled == "1")
					resLen =  preflow.asmCahsierResponse_Americana(common::PRE_AUTH,buff,sizeof(buff));
					else
					resLen =  preflow.asmCahsierResponse(common::PRE_AUTH,buff,sizeof(buff));
			}
			break;
	case 5:	//	Void Request
			{
				VoidFlow voidflow;
				/*if(isEncryptEnabled=="1"){
					voidflow.setECRRefNum(GetCashierData(CASHIER_DATA_REFERENCE_NUMBER));
				}*/
				iResult = voidflow.execute();

				//if(iResult == FLOW_RET_OK)
				if(isEncryptEnabled == "1")
					resLen =  voidflow.asmCahsierResponse_Americana(common::VOID,buff,sizeof(buff));
					else
					resLen =  voidflow.asmCahsierResponse(common::VOID,buff,sizeof(buff));
			}
			break;
	case 6:	//	Offline Request
		if(nDefaultTrxId == common::PURCHASE)
			{
				PurchaseFlow saleTxn(true);
				saleTxn.setBaseAmount(amount);
				if(isEncryptEnabled=="1"){
					saleTxn.setECRRefNum(GetCashierData(CASHIER_DATA_REFERENCE_NUMBER));
				}
				iResult = saleTxn.execute();
				//if(iResult == FLOW_RET_OK)
				if(isEncryptEnabled == "1")
					resLen =  saleTxn.asmCahsierResponse_Americana(common::PURCHASE,buff,sizeof(buff));

				else
					resLen =  saleTxn.asmCahsierResponse(common::PURCHASE,buff,sizeof(buff));
			}
			else
			{
				m_bCashierTxn = false;
				return 0;
			}
			break;
	case 8:	//	Batch Settlement Request
		{
			//SettlementFlow settflow;
			//iResult = settflow.execute_autoSettlement();
			SettlementFlow SettlFlow(0) ;
			iResult == SettlFlow.execute();
			/*if(iResult == FLOW_RET_OK){
				memset(buff,0,sizeof(buff));
				sprintf(buff,"%c%dOK,SUCCESS,%c",STX,0,ETX);
				resLen = strlen(buff);
			}*/

			return 0;

		}
		break;
	case 9:
		{
			memset(buff,0,sizeof(buff));
			sprintf(buff,"%c%dVERIFONE,CIB,%c",STX,0,ETX);
			lSerCom->SendOKResponse(buff,strlen(buff));
			//lSerCom->SendReqIDResponse();
		}
		break;


	case 10: //Get Trx Data
		{
			BaseFlow flow;

			if(isEncryptEnabled == "1")
				resLen = flow.asmCahsierResponse_Americana(common::GET_DATA,buff,sizeof(buff));
			else
				resLen = flow.asmCahsierResponse(common::GET_DATA,buff,sizeof(buff));

			if(resLen <= 0)
				iResult = FLOW_RET_FAIL;
			else
				iResult = FLOW_RET_OK;
		}
		break;
	case 12: //Dublicate
		{
			DuplicateFlow Flow;
			iResult = Flow.execute();
	//--EMAD--070722-- Check if its Encrypted or not to Assemble the resonse
			if(isEncryptEnabled == "1")
			resLen =  Flow.asmCahsierResponse_Americana(common::PRINT_DUPLICATE,buff,sizeof(buff));
			else
				resLen =  Flow.asmCahsierResponse(common::PRINT_DUPLICATE,buff,sizeof(buff));

			if (resLen <= 0)
			iResult = FLOW_RET_FAIL;
				else
			iResult = FLOW_RET_OK;

			/*if(iResult == FLOW_RET_OK){
				//memset(buff,0,sizeof(buff));
				//sprintf(buff,"%c%dSuccess,%c",STX,0,ETX);
				//resLen = strlen(buff);

				lSerCom->SendOKResponse();
				return 0 ;
			}*/
		}
		break;
		//--EMAD--070722-- Add these ReqTypes(Detailed,Summmary,Batch History,installment,print last TRX)
	case 13: // Detailed Report
	{
		IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
		iResult = acquirer->FetchReport(common::DETAILED_REPORT);
		return 0;

	}
		break;
	case 14: // Summary Report
	{
		IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
		iResult = acquirer->FetchReport(common::SUMMRY_REPORT);
		return 0;

	}
		break;
	case 15: // Batch History
	{
		std::string batchHistoryLoc = utility::util::getBatchHistoryLocation();
		if (access(
		/*"/mnt/flash/logs/share/BatchHistory.png"*/batchHistoryLoc.c_str(),
				F_OK) == -1) {
			DBGF_TRACE("Failed to copy Batch History");
			generic::AlertMessageViewController::displayError("Batch History",
					"No Batch History");
			lSerCom->SendErrorResponse();
		} else {
			//generic::scrollableImageController rv("/mnt/flash/logs/share/BatchHistory.png","BatchHistory");
			//rv.execute();

			PrinterViewController vc;
			vc.PrintPNGReceipt(
			/*"/mnt/flash/logs/share/BatchHistory.png"*/batchHistoryLoc.c_str(),
					"BatchHistory.html");
			memset(buff,0,sizeof(buff));
			lSerCom->SendOKResponse(buff,strlen(buff));

		}
	}
	break;
	case 16:	//	Installment  Request
		{
			if(nDefaultTrxId == common::PURCHASE)
			{
				InstallmentFlow installmentFlow ;
				installmentFlow.setBaseAmount(amount);
				if(isEncryptEnabled=="1"){
					installmentFlow.setECRRefNum(GetCashierData(CASHIER_DATA_REFERENCE_NUMBER));
				}
				installmentFlow.execute();
				//if(iResult == FLOW_RET_OK)

				if(isEncryptEnabled == "1")
					resLen =  installmentFlow.asmCahsierResponse_Americana(common::INSTALLMENT,buff,sizeof(buff));
				else
					resLen =  installmentFlow.asmCahsierResponse(common::INSTALLMENT,buff,sizeof(buff));
			}
			else
			{
				m_bCashierTxn = false;
				return 0;
			}
			break;
		}
	case 17: //Print Last Trx
			{
				LastTrxFlow Flow;
				iResult = Flow.execute();

				if(isEncryptEnabled == "1")
				resLen =  Flow.asmCahsierResponse_Americana(common::PRINT_LAST_TRX,buff,sizeof(buff));
				else
					resLen =  Flow.asmCahsierResponse(common::PRINT_LAST_TRX,buff,sizeof(buff));

				if (resLen <= 0)
				iResult = FLOW_RET_FAIL;
					else
				iResult = FLOW_RET_OK;

				/*if(iResult == FLOW_RET_OK){
					//memset(buff,0,sizeof(buff));
					//sprintf(buff,"%c%dSuccess,%c",STX,0,ETX);
					//resLen = strlen(buff);

					lSerCom->SendOKResponse();
					return 0 ;
				}*/
			}
			break;

	default:
		generic::AlertMessageViewController::displayError("Error","Unkw Req Typ");
		m_bCashierTxn = false;
		return 0;
	}

	if(nReqType != 9)
	{
		if(iResult == FLOW_RET_OK)
			lSerCom->SendOKResponse(buff,resLen);
		else if(strlen(buff)>0){
			lSerCom->SendOKResponse(buff,resLen);
		}else{
			lSerCom->SendErrorResponse();
		}

	}

	m_bCashierTxn = false;
	return 0;
}

std::string CashierMngr::GetCashierData(CasherDataIndex index)
{
	switch(index)
	{
	case CASHIER_DATA_REQ_TYPE:
		return std::string(m_cashierReqData.sReqType);
	case CASHIER_DATA_AMOUNT:
		return std::string(m_cashierReqData.sAmount);
	case CASHIER_DATA_RECEIPTNO:
		return std::string(m_cashierReqData.sReceiptNo);
	case CASHIER_DATA_AUTHCODE:
		return std::string(m_cashierReqData.sAuthCode);
	case CASHIER_DATA_PAN:
		return std::string(m_cashierReqData.sPan);
	case CASHIER_DATA_EXPIRY:
		return std::string(m_cashierReqData.sExpiaryDate);
	case CASHIER_DATA_REFERENCE_NUMBER:
		return std::string(m_cashierReqData.sReferenceNumber);
	}

	return "-1";
}

}//namespace


