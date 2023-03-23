/*
 * MPGSVoid.cpp
 *
 *  Created on: May 5, 2021
 *      Author: EMAD
 */

#include "MPGSVoid.h"
#include <log/liblog.h>

#include <log/liblog.h>
#include <html/prt.h>
#include <time.h>
#include <sstream>

#include "html/gui.h"
#include "html/jsobject.h"

#include "unistd.h"
#include "stdio.h"

#include <fstream>

#include "Framework/AppComponents/Acquirer/IAcquirer.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "Framework/AppComponents/Acquirer/ProtocolError.h"
#include "Framework/AppComponents/AppComponents.h"
#include "Framework/Core/Card/CardFactory.h"
#include "Framework/Core/Card/CardValidator.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework/Core/Utilities/string_utils.h"
#include "Framework\Presentation\Controllers\GridYesNoViewController.h"
#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"
	using namespace std;
	using namespace vfigui;


namespace vfiafc {
void setMPGSVoidField(transaction::GenericDataContainer& aSourceContainer,transaction::GenericDataContainer& aDistContainer,std::string aSourceField,std::string aDestField,int aType)
{
	std::string lStrData;
	int lIntData=0;
	long lLongData=0;
	bool lBoolData=false;
	unsigned char lCharData=0;
	tm lDateTimeData;


	common::Amount lAmountdata;
    switch(aType)
    {
        case journal::BaseJournal::Integer:

            DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::Integer",aSourceField.c_str(),aDestField.c_str());
            if(transaction::TAG_FOUND==aSourceContainer.GetDataInt(aSourceField,lIntData))
            	aDistContainer.SetDataInt(aDestField, lIntData);
            break;

        case journal::BaseJournal::Long:
        	DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::Long",aSourceField.c_str(),aDestField.c_str());
            if(transaction::TAG_FOUND==aSourceContainer.GetDataLong(aSourceField,lLongData))
            	aDistContainer.SetDataLong(aDestField, lLongData);
            break;

        case journal::BaseJournal::Bool:

        	DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::Bool",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataBool(aSourceField,lBoolData))
               aDistContainer.SetDataBool(aDestField,lBoolData);
            break;

        case journal::BaseJournal::Character:

        	DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::Character",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataChar(aSourceField,lCharData))
        		aDistContainer.SetDataChar(aDestField, lCharData);
            break;

        case journal::BaseJournal::Binary:

        	DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::Binary",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataBinary(aSourceField,lStrData))
        		aDistContainer.SetDataBinary(aDestField, lStrData.length(), lStrData.c_str());
            break;

        case journal::BaseJournal::Text:
        	DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::Text",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataString(aSourceField,lStrData))
        	   aDistContainer.SetDataString(aDestField,lStrData);
            break;

        case journal::BaseJournal::DateAndTime:
        {
        	DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::DateAndTime",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDateTime(aSourceField,lDateTimeData))
        	{

        		aDistContainer.SetDateTime(aDestField, lDateTimeData);
        	}
            //DBGF_TRACE("Year: %d, Month: %d, Day: %d, Hour: %d, Minute: %d, Second: %d", dateTime.tm_year, dateTime.tm_mon, dateTime.tm_mday, dateTime.tm_hour, dateTime.tm_min, dateTime.tm_sec);
        }
            break;

        case journal::BaseJournal::Amount:
        {
        	DBGF_TRACE("setVoidField  aSourceField:%s aDestField:%s journal::BaseJournal::Amount",aSourceField.c_str(),aDestField.c_str());
            // By default, for amount, exponent is 2 and symbol is "$"
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataAmount(aSourceField,lAmountdata))
        	{
        		DBGF_TRACE("setVoidField  lAmountdata:%ld",(long)lAmountdata);

        	    aDistContainer.SetDataAmount(aDestField, lAmountdata);
        	}
            break;
        }
    }
}
MPGSVoid::MPGSVoid(const TransactionParams& params) :
		Transaction(params) {
	m_bOnlineStarted = false;

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}
}
MPGSVoid::MPGSVoid(const TransactionParams& params,
		transaction::GenericDataContainer * dataContainer) :
		Transaction(params, dataContainer) {
	m_bOnlineStarted = false;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}
}
MPGSVoid::~MPGSVoid() {
	// TODO Auto-generated destructor stub

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		if (acquirer != NULL) {
			//--HSHM--190418--
			acquirer->CommitAcquirerConfig();
		}
}

bool MPGSVoid::execute(int& extendedError) {

	DBGF_TRACE("Void::execute");
	int result = -1;

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::MPGS_VOID);

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}

	DBGF_TRACE("Check journal");
	if (journal == NULL) {
		DBGF_TRACE("Journal is not setup");
		return false;
	}


	// Connect and process payment.
	// TODO: Handle errors properly


	/*DBGF_TRACE("Try to connect");

    int result = acquirer->ConnectAsyncWait(*m_pTxnDC,common::ActiveMediaModes::MPGS);

 if(result != common::commSuccess){
		//Conn TEST //generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");
		extendedError = -1;
		return (result == SUCCESS);//return HOST_COMM_CONNECT_ERROR;
	}*/
	/*int result = acquirer->ConnectAsync(*m_pTxnDC);

	result = acquirer->ConnectWait(*m_pTxnDC);
	DBGF_TRACE("ConnectWait %d", result);

	if (result == HOST_COMM_CONNECT_ERROR) {
		extendedError = -1;
		return false;
	}*/

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	journal->Update(*m_pTxnDC);


	DBGF_TRACE("Process payment");
	result = acquirer->ProcessMPGSPayment(*m_pTxnDC);


	UpdateTxnInfo();

	//journal->Update(*m_pTxnDC);//--HSHM--190418-- will be updated later after card decision

	extendedError = result;


/* if( acquirer->GetWorkingKeyState() == STATE_KEY_EXCHANGE_REQUIRED)//Eman 120319
		result =  acquirer->ProcessRKI(*m_pTxnDC);
	acquirer->Disconnect();*/

	///Print Data
	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
	std::string strTSI;
	std::string strPrintVal;

	tagStat = m_pTxnDC->GetDataString(TAG_CARD_9B_TSI, strTSI);
	if(tagStat == transaction::TAG_FOUND)
	{
		DBGF_TRACE("Printing TSI ");
		//strPrintVal = utility::bytes_to_hex((const unsigned char *)strTSI.c_str(), strTSI.length());
		utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());

	}

	std::string strTVR;
	tagStat = m_pTxnDC->GetDataString(TAG_CARD_95_TVR, strTVR);
	if(tagStat == transaction::TAG_FOUND)
	{
		DBGF_TRACE("Printing TVR ");
		//strPrintVal = utility::bytes_to_hex((const unsigned char *)strTVR.c_str(), strTVR.length());
		utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());
	}
	///

	return (result == 0);

}


int MPGSVoid::CheckWorkingKey()
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();


		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL) {
			DBGF_TRACE("Acquirer is not setup");
			return false;
		}



	if(STATE_KEY_EXCHANGE_REQUIRED != acquirer->GetWorkingKeyState())
		return SUCCESS;

	// Connect and process payment.
	// TODO: Handle errors properly

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	if (result == HOST_COMM_CONNECT_ERROR) {
	//	extendedError = -1;
		return HOST_COMM_CONNECT_ERROR;
	}
	/*int result = acquirer->ConnectAsync(*m_pTxnDC);

	result = acquirer->ConnectWait(*m_pTxnDC);
	DBGF_TRACE("ConnectWait %d", result);

	if (result == HOST_COMM_CONNECT_ERROR) {
		return HOST_COMM_CONNECT_ERROR;
	}*/

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);


	acquirer->Disconnect();

	return result;
}
int MPGSVoid::Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult)
{
	DBGF_TRACE("void::commit --------------------------start--------------------------");
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	DBGF_TRACE("Check journal");
	if (journal == NULL)
	{
		DBGF_TRACE("Journal is not setup");
		return false;
	}


	 long txnInfo = 0;

	if(aTransaction_result)
	{

		 //--HSHM--130518--
		m_ParentTxnDc.GetDataLong(TAG_TXN_INFO, txnInfo);

		txnInfo |=  TXN_INFO_VOIDED;
		m_ParentTxnDc.SetDataLong(TAG_TXN_INFO,txnInfo);

		DBGF_TRACE("updating the parent transaction to be voided--------------------------start--------------------------");
		journal->Update(m_ParentTxnDc);
		DBGF_TRACE("updating the parent transaction to be voided--------------------------end--------------------------");
	}

	else
	{
	//	 long txnInfo = 0;
		 m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);
		m_pTxnDC->SetDataLong(TAG_TXN_INFO, txnInfo);
		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
	}
	//--------------------------

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}


	//--HSHM--190418--
	acquirer->CommitAcquirerConfig();

	DBGF_TRACE("updating the void transaction --------------------------start--------------------------");

	journal->Update(*m_pTxnDC);

	DBGF_TRACE("updating the void transaction --------------------------end--------------------------");

	//-----------------------------------------------------------------------------------

//Do printing after batch update
	DBGF_TRACE("before receipt");
	//purchase.PrintMerchantCopy();
	//vfiapp::receiptViewController rv(Transaction::mParams,m_pTxnDC);
	//rv.execute();
	std::string txnName = "";
    m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, txnName);
	PrintMerchantCopy();
	PrintCustomerCopy();




	// Connect and process reversal.
	// TODO: Handle errors properly

	transaction::GenericDataContainer reversalTxnData(common::MPGS_REVERSAL);
	int result;
	DBGF_TRACE("In ProcessReversal");

	bool reversalAvailable = false;
	acquirer->FetchReversal(reversalTxnData, reversalAvailable);

	//--MPGS Process retrieve if reversalAvailable before sending reversal
	 txnInfo = 0;
	 m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);


	if(reversalAvailable&&!(txnInfo & TXN_INFO_CARD_DECLINED_Z3))
	{

		DBGF_TRACE("Try to connect");
		int result = acquirer->ConnectAsyncWait(*m_pTxnDC,common::ActiveMediaModes::MPGS);

		if (result == SUCCESS) {
			//process reversal
			transaction::GenericDataContainer dummyContainer;
			result = acquirer->ProcessReversal_RetrieveMPGS(dummyContainer,false);
			if(result==SUCCESS)
				reversalAvailable=false;
			acquirer->Disconnect();
			}
	}
	if(reversalAvailable)
	{

		DBGF_TRACE("Try to connect");
		int result = acquirer->ConnectAsyncWait(*m_pTxnDC,common::ActiveMediaModes::MPGS);


		if (result == SUCCESS) {
		//process reversal
		transaction::GenericDataContainer dummyContainer;
		result = acquirer->ProcessReversalMPGS(dummyContainer,false);

		acquirer->Disconnect();
		}
	}

	//--HSHM--190418-- HSHM--130518--
	long lTransInfo = 0;
	int txnStatus = common::DECLINED;
	if( (m_pTxnDC->GetDataLong(TAG_TXN_INFO, lTransInfo) == transaction::TAG_FOUND)&&
		(!(lTransInfo & TXN_INFO_REVERSAL))&&
		(aCardResult==false)&&
		(m_pTxnDC->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus)== transaction::TAG_FOUND)&&
		(txnStatus!=common::APPROVED))
	{
	 map<std::string,std::string> searchContext;
	 std::string txnID = "";
	 m_pTxnDC->GetDataString(TAG_TXN_ID, txnID);


	 searchContext[TAG_TXN_ID]=txnID;
	 journal->DeleteTxn(searchContext,*m_pTxnDC);
	}
	DBGF_TRACE("void::commit --------------------------end::result  %d--------------------------",result);
	return result;
}


int MPGSVoid::RerverseLastPurchaseTxn()
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return 1;
	}

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	if (result == HOST_COMM_CONNECT_ERROR) {
	//	extendedError = -1;
		return HOST_COMM_CONNECT_ERROR;
	}


	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);



	result = acquirer->ReverseLastTxn();

	acquirer->Disconnect();

	return result;

}
void MPGSVoid::initFields()
{
	MPGSVoidField m_VoidFields[]={
				{TAG_TXN_ID,TAG_TXN_PARENT_ID,journal::BaseJournal::Text},

				{TAG_TXN_DCC_EXCHANGE_RATE,TAG_TXN_DCC_EXCHANGE_RATE,journal::BaseJournal::Text},
				{TAG_TXN_DCC_CONV_FEES,TAG_TXN_DCC_CONV_FEES,journal::BaseJournal::Text},
				{TAG_TXN_DCC_CURR_SYMBOL,TAG_TXN_DCC_CURR_SYMBOL,journal::BaseJournal::Text},
				{TAG_TXN_IS_DCC,TAG_TXN_IS_DCC,journal::BaseJournal::Integer},
				{TAG_TXN_TOTAL_DCC_AMT,TAG_TXN_TOTAL_DCC_AMT,journal::BaseJournal::Amount},
				{TAG_TXN_BASE_DCC_AMT,TAG_TXN_BASE_DCC_AMT,journal::BaseJournal::Amount},
				{TAG_TXN_DCC_CURRENCY_CODE,TAG_TXN_DCC_CURRENCY_CODE,journal::BaseJournal::Text},
				{TAG_TXN_DCC_DECIMAL,TAG_TXN_DCC_DECIMAL,journal::BaseJournal::Text},

				//installment
				{TAG_TXN_INSTALLMENT_NAME,TAG_TXN_INSTALLMENT_NAME,journal::BaseJournal::Text},
				{TAG_TXN_INSTALLMENT_FEES,TAG_TXN_INSTALLMENT_FEES,journal::BaseJournal::Text},
				{TAG_TXN_INSTALLMENT_PERIOD,TAG_TXN_INSTALLMENT_PERIOD,journal::BaseJournal::Text},
				{TAG_TXN_INSTALLMENT_BENEFICIARY,TAG_TXN_INSTALLMENT_BENEFICIARY,journal::BaseJournal::Text},
				//
						//{TAG_TXN_ID, BaseJournal::Text},
						//{TAG_TXN_PARENT_ID, BaseJournal::Text},
						//{TAG_TXN_CHILD_ID, BaseJournal::Text},
				        {TAG_TXN_TRN_TYPE,TAG_TXN_PARENT_TXN_TYPE,journal::BaseJournal::Integer},
					    {TAG_TXN_ACCOUNT_TYPE,TAG_TXN_ACCOUNT_TYPE,journal::BaseJournal::Character},
					    {TAG_TXN_TIP_AMOUNT,TAG_TXN_TIP_AMOUNT,journal::BaseJournal::Amount},
						//{TAG_TXN_TRN_STATUS, BaseJournal::Integer},
					    {TAG_TXN_CASHBACK_AMT,TAG_TXN_CASHBACK_AMT,journal::BaseJournal::Amount},
					    {TAG_TXN_TOTAL_AMT,TAG_TXN_PARENT_TOTAL_AMT,journal::BaseJournal::Amount},
					    {TAG_TXN_TOTAL_AMT,TAG_TXN_TOTAL_AMT,journal::BaseJournal::Amount},
						 //m_VoidFields.insert({TAG_TXN_PARENT_TOTAL_AMT, BaseJournal::Amount);
						//{TAG_TXN_INFO, BaseJournal::Long},
						//{TAG_TXN_RECEIPT_INFO, BaseJournal::Long);//
						//{TAG_TXN_HOST_RESPONSE_CODE, BaseJournal::Text},
						//{TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, BaseJournal::Text},
						//{TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, BaseJournal::Text},
					    {TAG_TXN_DATE_TIME,TAG_ACQ_PARENT_TX_DATE_TIME,journal::BaseJournal::DateAndTime},
					    {TAG_TXN_TRN_NAME,TAG_TXN_TRN_NAME,journal::BaseJournal::Text},
						{TAG_TXN_BASE_AMT,TAG_TXN_BASE_AMT,journal:: BaseJournal::Amount},
						{TAG_TXN_SERVER_ID,TAG_TXN_SERVER_ID,journal::BaseJournal::Text},
						{TAG_TXN_USER_ID,TAG_TXN_USER_ID,journal:: BaseJournal::Integer},
						{TAG_TXN_MASK_FORMAT_MERCH_COPY,TAG_TXN_MASK_FORMAT_MERCH_COPY,journal::BaseJournal::Text},
						{TAG_TXN_MASK_FORMAT_CUST_COPY,TAG_TXN_MASK_FORMAT_CUST_COPY,journal::BaseJournal::Text},
						//{TAG_TXN_PARENT_TXN_TYPE, BaseJournal::Integer);
						//{TAG_TXN_RESULT, BaseJournal::Integer},
						//{TAG_TXN_ERROR_CODE, BaseJournal::Integer},

						{TAG_TXN_FIELD_12,TAG_TXN_FIELD_12, journal::BaseJournal::Text},
						{TAG_TXN_FIELD_13,TAG_TXN_FIELD_13, journal::BaseJournal::Text},

						{TAG_TXN_RECEIPT_HEADER,TAG_TXN_RECEIPT_HEADER, journal::BaseJournal::Text},
						{TAG_TXN_RECEIPT_FOOTER,TAG_TXN_RECEIPT_FOOTER, journal::BaseJournal::Text},
						{TAG_TXN_PIN_STATUS,TAG_TXN_PIN_STATUS,journal::BaseJournal::Character},
						{TAG_TXN_CURRENCY_NAME,TAG_TXN_CURRENCY_NAME,journal::BaseJournal::Text},
						//{TAG_TXN_TRN_STATE,BaseJournal::Integer},
						{TAG_TXN_MASK_EXPIRY_DATE,TAG_TXN_MASK_EXPIRY_DATE,journal::BaseJournal::Bool},
						//{TAG_TXN_HOST_DECISION,BaseJournal::Integer},
						// Acquirer related tags
						{TAG_ACQ_M_STAN,TAG_ACQ_M_PARENT_STAN,journal::BaseJournal::Long},//according to the documentation we should use the same STAN of the original transaction
						{TAG_ACQ_M_STAN,TAG_ACQ_M_STAN/*TAG_ACQ_M_INVOICE_NUM*/,journal::BaseJournal::Long},//according to the documentation we should use the same STAN of the original transaction
						{TAG_TXN_INFO,TAG_TXN_PARENT_TRX_INFO,journal::BaseJournal::Long}, //aelshal
						{TAG_ACQ_M_MID,TAG_ACQ_M_MID,journal::BaseJournal::Text},
						{TAG_ACQ_M_TID,TAG_ACQ_M_TID, journal::BaseJournal::Text},
						{TAG_ACQ_M_AIIC,TAG_ACQ_M_AIIC,journal::BaseJournal::Text},
						{TAG_ACQ_M_MSG_ID,TAG_ACQ_M_PARENT_MSG_ID,journal::BaseJournal::Integer},
						{TAG_ACQ_M_RRN,TAG_ACQ_M_RRN,journal::BaseJournal::Text},
						{TAG_ACQ_M_AUTH_CODE, TAG_ACQ_M_AUTH_CODE,journal::BaseJournal::Text},//aelshal
						{TAG_ACQ_M_BATCH_NUMBER,TAG_ACQ_M_BATCH_NUMBER,journal::BaseJournal::Long},

						{TAG_ACQ_HOST_BUSINESS_DAY,TAG_ACQ_HOST_BUSINESS_DAY, journal::BaseJournal::Text},
						//Merchant tags
						{TAG_MER_NAME,TAG_MER_NAME,journal::BaseJournal::Text},
						{TAG_MER_ADDRESS,TAG_MER_ADDRESS,journal::BaseJournal::Text},
						{TAG_MER_CITY,TAG_MER_CITY,journal::BaseJournal::Text},
						// Card related tags
						{TAG_CARD_PAN,TAG_CARD_PAN,journal::BaseJournal::Text},
						{TAG_CARD_LABEL,TAG_CARD_LABEL,journal::BaseJournal::Text},
						{TAG_CARD_MANUAL_ENTRY_TYPE,TAG_CARD_MANUAL_ENTRY_TYPE,journal::BaseJournal::Integer},
						{TAG_CARD_ISSUER_NAME,TAG_CARD_ISSUER_NAME,journal::BaseJournal::Text},
						{TAG_CARD_ISSUER_ID,TAG_CARD_ISSUER_ID,journal::BaseJournal::Integer},
						{TAG_CARD_ENTRY_MODE,TAG_CARD_ENTRY_MODE,journal::BaseJournal::Integer},
						{TAG_CARD_SERVICE_CODE,TAG_CARD_SERVICE_CODE,journal::BaseJournal::Binary},
						{TAG_CARD_CARDACCOUNT_TYPE,TAG_CARD_CARDACCOUNT_TYPE,journal::BaseJournal::Character},
						//{TAG_CARD_CARD_TYPE,TAG_CARD_CARD_TYPE,journal::BaseJournal::Integer},
						{TAG_CARD_EXPIRY_DATE,TAG_CARD_EXPIRY_DATE,journal::BaseJournal::Text},
						{TAG_CARD_CARDHOLDER_NAME,TAG_CARD_CARDHOLDER_NAME,journal::BaseJournal::Text},
						{TAG_CARD_5A_PAN,TAG_CARD_5A_PAN,journal::BaseJournal::Binary},
						{TAG_CARD_TRACK2_DATA,TAG_CARD_TRACK2_DATA,journal::BaseJournal::Text},
						{TAG_CARD_TRACK2_LENGTH,TAG_CARD_TRACK2_LENGTH,journal::BaseJournal::Integer},

						{TAG_CARD_9F27_CID,TAG_CARD_9F27_CID,journal::BaseJournal::Binary},
						{TAG_CARD_9F36_ATC,TAG_CARD_9F36_ATC,journal::BaseJournal::Binary},
						{TAG_CARD_9F26_CRYPTOGRAM,TAG_CARD_9F26_CRYPTOGRAM,journal::BaseJournal::Binary},
						{TAG_CARD_9F39_POS_ENTRY_MODE,TAG_CARD_9F39_POS_ENTRY_MODE,journal::BaseJournal::Binary},
						{TAG_CARD_9F41_TRANS_COUNT,TAG_CARD_9F41_TRANS_COUNT,journal::BaseJournal::Binary},
						{TAG_CARD_5F34_PAN_SEQ_NO,TAG_CARD_5F34_PAN_SEQ_NO,journal::BaseJournal::Binary},
						{TAG_CARD_9F10_ISS_APPL_DATA,TAG_CARD_9F10_ISS_APPL_DATA,journal::BaseJournal::Binary},
						{TAG_CARD_9F37_RANDOM_NUMBER,TAG_CARD_9F37_RANDOM_NUMBER,journal::BaseJournal::Binary},
						{TAG_CARD_95_TVR,TAG_CARD_95_TVR,journal::BaseJournal::Binary},
						{TAG_CARD_9A_DATE,TAG_CARD_9A_DATE,journal::BaseJournal::Binary},
						{TAG_CARD_9F21_TIME,TAG_CARD_9F21_TIME,journal::BaseJournal::Binary},
						{TAG_CARD_9C_TRANS_TYPE,TAG_CARD_9C_TRANS_TYPE,journal::BaseJournal::Binary},
						{TAG_CARD_5F2A_TRANS_CURRENCY,TAG_CARD_5F2A_TRANS_CURRENCY,journal::BaseJournal::Binary},
						{TAG_CARD_82_AIP,TAG_CARD_82_AIP,journal::BaseJournal::Binary},
						{TAG_CARD_9F1A_TERM_COUNTRY_CODE,TAG_CARD_9F1A_TERM_COUNTRY_CODE,journal::BaseJournal::Binary},
						{TAG_CARD_9F34_CVM_RES,TAG_CARD_9F34_CVM_RES,journal::BaseJournal::Binary},
						{TAG_CARD_9F33_TERM_CAPABILITY,TAG_CARD_9F33_TERM_CAPABILITY,journal::BaseJournal::Binary},
						{TAG_CARD_9F35_TERM_TYPE,TAG_CARD_9F35_TERM_TYPE,journal::BaseJournal::Binary},
						{TAG_CARD_9F1E_IFD_NUMBER,TAG_CARD_9F1E_IFD_NUMBER,journal::BaseJournal::Binary},
						{TAG_CARD_84_DEDICATED_FILE_NAME,TAG_CARD_84_DEDICATED_FILE_NAME,journal::BaseJournal::Binary},
						{TAG_CARD_9F09_VERSION_NUMBER,TAG_CARD_9F09_VERSION_NUMBER,journal::BaseJournal::Binary},
						{TAG_CARD_9F55_ISS_SCRIPT_RESULT,TAG_CARD_9F55_ISS_SCRIPT_RESULT,journal::BaseJournal::Binary},
						{TAG_CARD_9B_TSI,TAG_CARD_9B_TSI,journal::BaseJournal::Binary},
						{TAG_CARD_9F06_AID,TAG_CARD_9F06_AID,journal::BaseJournal::Binary},
						{TAG_CARD_DF29_ADD_TAGS,TAG_CARD_DF29_ADD_TAGS,journal::BaseJournal::Binary},
						{TAG_CARD_9F02_TXN_AMOUNT,TAG_CARD_9F02_TXN_AMOUNT,journal::BaseJournal::Binary},
						{TAG_CARD_9F03_TXN_ADD_AMOUNT,TAG_CARD_9F03_TXN_ADD_AMOUNT,journal::BaseJournal::Binary},
						{TAG_CARD_9F53_MER_CATECORY_CODE,TAG_CARD_9F53_MER_CATECORY_CODE,journal::BaseJournal::Binary},
						{TAG_CARD_APPL_NAME,TAG_CARD_APPL_NAME,journal::BaseJournal::Binary},
						{TAG_CARD_5F25_APP_EFFECT_DATE,TAG_CARD_5F25_APP_EFFECT_DATE,journal::BaseJournal::Binary},
						{TAG_CARD_5F28_ISS_COUNTRY_CODE,TAG_CARD_5F28_ISS_COUNTRY_CODE,journal::BaseJournal::Binary},
						{TAG_CARD_9F45_DATA_AUTH_CODE,TAG_CARD_9F45_DATA_AUTH_CODE,journal::BaseJournal::Binary},
						{TAG_CARD_9F4C_ICC_DYNAMIC_NO,TAG_CARD_9F4C_ICC_DYNAMIC_NO,journal::BaseJournal::Binary},
						{TAG_CARD_DF21_TAC_DENIAL,TAG_CARD_DF21_TAC_DENIAL,journal::BaseJournal::Binary},
						{TAG_CARD_DF22_TAC_ONLINE,TAG_CARD_DF22_TAC_ONLINE,journal::BaseJournal::Binary},
						{TAG_CARD_DF23_TAC_DEFAULT,TAG_CARD_DF23_TAC_DEFAULT,journal::BaseJournal::Binary},
						{TAG_CARD_9F0E_IAC_DENIAL,TAG_CARD_9F0E_IAC_DENIAL,journal::BaseJournal::Binary},
						{TAG_CARD_9F0F_IAC_ONLINE,TAG_CARD_9F0F_IAC_ONLINE,journal::BaseJournal::Binary},
						{TAG_CARD_9F0D_IAC_DEFAULT,TAG_CARD_9F0D_IAC_DEFAULT,journal::BaseJournal::Binary},
						{TAG_CARD_9F40_ADD_TERM_CAPAB,TAG_CARD_9F40_ADD_TERM_CAPAB,journal::BaseJournal::Binary},
						{TAG_CARD_9F16_MER_ID,TAG_CARD_9F16_MER_ID,journal::BaseJournal::Binary},
						{TAG_CARD_DF63_DISPLAY_TEXT,TAG_CARD_DF63_DISPLAY_TEXT,journal::BaseJournal::Binary},
						{TAG_CARD_5F20_CARD_HOLDER_NAME,TAG_CARD_5F20_CARD_HOLDER_NAME,journal::BaseJournal::Binary},
						{TAG_CARD_5F2D_LANG_PREFERENCE,TAG_CARD_5F2D_LANG_PREFERENCE,journal::BaseJournal::Binary},
						{TAG_CARD_9F08_ICC_APPL_VER,TAG_CARD_9F08_ICC_APPL_VER,journal::BaseJournal::Binary},
						{TAG_CARD_5F36_TXN_CURRENCY_EXPO,TAG_CARD_5F36_TXN_CURRENCY_EXPO,journal::BaseJournal::Binary},
						{TAG_CARD_8E_CVM_LIST,TAG_CARD_8E_CVM_LIST,journal::BaseJournal::Binary},
						{TAG_CARD_DF61_INFO_DATA,TAG_CARD_DF61_INFO_DATA,journal::BaseJournal::Binary},
						//{TAG_CARD_8A_RESP_CODE,TAG_CARD_8A_RESP_CODE,journal::BaseJournal::Binary},
						{TAG_CARD_SCHEME_ADD_TAG,TAG_CARD_SCHEME_ADD_TAG,journal::BaseJournal::Binary},
						{TAG_CARD_SCHEME_ADD_TLV,TAG_CARD_SCHEME_ADD_TLV,journal::BaseJournal::Binary},
						{TAG_CARD_5F24_APPL_EXPIRY_DATE,TAG_CARD_5F24_APPL_EXPIRY_DATE,journal::BaseJournal::Binary},
						{TAG_CARD_95_1ST_GEN_TVR,TAG_CARD_95_1ST_GEN_TVR,journal::BaseJournal::Binary},
						{TAG_CARD_95_2ND_GEN_TVR,TAG_CARD_95_2ND_GEN_TVR,journal::BaseJournal::Binary},
						{TAG_CARD_9B_1ST_GEN_TSI,TAG_CARD_9B_1ST_GEN_TSI,journal::BaseJournal::Binary},
						{TAG_CARD_9B_2ND_GEN_TSI,TAG_CARD_9B_2ND_GEN_TSI,journal::BaseJournal::Binary},
						{TAG_CARD_8F_CAPK_INDEX,TAG_CARD_8F_CAPK_INDEX,journal::BaseJournal::Binary},
						{TAG_TXN_MPGS_ENCRYPT_STATE,TAG_CARD_8F_CAPK_INDEX,journal::BaseJournal::Text},
						{TAG_ACQ_MPGS_TRXID,TAG_ACQ_MPGS_TRXID,journal::BaseJournal::Text},
						{TAG_ACQ_MPGS_OrderId,TAG_ACQ_MPGS_OrderId,journal::BaseJournal::Text},
						{TAG_ACQ_MPGS_RCPTNO,TAG_ACQ_MPGS_RCPTNO,journal::BaseJournal::Text},
						{TAG_ACQ_MPGS_BATCHNO,TAG_ACQ_MPGS_BATCHNO,journal::BaseJournal::Text}

		};
	for(int i=0;
			i<sizeof(m_VoidFields)/sizeof(m_VoidFields[0]);
			i++)
	{

		setMPGSVoidField(m_ParentTxnDc,*m_pTxnDC,m_VoidFields[i].aSourceTag,m_VoidFields[i].aDestTag,m_VoidFields[i].FieldType);
	}


}

bool MPGSVoid::PrepareVoidTxn()
{
    DBGF_TRACE("MPGS Void::execute");

    int result=-1;

	std::string strBuf;
	int intBuf=0;
	long longBuf=0;
	int parentTxnType = common::UNDEFINED;

    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	DBGF_TRACE("Check journal");
	if (journal == NULL)
	{
		DBGF_TRACE("Journal is not setup");
		return false;
	}

	//--fetch the parent transaction from journal

	// This transaction ID should be unique for every transaction, as journal is depend on this.
		m_pTxnDC->GetDataInt(TAG_ACQ_M_STAN,intBuf);//should separate the stan from receipt number

	if(SUCCESS!=(result=acquirer->FetchTxnToVoid(m_ParentTxnDc,intBuf)))
	{
		switch(result){
			case INVALID_RECEIPT_NUMBER:
				generic::AlertMessageViewController::displayError("Void", "Invalid Receipt Number");
				break;
			case TXN_CANNOT_BE_VOIDED:
				generic::AlertMessageViewController::displayError("Void", "Txn Cannot Be Voided");
				break;
			case TXN_ALREADY_VOIDED:
				generic::AlertMessageViewController::displayError("Void", "Txn already Voided");
				break;
			}
		return false;
	}

		initFields();

		/*int isDCC = 0;
		m_pTxnDC->GetDataInt(TAG_TXN_IS_DCC,isDCC);
		if(isDCC == 1){
			common::Amount dccAmount;
		}

		TAG_TXN_TOTAL_DCC_AMT*/

		m_pTxnDC->SetDataInt(TAG_TXN_IS_VOID,1);


//-set transaction name to be Void + transaction name
	strBuf.clear();

	m_ParentTxnDc.GetDataString(TAG_TXN_TRN_NAME,strBuf);//--HSHM--071117--use container

	m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_VOID) + " " + strBuf );
////---------------------------------------------
//
//	//-set parent MSG id
//	intBuf=0;
//	l_TxnDc.GetDataInt(TAG_ACQ_M_MSG_ID,intBuf);//--HSHM--071117--use container
//	m_pTxnDC->SetDataInt(TAG_ACQ_M_PARENT_MSG_ID,intBuf);
//	//-- set parent MSGID
//
//	longBuf=0;
//	l_TxnDc.GetDataLong(TAG_ACQ_M_STAN,longBuf);//--HSHM--071117--use container
//	m_pTxnDC->SetDataLong(TAG_ACQ_M_PARENT_STAN,longBuf);
//
//	//-- set AIIC
//	strBuf.clear();
//	l_TxnDc.GetDataString(TAG_ACQ_M_AIIC,strBuf);//--HSHM--071117--use container
//	m_pTxnDC->SetDataString(TAG_ACQ_M_PARENT_AIIC,strBuf);
//
//	//--set DateTime
//    struct tm dateAndTime = {0};
//    l_TxnDc.GetDateTime(TAG_ACQ_TX_DATE_TIME,dateAndTime);//--HSHM--071117--use container
//    m_pTxnDC->SetDateTime(TAG_ACQ_PARENT_TX_DATE_TIME,dateAndTime);


	return true;
}

bool MPGSVoid::GetTrx(int& extendedError) {
    DBGF_TRACE("Void::GetTrx");

    int result=-1;
    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::MPGS_VOID);

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL)
	{
	    DBGF_TRACE("Acquirer is not setup");
	    return false;
	}

	DBGF_TRACE("Check journal");
	if (journal == NULL)
	{
	    DBGF_TRACE("Journal is not setup");
        return false;
	}

	//--fetch the parent transaction from journal

	if(!PrepareVoidTxn())
		return false;



	//based on the entry mode we need to create the appropriate card type and validate it

	int Card_Entry_mode= card::ICard::CARD_TECH_UNDEFINED;
	m_pTxnDC->GetDataInt(TAG_CARD_ENTRY_MODE, Card_Entry_mode);

	 card::CardValidator lCardValidator;
    card::ICard *lCard = card::CardFactory::GetCard(Card_Entry_mode);
    if (lCard == NULL)
    {
    	m_pTxnDC->SetDataInt(TAG_CARD_RESULT, CARD_INTERNAL_ERROR);//--HSHM--071117--

    	return false;

    }
    lCard->SetCardContainer(m_pTxnDC);//--HSHM--071117-- use the same flow container



    card::CardValidationResult validationRes = lCardValidator.Validate(lCard);

    if (lCard != NULL)
      {
          delete lCard;
      }
      lCard = NULL;

    if (validationRes != card::CARD_VALIDATION_OK)
    {
        DBGF_ERROR("Card Validation failed. Clear card");
        m_pTxnDC->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);//--HSHM--071117-- added

        return false;
    }

    //Confirm
    //string currSymbol ="";
    //m_pTxnDC->GetDataString(TAG_TXN_CURRENCY_NAME, currSymbol);
	generic::GridYesNoViewController vc;
	vc.setTitle("Void");
	vc.setHeader("Are You Sure ?");

	common::Amount txnAmt;
	string authCode ="";
	string pan="";
	m_pTxnDC->GetDataString(TAG_ACQ_M_AUTH_CODE, authCode);
	m_pTxnDC->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
	m_pTxnDC->GetDataString(TAG_CARD_PAN,pan);
	pan.replace(6,6,"******");
	double amount =  atof(txnAmt.GetValue().c_str())/100.0;

	std::ostringstream str;
	str<<amount;

	vc.addKeyValue("Card No", pan);
	vc.addKeyValue("Auth No", authCode);
	vc.addKeyValue("Total", txnAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));

	vc.execute();

	if(vc.getReturnType() != VC_EVT_RET_YES)
	{
		return false;
	}

	return true;
}
} /* namespace vfiafc */
