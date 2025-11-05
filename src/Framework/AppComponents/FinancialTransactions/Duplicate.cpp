/*
 * Duplicate.cpp
 *
 *  Created on: Sep 22, 2018
 *      Author: Hisham Zaher
 */

#include "Duplicate.h"
#include <log/liblog.h>
#include <html/prt.h>
#include <time.h>
#include <sstream>
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

#include "Framework\Presentation\UI\Translation.h"

#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Card\CardFactory.h"
#include "Framework\Core\Card\CardValidator.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"


#include "html/gui.h"
#include "html/jsobject.h"

#include "unistd.h"
#include "stdio.h"

#include <fstream>
	using namespace std;
	using namespace vfigui;

namespace vfiafc {

void setDuplicateField(transaction::GenericDataContainer& aSourceContainer,transaction::GenericDataContainer& aDistContainer,std::string aSourceField,std::string aDestField,int aType)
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

            DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Integer",aSourceField.c_str(),aDestField.c_str());
            if(transaction::TAG_FOUND==aSourceContainer.GetDataInt(aSourceField,lIntData))
            	aDistContainer.SetDataInt(aDestField, lIntData);
            break;

        case journal::BaseJournal::Long:
        	DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Long",aSourceField.c_str(),aDestField.c_str());
            if(transaction::TAG_FOUND==aSourceContainer.GetDataLong(aSourceField,lLongData))
            	aDistContainer.SetDataLong(aDestField, lLongData);
            break;

        case journal::BaseJournal::Bool:

        	DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Bool",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataBool(aSourceField,lBoolData))
               aDistContainer.SetDataBool(aDestField,lBoolData);
            break;

        case journal::BaseJournal::Character:

        	DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Character",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataChar(aSourceField,lCharData))
        		aDistContainer.SetDataChar(aDestField, lCharData);
            break;

        case journal::BaseJournal::Binary:

        	DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Binary",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataBinary(aSourceField,lStrData))
        		aDistContainer.SetDataBinary(aDestField, lStrData.length(), lStrData.c_str());
            break;

        case journal::BaseJournal::Text:
        	DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Text",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataString(aSourceField,lStrData))
        	   aDistContainer.SetDataString(aDestField,lStrData);
            break;

        case journal::BaseJournal::DateAndTime:
        {
        	DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::DateAndTime",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDateTime(aSourceField,lDateTimeData))
        	{

        		aDistContainer.SetDateTime(aDestField, lDateTimeData);
        	}
            //DBGF_TRACE("Year: %d, Month: %d, Day: %d, Hour: %d, Minute: %d, Second: %d", dateTime.tm_year, dateTime.tm_mon, dateTime.tm_mday, dateTime.tm_hour, dateTime.tm_min, dateTime.tm_sec);
        }
            break;

        case journal::BaseJournal::Amount:
        {
        	DBGF_TRACE("setDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Amount",aSourceField.c_str(),aDestField.c_str());
            // By default, for amount, exponent is 2 and symbol is "$"
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataAmount(aSourceField,lAmountdata))
        	{
        		DBGF_TRACE("setDuplicateField  lAmountdata:%ld",(long)lAmountdata);

        	    aDistContainer.SetDataAmount(aDestField, lAmountdata);
        	}
            break;
        }
    }
}

Duplicate::Duplicate(const TransactionParams& params) : Transaction(params) {
}
Duplicate::Duplicate(const TransactionParams& params,
		transaction::GenericDataContainer * dataContainer) :
		Transaction(params, dataContainer) {
	m_bOnlineStarted = false;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}


}

Duplicate::~Duplicate() {
	// TODO Auto-generated destructor stub
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->CommitAcquirerConfig();
	}
}
void Duplicate::initFields()
{

	DuplicateField m_DuplicateFields[]={
						{TAG_TXN_ID,TAG_TXN_PARENT_ID,journal::BaseJournal::Text},
						//{TAG_TXN_ID, BaseJournal::Text},
						//{TAG_TXN_PARENT_ID, BaseJournal::Text},
						//{TAG_TXN_CHILD_ID, BaseJournal::Text},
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
						{TAG_TXN_INSTALLMENT_CANCEL_FEES,TAG_TXN_INSTALLMENT_CANCEL_FEES,journal::BaseJournal::Text},

						//

						{TAG_TXN_TRN_TYPE,TAG_TXN_PARENT_TXN_TYPE,journal::BaseJournal::Integer},
					    {TAG_TXN_ACCOUNT_TYPE,TAG_TXN_ACCOUNT_TYPE,journal::BaseJournal::Character},
					    {TAG_TXN_TIP_AMOUNT,TAG_TXN_TIP_AMOUNT,journal::BaseJournal::Amount},
						{TAG_TXN_DISCOUNT_AMT,TAG_TXN_DISCOUNT_AMT,journal::BaseJournal::Amount},
						{TAG_TXN_TRN_STATUS,TAG_TXN_TRN_STATUS, journal::BaseJournal::Integer},
					    {TAG_TXN_CASHBACK_AMT,TAG_TXN_CASHBACK_AMT,journal::BaseJournal::Amount},
					    {TAG_TXN_TOTAL_AMT,TAG_TXN_PARENT_TOTAL_AMT,journal::BaseJournal::Amount},
					    {TAG_TXN_TOTAL_AMT,TAG_TXN_TOTAL_AMT,journal::BaseJournal::Amount},
						 //m_VoidFields.insert({TAG_TXN_PARENT_TOTAL_AMT, journal::BaseJournal::Amount);
						{TAG_TXN_INFO,TAG_TXN_INFO, journal::BaseJournal::Long},
						//{TAG_TXN_RECEIPT_INFO,TAG_TXN_RECEIPT_INFO, journal::BaseJournal::Long);//
						{TAG_TXN_HOST_RESPONSE_CODE,TAG_TXN_HOST_RESPONSE_CODE, journal::BaseJournal::Text},
						{TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,journal::BaseJournal::Text},
						{TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,journal::BaseJournal::Text},
					    //{TAG_TXN_DATE_TIME,TAG_ACQ_PARENT_TX_DATE_TIME,journal::BaseJournal::DateAndTime},
					    {TAG_TXN_TRN_NAME,TAG_TXN_TRN_NAME,journal::BaseJournal::Text},
						{TAG_TXN_BASE_AMT,TAG_TXN_BASE_AMT,journal:: BaseJournal::Amount},
						{TAG_TXN_SERVER_ID,TAG_TXN_SERVER_ID,journal::BaseJournal::Text},
						{TAG_TXN_USER_ID,TAG_TXN_USER_ID,journal:: BaseJournal::Integer},
						{TAG_TXN_MASK_FORMAT_MERCH_COPY,TAG_TXN_MASK_FORMAT_MERCH_COPY,journal::BaseJournal::Text},
						{TAG_TXN_MASK_FORMAT_CUST_COPY,TAG_TXN_MASK_FORMAT_CUST_COPY,journal::BaseJournal::Text},
						//{TAG_TXN_PARENT_TXN_TYPE, journal::BaseJournal::Integer);
						{TAG_TXN_RESULT,TAG_TXN_RESULT, journal::BaseJournal::Integer},
						{TAG_TXN_ERROR_CODE,TAG_TXN_ERROR_CODE, journal::BaseJournal::Integer},
						{TAG_TXN_RECEIPT_HEADER,TAG_TXN_RECEIPT_HEADER, journal::BaseJournal::Text},
						{TAG_TXN_RECEIPT_FOOTER,TAG_TXN_RECEIPT_FOOTER, journal::BaseJournal::Text},
						{TAG_TXN_PIN_STATUS,TAG_TXN_PIN_STATUS,journal::BaseJournal::Character},
						{TAG_TXN_CURRENCY_NAME,TAG_TXN_CURRENCY_NAME,journal::BaseJournal::Text},
						{TAG_TXN_TRN_STATE,TAG_TXN_TRN_STATE,journal::BaseJournal::Integer},
						{TAG_TXN_MASK_EXPIRY_DATE,TAG_TXN_MASK_EXPIRY_DATE,journal::BaseJournal::Bool},
						{TAG_TXN_HOST_DECISION,TAG_TXN_HOST_DECISION,journal::BaseJournal::Integer},
						// Acquirer related tags
						{TAG_ACQ_M_STAN,TAG_ACQ_M_PARENT_STAN,journal::BaseJournal::Long},//according to the documentation we should use the same STAN of the original transaction
						{TAG_ACQ_M_STAN,TAG_ACQ_M_STAN,journal::BaseJournal::Long},//according to the documentation we should use the same STAN of the original transaction

						{TAG_ACQ_M_MID,TAG_ACQ_M_MID,journal::BaseJournal::Text},
						{TAG_ACQ_M_TID,TAG_ACQ_M_TID, journal::BaseJournal::Text},
						{TAG_ACQ_M_AIIC,TAG_ACQ_M_AIIC,journal::BaseJournal::Text},
						{TAG_ACQ_M_MSG_ID,TAG_ACQ_M_PARENT_MSG_ID,journal::BaseJournal::Integer},
						{TAG_ACQ_M_RRN,TAG_ACQ_M_RRN,journal::BaseJournal::Text},
						{TAG_ACQ_M_AUTH_CODE,TAG_ACQ_M_AUTH_CODE, journal::BaseJournal::Text},
						{TAG_ACQ_M_BATCH_NUMBER,TAG_ACQ_M_BATCH_NUMBER,journal::BaseJournal::Long},
						{TAG_ACQ_INFO,TAG_ACQ_INFO, journal::BaseJournal::Long},
						//{TAG_ACQ_M_PARENT_MSG_ID, journal::BaseJournal::Integer},
						//{TAG_ACQ_M_PARENT_STAN, journal::BaseJournal::Long},
						//{TAG_ACQ_M_PARENT_AIIC, journal::BaseJournal::Text},
						{TAG_ACQ_PARENT_TX_DATE_TIME,TAG_ACQ_PARENT_TX_DATE_TIME, journal::BaseJournal::DateAndTime},
						{TAG_ACQ_TX_DATE_TIME, TAG_ACQ_TX_DATE_TIME,journal::BaseJournal::DateAndTime},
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
						{TAG_CARD_8A_RESP_CODE,TAG_CARD_8A_RESP_CODE,journal::BaseJournal::Binary},
						{TAG_CARD_SCHEME_ADD_TAG,TAG_CARD_SCHEME_ADD_TAG,journal::BaseJournal::Binary},
						{TAG_CARD_SCHEME_ADD_TLV,TAG_CARD_SCHEME_ADD_TLV,journal::BaseJournal::Binary},
						{TAG_CARD_5F24_APPL_EXPIRY_DATE,TAG_CARD_5F24_APPL_EXPIRY_DATE,journal::BaseJournal::Binary},
						{TAG_CARD_95_1ST_GEN_TVR,TAG_CARD_95_1ST_GEN_TVR,journal::BaseJournal::Binary},
						{TAG_CARD_95_2ND_GEN_TVR,TAG_CARD_95_2ND_GEN_TVR,journal::BaseJournal::Binary},
						{TAG_CARD_9B_1ST_GEN_TSI,TAG_CARD_9B_1ST_GEN_TSI,journal::BaseJournal::Binary},
						{TAG_CARD_9B_2ND_GEN_TSI,TAG_CARD_9B_2ND_GEN_TSI,journal::BaseJournal::Binary},
						{TAG_CARD_8F_CAPK_INDEX,TAG_CARD_8F_CAPK_INDEX,journal::BaseJournal::Binary}

		};
	for(int i=0;
			i<sizeof(m_DuplicateFields)/sizeof(m_DuplicateFields[0]);
			i++)
	{

		setDuplicateField(m_ParentTxnDc,*m_pTxnDC,m_DuplicateFields[i].aSourceTag,m_DuplicateFields[i].aDestTag,m_DuplicateFields[i].FieldType);
	}


}

bool Duplicate::PrepareTxn()
{
    DBGF_TRACE("Duplicate::execute");

    int result=-1;

	std::string strBuf;
	int intBuf=0;
	long longBuf=0;
	int parentTxnType = common::UNDEFINED;

    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	//--fetch the parent transaction from journal

	// This transaction ID should be unique for every transaction, as journal is depend on this.
		m_pTxnDC->GetDataInt(TAG_ACQ_M_STAN,intBuf);//should separate the stan from receipt number

	if(SUCCESS!=(result=acquirer->FetchTxn(m_ParentTxnDc,intBuf)))
	{

		switch(result){
		case INVALID_RECEIPT_NUMBER:
			generic::AlertMessageViewController::displayError("Duplicate", "Invalid Receipt Number");
			break;
		}
		return false;
	}

	initFields();

	strBuf.clear();

	m_ParentTxnDc.GetDataString(TAG_TXN_TRN_NAME,strBuf);//--HSHM--071117--use container


	tm dateTime = {0};
	m_ParentTxnDc.GetDateTime(TAG_TXN_DATE_TIME, dateTime);

	m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME, strBuf/*+ tr(UI_STR_TRANSACTION_DUPLICATE)*/);

	m_pTxnDC->SetDateTime(TAG_TXN_DATE_TIME, dateTime);
////---------------------------------------------

	return true;
}
bool Duplicate::execute(int& extendedError) {
    DBGF_TRACE("Duplicate::execute");

    int result=-1;
    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::PRINT_DUPLICATE);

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

	if(!PrepareTxn())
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

	return true;

}
//TODO should be moved to transaction parent class
int Duplicate::Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult)
{
	DBGF_TRACE("Duplicate::commit --------------------------start--------------------------");
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();
	 long txnInfo = 0;

	//--------------------------

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}



		//-----------------------------------------------------------------------------------

//Do printing after batch update
	DBGF_TRACE("before receipt");
	//purchase.PrintMerchantCopy();
	//vfiapp::receiptViewController rv(Transaction::mParams,m_pTxnDC);
	//rv.execute();
	std::string txnName = "";
	m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, txnName);
	//m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, "DUBLICATE");
	PrintDuplicate();
	//	generic::scrollableImageController rv("/mnt/flash/logs/share/r.png",txnName);
		//rv.execute();
	//}
//	int result = acquirer->ConnectAsync(*m_pTxnDC);
//
	//acquirer->ProcessUploadPaymentReceipt(*m_pTxnDC);


/*	if(PrintCustomerCopy()){
		generic::scrollableImageController crv("/mnt/flash/logs/share/r.png",txnName);
		crv.execute();
	}*/

//
//
//	result = acquirer->ConnectWait(*m_pTxnDC);
//	DBGF_TRACE("ConnectWait %d", result);
//
//	if (result == HOST_COMM_CONNECT_ERROR) {
//
//		return HOST_COMM_CONNECT_ERROR;
//	}


	// Connect and process reversal.
	// TODO: Handle errors properly




	DBGF_TRACE("Duplicate::commit --------------------------end::result  %d--------------------------",SUCCESS);
	return SUCCESS;
}


} /* namespace vfiafc */
