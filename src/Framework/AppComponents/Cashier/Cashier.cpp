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


#include "Flows/PurchaseCarrefourFlow.h"
#include "Framework/Core/Card/CardTags.h"
#include <iomanip>
#include <sstream>
#include "Framework/Core/Utilities/string_utils.h"
#include "Framework\Presentation\Controllers\SelectOptionsViewController.h"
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
				PurchaseFlow saleTxn;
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
				PurchaseFlow saleTxn(true, false); // offline, instapay not allowed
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



//Carrefour

common::CommandType CashierMngr::getCommandType(){
	return commandFlow.getCommnad().getCommandType();
}
void CashierMngr::init(){
	commandFlow.setData("");
	commandFlow.setLen(0);
	commandFlow.getCommnad().setData("");
	commandFlow.getCommnad().setCommandType(common::CommandType::SETUP_LINK);
}
int CashierMngr::Execute(std::string request)
{
	DBGF_TRACE("CarrefourLog CashierMngr::Execute");
	m_bCashierTxn = true;

	init();

	commandFlow.DisassembleFlow(request);
	commandFlow.display();


	switch(commandFlow.getCommnad().getCommandType()){
	case common::CommandType::SETUP_LINK:
		assembleSetupLinkResponse();
		break;
	case common::CommandType::STOP_EMV_TRX:
	case common::CommandType::CLEAR_AID_LIST:
	case common::CommandType::SUBMIT_AID:
	case common::CommandType::CLEAR_PUBLIC_KEYS:
	case common::CommandType::REVOKE_PUBLIC_KEYS:
	case common::CommandType::SUBMIT_PUBLIC_KEYS:
	case common::CommandType::SETTING_AMOUNT_DOL:
	case common::CommandType::SETTING_ONLINE_DOL:
	case common::CommandType::SETTING_RESPONSE_DOL:
	case common::CommandType::EXCHANGE_KEY:
	case common::CommandType::CONFIGURING_DISPLAY:
		assembleSuccessResponse();
		break;
	case common::CommandType::SELECT_CURRENCY:
		selectCurrency();
		break;
	case common::CommandType::START_EMV_TRX:
		startTrx();
		break;
	}

	m_bCashierTxn = false;
	return 0;
}

void CashierMngr::assembleSetupLinkResponse(){
	FlowCommand setupLinkCommandResponse;
	setupLinkCommandResponse.setLen(2);
	setupLinkCommandResponse.setController(commandFlow.getController());
	SerialComm* lSerCom = SerialComm::GetInstance();

	lSerCom->SendCarrefour(setupLinkCommandResponse.assembleFlow());
}

void CashierMngr::assembleSuccessResponse(){
	FlowCommand successResponse;
	successResponse.setLen(4);
	successResponse.setController(commandFlow.getController());
	successResponse.setData("9000");
	SerialComm* lSerCom = SerialComm::GetInstance();

	lSerCom->SendCarrefour(successResponse.assembleFlow());
}

void CashierMngr::startTrx(){
	RefPayApp::PurchaseCarrefourFlow saleTxn(false);
	common::TLV tlvAmount = getTLV("9F02");
	if(tlvAmount.len !=0){
		DBGF_TRACE("CarrefourLog tag: 9F02, tagValue: %s",tlvAmount.value.c_str());

		  unsigned long long amt = std::stoull(tlvAmount.value.c_str(), NULL, 10);
		DBGF_TRACE("CarrefourLog amount %ul ",amt);
		saleTxn.setBaseAmount(amt);
	}
	RefPayApp::FlowReturn iResult = saleTxn.execute();
	//if(iResult == FLOW_RET_OK)
//		resLen =  saleTxn.asmCahsierResponse(common::PURCHASE,buff,sizeof(buff));
}



common::TLV CashierMngr::getTLV(std::string tag){
	return commandFlow.getCommnad().getTLV(tag);
}

void CashierMngr::sendInsertCardResponse(transaction::GenericDataContainer *txnData){

	int cardEntryMode=0;
	txnData->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
	if (cardEntryMode == card::ICard::MSR) {
		sendSwipeCardResponse(txnData);
	}
	else{
		FlowCommand insertCardCommand;
		insertCardCommand.setLen(4);
		insertCardCommand.setController(commandFlow.getController());
		if (cardEntryMode == card::ICard::CONTACT){
			insertCardCommand.setData("C000");
		}else if (cardEntryMode == card::ICard::CTLS) {
			insertCardCommand.setData("D000");
		}
		SerialComm* lSerCom = SerialComm::GetInstance();
		lSerCom->SendCarrefour(insertCardCommand.assembleFlow());
	}
}

void CashierMngr::endErrorResponse(common::ErrorCodes errorCode){


	FlowCommand errorResponseCommand;
	errorResponseCommand.setLen(4);
	errorResponseCommand.setController(commandFlow.getController());

	std::stringstream ss;
	ss<<"E"<<std::setw(3) <<std::setfill('0')<<std::right <<errorCode ;
	errorResponseCommand.setData(ss.str());

	SerialComm* lSerCom = SerialComm::GetInstance();
	lSerCom->SendCarrefour(errorResponseCommand.assembleFlow());

}
void CashierMngr::sendSwipeCardResponse(transaction::GenericDataContainer *txnData){

	int track1Len = 0;
	int track2Len = 0;

	std::string track1Data ="";
	std::string track2Data ="";

	txnData->GetDataString(TAG_CARD_TRACK1_DATA, track1Data);
	txnData->GetDataString(TAG_CARD_TRACK2_DATA, track2Data);

	track1Len =  track1Data.size();
	track2Len =  track2Data.size();

	std::string tempTrack1Data ="";
	std::string tempTrack2Data ="";
	for(int i = 0;i <track1Data.size(); i++){
		tempTrack1Data+="0";
		if(track1Data[i] == '='){
			tempTrack1Data+="D";
		}else{
			tempTrack1Data+=track1Data[i];
		}
	}
	for(int i = 0;i <track2Data.size(); i++){
		tempTrack2Data+="0";
		if(track2Data[i] == '='){
			tempTrack2Data+="D";
		}else{
			tempTrack2Data+=track2Data[i];
		}
	}
	DBGF_TRACE("CarrefourLog track1:[%d][%s]",track1Len,track1Data.c_str());
	DBGF_TRACE("CarrefourLog track2:[%d][%s]",track2Len,track2Data.c_str());

	DBGF_TRACE("CarrefourLog track1:[%d][%s]",track1Len,tempTrack1Data.c_str());
	DBGF_TRACE("CarrefourLog track2:[%d][%s]",track2Len,tempTrack2Data.c_str());
	std::string message="02";//Status CODE
	message.append("01");//ISO TraCK NUMBER
	message.append("0000");//ISO TRACK STATUS



	message.append(utility::util::intToHexString(track1Len,2));//TRACK DATA LEN
	message.append(tempTrack1Data);// TRACK DATA

	message.append("02");//ISO TraCK NUMBER
	message.append("0000");//ISO TRACK STATUS



	message.append(utility::util::intToHexString(track2Len,2));//TRACK DATA LEN


	message.append(tempTrack2Data);// TRACK DATA
	message.append("9000");


	FlowCommand swipeCardCommand;
	swipeCardCommand.setLen((message.size()/2)+2);
	swipeCardCommand.setController(commandFlow.getController());
	swipeCardCommand.setData(message);
	SerialComm* lSerCom = SerialComm::GetInstance();
	lSerCom->SendCarrefour(swipeCardCommand.assembleFlow());

}
std::string CashierMngr::getTagValue(std::string tag,int tagSize,transaction::GenericDataContainer *txnData){
	DBGF_TRACE("CarrefourLog getTagValue tag: %s",tag.c_str());
	std::string tagValue="";
	char asciidata[100];
	memset(asciidata,0,sizeof(asciidata));
	if(tag == "5A"){
		if (txnData->GetDataBinary(TAG_CARD_5A_PAN, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
			std::stringstream stream;
			stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
			return stream.str();
		}
	}
	else if(tag == "5F24"){
		if (txnData->GetDataBinary(TAG_CARD_5F24_APPL_EXPIRY_DATE, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
				std::stringstream stream;
				stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
				return stream.str();
			}
	}
	else if(tag == "5F25"){
		if (txnData->GetDataBinary(TAG_CARD_5F25_APP_EFFECT_DATE, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
				std::stringstream stream;
				stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
				return stream.str();
			}
	}
	else if(tag == "5F34"){
		if (txnData->GetDataBinary(TAG_CARD_5F34_PAN_SEQ_NO, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('F')<<"F";
					return stream.str();
				}
	}
	else if(tag == "5F20"){
		if (txnData->GetDataBinary(TAG_CARD_5F20_CARD_HOLDER_NAME, tagValue) != transaction::TAG_NOTFOUND) {
			if(tagValue.size()<tagSize){
				std::stringstream stream;
				stream << std::hex << std::setw((tagSize*2))<< std::setfill(' ')<< std::left  <<tagValue;
				tagValue = stream.str();
			}
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill(' ')<<" ";

					utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)stream.str().c_str(),tagSize);
					return std::string(asciidata);
				}
	}
	else if(tag == "57")
	{
		txnData->GetDataString(TAG_CARD_TRACK2_DATA, tagValue);
		for(int i = 0;i <tagValue.size(); i++){
			if(tagValue[i] == '='){
				tagValue[i] = 'D';
				break;
			}
		}
		if(tagValue.size()%2 !=0)
			tagValue+="F";
		std::stringstream stream;
		stream << std::hex <<  std::setw(2) << std::setfill('0')<< tagValue.size()/2;

		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),tagValue.c_str());
		return (std::string(stream.str()).append(tagValue));
	}
	else if(tag == "9F12")
	{

		txnData->GetDataString(TAG_CARD_APPL_NAME, tagValue);


		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s len:%d tagSize:%d",tag.c_str(),tagValue.c_str() ,tagSize,tagValue.size());
		if(tagSize>tagValue.size()){
			std::stringstream stream;
			stream << std::hex <<  std::setw(tagSize) << std::setfill(' ')<< std::left << tagValue;
			tagValue = stream.str();
			DBGF_TRACE("CarrefourLog tag:inside");
		}

		utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagSize);
		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
		return std::string(asciidata);
	}
	else if(tag == "9F06")
	{
		std::string strAID="";
		txnData->GetDataString(TAG_CARD_84_DEDICATED_FILE_NAME, strAID);
		tagValue = utility::bytes_to_hex((const unsigned char *)strAID.c_str(), strAID.length());

		if(tagValue.size()%2 !=0)
			tagValue+="F";

		std::stringstream stream;
		stream << std::hex << std::setw(2) << std::setfill('0')<< tagValue.size()/2;

		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),tagValue.c_str());
		return (std::string(stream.str()).append(tagValue));
	}
	else if(tag == "9A"){
		if (txnData->GetDataBinary(TAG_CARD_9A_DATE, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
	}else if(tag == "9F21"){
		if (txnData->GetDataBinary(TAG_CARD_9F21_TIME, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}else if(tag == "9F35"){
		if (txnData->GetDataBinary(TAG_CARD_9F35_TERM_TYPE, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F1A"){
		if (txnData->GetDataBinary(TAG_CARD_9F1A_TERM_COUNTRY_CODE, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F34"){
		if (txnData->GetDataBinary(TAG_CARD_9F34_CVM_RES, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}

	else if(tag == "5F2A"){
		if (txnData->GetDataString(TAG_TXN_DCC_CURRENCY_CODE, tagValue) != transaction::TAG_NOTFOUND) {
			//utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),tagValue.c_str());
			return tagValue;
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F26"){
		if (txnData->GetDataBinary(TAG_CARD_9F26_CRYPTOGRAM, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "82")
	{
		std::string strValue;
		std::string strPrintVal;
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
		tagStat = txnData->GetDataString(TAG_CARD_82_AIP, strValue);
		if(tagStat == transaction::TAG_FOUND)
		{
		strPrintVal = utility::bytes_to_hex((const unsigned char *)strValue.c_str(), strValue.length());

		}else{
			std::stringstream stream;
			stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
			return stream.str();
		}
		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),strPrintVal.c_str());
		return strPrintVal;
	}
	else if(tag == "9F36"){
		if (txnData->GetDataBinary(TAG_CARD_9F36_ATC, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}else{
			std::stringstream stream;
			stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
			return stream.str();
		}
	}
	else if(tag == "9F37"){
		if (txnData->GetDataBinary(TAG_CARD_9F37_RANDOM_NUMBER, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
	}
	else if(tag == "95")
	{
		std::string strTVR;
		std::string strPrintVal;
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
		tagStat = txnData->GetDataString(TAG_CARD_95_TVR, strTVR);
		if(tagStat == transaction::TAG_FOUND){
		strPrintVal = utility::bytes_to_hex((const unsigned char *)strTVR.c_str(), strTVR.length());

		}else{
			std::stringstream stream;
			stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
			return stream.str();
		}
		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),strPrintVal.c_str());
		return strPrintVal;
	}
	else if(tag == "9C")
	{
		std::string strTrxTyp;
		std::string strPrintVal;
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
		tagStat = txnData->GetDataString(TAG_CARD_9C_TRANS_TYPE, strTrxTyp);
		if(tagStat == transaction::TAG_FOUND)
		{
		strPrintVal = utility::bytes_to_hex((const unsigned char *)strTrxTyp.c_str(), strTrxTyp.length());
		}else{
			std::stringstream stream;
			stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
			return stream.str();
		}
		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),strPrintVal.c_str());
		return strPrintVal;
	}
	else if(tag == "9F10"){
		if (txnData->GetDataBinary(TAG_CARD_9F10_ISS_APPL_DATA, tagValue) != transaction::TAG_NOTFOUND) {

//			std::string zData = utility::bytes_to_hex((const unsigned char *) tagValue.c_str(),
//					tagValue.length());
//			DBGF_TRACE("CarrefourLog tag ahmed 9F10 %d, %d, %s",tagValue.size(),tagValue.length(),zData.c_str());
//			if(tagValue.size()%2 !=0){
//				DBGF_TRACE("CarrefourLog tag ahmed 9F10");
//				tagValue+="F";
//			}
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());


			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s, tagSize :%d",tag.c_str(),asciidata,tagValue.size());
			std::stringstream stream;
			stream << std::hex <<  std::setw(2) << std::setfill('0')<< tagValue.size();

			return std::string(stream.str()).append(asciidata);
		}
		else{
					return "00";
			}
	}
	else if(tag == "9F27"){
		if (txnData->GetDataBinary(TAG_CARD_9F27_CID, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F08"){
		if (txnData->GetDataBinary(TAG_CARD_9F08_ICC_APPL_VER, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F0D"){
		if (txnData->GetDataBinary(TAG_CARD_9F0D_IAC_DEFAULT, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F0E"){
		if (txnData->GetDataBinary(TAG_CARD_9F0E_IAC_DENIAL, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F0F"){
		if (txnData->GetDataBinary(TAG_CARD_9F0F_IAC_ONLINE, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9B")
	{
		std::string strTSI;
		std::string strPrintVal;
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
		tagStat = txnData->GetDataString(TAG_CARD_9B_TSI, strTSI);
		if(tagStat == transaction::TAG_FOUND)
		{
		strPrintVal = utility::bytes_to_hex((const unsigned char *)strTSI.c_str(), strTSI.length());
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),strPrintVal.c_str());
		return strPrintVal;
	}

	else if(tag == "DF1E")
	{
		std::string pinBlock="";
		txnData->GetDataString(TAG_CARD_ONLINE_PIN_BLOCK, pinBlock);
		if(pinBlock.size()>0){
			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),pinBlock.c_str());
			return pinBlock;
		}else{
			std::stringstream stream;
			stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
			return stream.str();
		}


	}

	else if(tag == "9F41"){
		if (txnData->GetDataBinary(TAG_CARD_9F41_TRANS_COUNT, tagValue) != transaction::TAG_NOTFOUND) {
			utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
			return std::string(asciidata);
		}
		else{
					std::stringstream stream;
					stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
					return stream.str();
				}
	}
	else if(tag == "9F07")
	{

		if (txnData->GetDataBinary(TAG_CARD_9F07_AUC, tagValue) != transaction::TAG_NOTFOUND) {
			//5002FFC0
			std::string s = tagValue.substr(3,2);
				utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)s.c_str(),s.size());

				DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
				return std::string(asciidata);
			}
			else{
				std::stringstream stream;
				stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
				return stream.str();
			}
	}
	else if (tag == "50") {
		if (txnData->GetDataBinary(TAG_CARD_50, tagValue)
				!= transaction::TAG_NOTFOUND) {
			DBGF_TRACE("CarrefourLog [%s, %d, %s]", tag.c_str(),
					tagSize,tagValue.c_str());
			std::string s = tagValue.substr(2, tagSize);
			utility::hex2asc((unsigned char*) (asciidata),
					(unsigned char*) s.c_str(), s.size());

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s", tag.c_str(),
					asciidata);
			return std::string(asciidata);
		} else {
			std::ostringstream os;
			for(int i=0;i<tagSize;i++)
				os <<"20";

			DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s", tag.c_str(),
								asciidata);
			return os.str();
		}
	}
	else if(tag == "DF38")
	{
		 long txnInfo = 0L;
		unsigned char pinStatus=0;
		txnData->GetDataLong(TAG_TXN_INFO, txnInfo);

		txnData->GetDataChar(TAG_TXN_PIN_STATUS, pinStatus);
		if ((txnInfo & TXN_INFO_CVM_OFFLINE_PIN  )&&(pinStatus == common::PIN_PROMPTED_AND_ENTERED))
		{
			tagValue= "08";
		}
		else if((txnInfo & TXN_INFO_CVM_ONLINE_PIN)&&(pinStatus == common::PIN_PROMPTED_AND_ENTERED))
		{
			tagValue= "04";
		}else if(txnInfo & TXN_INFO_CVM_SIGNATURE){
			tagValue= "02";
		}else{
			tagValue= "00";
		}


		DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),tagValue.c_str());
		return std::string(tagValue);
	}
	else if(tag == "9F09") //--EMAD--191023--
		{
			if (txnData->GetDataBinary(TAG_CARD_9F09_VERSION_NUMBER, tagValue) != transaction::TAG_NOTFOUND) {
				utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

				DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
				return std::string(asciidata);
			}
			else{
						std::stringstream stream;
						stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
						DBGF_TRACE("CarrefourLog else tag: %s, tagValue: %s",tag.c_str(),stream.str().c_str());
						return stream.str();
					}
		}
		else if(tag == "9F03") //--EMAD--191023--
		{
			if (txnData->GetDataBinary(TAG_CARD_9F03_TXN_ADD_AMOUNT, tagValue) != transaction::TAG_NOTFOUND) {
				utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

				DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
				return std::string(asciidata);
			}
			else{
						std::stringstream stream;
						stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
						DBGF_TRACE("CarrefourLog else tag: %s, tagValue: %s",tag.c_str(),stream.str().c_str());
						return stream.str();
					}
		}
		else if(tag == "9F1E") //--EMAD--191023--
		{
			if (txnData->GetDataBinary(TAG_CARD_9F1E_IFD_NUMBER, tagValue) != transaction::TAG_NOTFOUND) {
				utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());

				DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s",tag.c_str(),asciidata);
				return std::string(asciidata);
			}
			else{
						std::stringstream stream;
						stream << std::hex << std::setw(tagSize*2) << std::setfill('0')<<"0";
						DBGF_TRACE("CarrefourLog else tag: %s, tagValue: %s",tag.c_str(),stream.str().c_str());
						return stream.str();
					}
		}
		else if (tag == "9F6E") //--EMAD--191023--
		{

			if (txnData->GetDataBinary(TAG_CARD_9F6E_THIRD_PARTY_DATA, tagValue) != transaction::TAG_NOTFOUND) {

				utility::hex2asc((unsigned char *)(asciidata),(unsigned char *)tagValue.c_str(),tagValue.size());


				DBGF_TRACE("CarrefourLog tag: %s, tagValue: %s, tagSize :%d",tag.c_str(),asciidata,tagValue.size());
				std::stringstream stream;
				stream << std::hex <<  std::setw(2) << std::setfill('0')<< tagValue.size();

				return std::string(stream.str()).append(asciidata);


			}
			else{
				DBGF_TRACE("CarrefourLog else tag: %s, tagValue: 00");
				return "00";
			}
			///////////////////
			}

}
void CashierMngr::sendDOLResponse(transaction::GenericDataContainer *txnData){
	DBGF_TRACE("CarrefourLog sendDOLResponse");
	std::vector<std::string> dolTags = commandFlow.getCommnad().getDOL();
	std::vector<std::string> dolTagLen ;
	char asciidata[100];
	std::string message="00";
	if(commandFlow.getCommnad().getCommandType() != common::CommandType::START_EMV_TRX)
			message="01";
	unsigned char tagHexValue[5];
	memset(tagHexValue,0,sizeof(tagHexValue));

	std::string tagName,tagLen,tagValue;

	for(std::string line :dolTags){
		tagName.clear();tagLen.clear();tagValue.clear();
		dolTagLen.clear();
		utility::util::split_str (line, ':', dolTagLen);
		utility::util::getResponseMessage(dolTagLen[0],tagHexValue);
		tagName.append(reinterpret_cast<char*>(tagHexValue));
		tagLen =dolTagLen[1];
		int iLen = utility::util::getHexLength(tagLen);


		message.append(getTagValue(dolTagLen[0],iLen,txnData));
	}
	message.append("9000");

	DBGF_TRACE("CarrefourLog setData:\t%s", message.c_str());

	FlowCommand amountDOLResponse;
	amountDOLResponse.setController(commandFlow.getController());
	amountDOLResponse.setLen((message.size()/2)+2);
	amountDOLResponse.setData(message);
	SerialComm* lSerCom = SerialComm::GetInstance();

	std::string response = amountDOLResponse.assembleFlow();
	DBGF_TRACE("CarrefourLog sendDOLResponse:\t%s", response.c_str());
	lSerCom->SendCarrefour(response);
}



std::vector<std::string> CashierMngr::formatDCC(std::string s) {
//    std::string out = "";
//    std::vector<std::string> outV;
//    size_t foundPress1 = s.find("PRESS 1 FOR");
//    size_t foundPress2 = s.find("PRESS 2 FOR");
//    size_t foundMARKUP = s.find("MARKUP%");
//
//    for (int i = 0; i < s.size();i++) {
//        if (foundPress1 != string::npos && foundPress1 == i) {
//            outV.push_back(out);
//            out = "";
//        }
//        if (foundPress2 != string::npos && foundPress2 == i) {
//            outV.push_back(out);
//            out = "";
//
//        }
//        if (foundMARKUP != string::npos && foundMARKUP == i) {
//            outV.push_back(out);
//            out = "";
//        }
//        //if (s[i] != ' ')
//            out += s[i];
//    }
//    outV.push_back(out);
//
//    if()

	  std::vector<std::string> outV;
		outV.push_back(s.substr(21 * 0, 21));
	    outV.push_back(s.substr(21 * 1, 21));
	    outV.push_back(s.substr(21 * 2, 21));
	    outV.push_back(s.substr(21 * 3, 21));
	    outV.push_back(s.substr(21 * 4, 21));
	    outV.push_back(s.substr(21 * 5, 21));
	    outV.push_back(s.substr(21 * 6, 21));
	    outV.push_back(s.substr(21 * 7, 21));
    return outV;
}

void CashierMngr::selectCurrency(){
	DBGF_TRACE("CarrefourLog selectCurrency");

	unsigned char in[1024];
	memset(in, 0, sizeof(in));
	int size = utility::util::getResponseMessage(commandFlow.getCommnad().getData(), in);

	std::string message = std::string ((char*)in+1);
	DBGF_TRACE("CarrefourLog dcc Message is %s",message.c_str());


	// for test only
//	memset(in, 0, sizeof(in));
//	size = utility::util::getResponseMessage("3C434F4E56455253494F4E20524154453A2020202020202020202020202020202020202020302E323134374D41524B5550252020202020202030342E323530302020202020202020202020202020202020202020205052455353203120464F522020202020202020202020202020202020202020202031302E3530204547505052455353203220464F522020202020202020202020202020202020202020202020322E323520414544", in);

//	message = std::string ((char*)in+1);
//	DBGF_TRACE("CarrefourLog dcc Message is %s",message.c_str());
	////////////////////

	std::vector<std::string> out = formatDCC(message);




	generic::SelectOptionsViewController vc;
	vc.setTitle("Select Currency");
	if(out.size()==8){
		vc.addKeyValue(out[0], out[1]);
		vc.addKeyValue(out[2].substr(0,8), out[2].substr(8));
		vc.addKeyValue(out[4], out[5]);
		vc.addKeyValue(out[6], out[7]);
	}
	vc.execute();
	int select =1;

	if(vc.getReturnType() == VC_EVT_RET_LOCAL){
		select= 2;
	}



	FlowCommand selectCurrencyResponse;
	selectCurrencyResponse.setLen(5);
	selectCurrencyResponse.setController(commandFlow.getController());
	if(select == 1)
		selectCurrencyResponse.setData("319000");
	else
		selectCurrencyResponse.setData("329000");
	SerialComm* lSerCom = SerialComm::GetInstance();

	lSerCom->SendCarrefour(selectCurrencyResponse.assembleFlow());


}

//////////////////////////////////////////////////////////
}//namespace


