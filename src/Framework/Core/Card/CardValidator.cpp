/*
 * CardUtility.cpp
 *
 *  Created on: Jul 16, 2014
 *      Author: Alex Paniutin
 */

//#include <svc_net.h>
#include <stdio.h>
#include <time.h>
#include <string>
//#include <map>
#include <log/liblog.h>

#include "CardValidator.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "CardTags.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
namespace card
{

CardValidator::CardValidator()
{
	m_ConfigManager=reinterpret_cast<config::ConfigManager*> (AppComponents::getInstance()->getConfig());
}

CardValidator::~CardValidator()
{
}

CardValidationResult CardValidator::Validate(card::ICard *card)
{
    CardValidationResult result = CARD_VALIDATION_OK;

    DBGF_TRACE("Getting config");
    config::IConfigProvider *config = AppComponents::getInstance()->getConfig();
    if (config == NULL)
    {
        DBGF_ERROR("Cannot get a config provider instance");
        return CARD_VALIDATION_INSUFFICIENT_INPUTS;
    }

    DBGF_TRACE("Checking Card");
    if (card == NULL)
    {
        DBGF_ERROR("Cannot get a card instance");
        return CARD_VALIDATION_INSUFFICIENT_INPUTS;
    }

    DBGF_TRACE("Getting Card data container");
    transaction::GenericDataContainer *cardContainer = card->GetCardContainer();
    if (cardContainer == NULL)
    {
        DBGF_ERROR("Cannot get a card's data container instance");
        return CARD_VALIDATION_INSUFFICIENT_INPUTS;
    }

    DBGF_TRACE("Validate CADR");

    unsigned int ValidationOptions=VALIDATE_LUHN|
								   VALIDATE_SERVICE_CODE|
								   VALIDATE_EXPIRY_DATE|
								   VALIDATE_CARD_TABLE|
								   VALIDATE_MANDATE_TRACK1|
								   VALIDATE_MANDATE_TRACK2;


    int lCardValidationOptions=0;
	if(transaction::TAG_FOUND==cardContainer->GetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions))
	{
		ValidationOptions=lCardValidationOptions|
				   VALIDATE_CARD_TABLE|
				   VALIDATE_MANDATE_TRACK1|
				   VALIDATE_MANDATE_TRACK2;
	}


    result=ValidateCard(cardContainer,ValidationOptions );
   if (result != /*CARD_SUCCESS*/CARD_VALIDATION_OK)
   {
	   DBGF_ERROR("Card validation failed");
	   return result;
   }
/*    DBGF_TRACE("Chekcing PAN");
    result = CheckPan(cardContainer, config);
    if (result != CARD_VALIDATION_OK)
    {
        DBGF_ERROR("Card validation failed on checking PAN");
        return result;
    }


    DBGF_TRACE("Checking Exp Date");
    std::string expDate;
    cardContainer->GetDataString(TAG_CARD_EXPIRY_DATE, expDate);
    result = ValidateExpiryDate(expDate);
    if (result != CARD_VALIDATION_OK)
    {
        DBGF_ERROR("Card validation failed on checking Exp Date");
        return result;
    }*/
    return result;
}
//
//CardValidationResult CardValidator::CheckPan(transaction::GenericDataContainer *cardContainer, config::IConfigProvider *config)
//{
//    // do a safe validation independant from Validate function
//    if (config == NULL)
//    {
//        DBGF_ERROR("Cannot get a config provider instance");
//        return CARD_VALIDATION_INSUFFICIENT_INPUTS;
//    }
//
//    if (cardContainer == NULL)
//    {
//        DBGF_ERROR("Cannot get a card's data container instance");
//        return CARD_VALIDATION_INSUFFICIENT_INPUTS;
//    }
//
//    CardValidationResult result = CARD_VALIDATION_OK;
//
//    DBGF_TRACE("Getting PAN from card");
//    std::string cardPan;
//    cardContainer->GetDataString(TAG_CARD_PAN, cardPan);
//
//    DBGF_TRACE("Getting lowest PAN from config");
//    std::string cardPanLowest = "0000000000000000";
//    config->get(config::CONFIG_CARD_PAN_RANGE_LOW, cardPanLowest);
//    DBGF_TRACE("Checking lowest PAN bound");
//    result = ComparePanLow(cardPan, cardPanLowest);
//    if (result != CARD_VALIDATION_OK)
//    {
//        DBGF_ERROR("PAN is lower than allowed");
//        return result;
//    }
//
//    DBGF_TRACE("Getting highest PAN from config");
//    std::string cardPanHighest = "9999999999999999";
//    config->get(config::CONFIG_CARD_PAN_RANGE_HIGH, cardPanHighest);
//    DBGF_TRACE("Checking highest PAN bound");
//    result = ComparePanHigh(cardPan, cardPanHighest);
//    if (result != CARD_VALIDATION_OK)
//    {
//        DBGF_ERROR("PAN is higher than allowed");
//        return result;
//    }
//
//    return result;
//}
void Free_Pattern_List(char **Patterns)
{
	int i=0;
	while(Patterns[i] != NULL)
	{
		free((char*)Patterns[i]);
		Patterns[i] = NULL;//--HSHM--030716-- //--HSHM--241216-- memleak
		i++;
	}
}
short CRD_MNGR_analyzePattern(char** accept ,char* pattern)
{

	char *tok = NULL;

	short i=0;
	char delim[] = {',','\0'};
	char *string;


	//Tests
	if (pattern == NULL)
		return -1;
	if (accept == NULL)
		return -1;

	tok = strtok(pattern,delim);

	while (tok && i < 64-1)
	{

		if ( (accept[i] = strdup(tok)) == NULL)
		{

			return -2;
		}

		tok = strtok(NULL,delim);
		i++;
	}//while

	/*if (memLoc)
	{
		strcpy(memLoc,accept[i-1]);
		free ((char *)accept [i-1]);
		accept [i-1] = NULL;
	}else*/
	//{
		accept [i] = NULL;
	//}
	return SUCCESS;


}//CRD_MNGR_analyzePattern

short CRD_MNGR_isInPatternList(char** PatternList,const char* PAN)
{
	char* tok = NULL;
	short i = 0;
	char delim[]={'-','\0'};
	short prefixlen;

	while (PatternList[i])
	{
		tok = strchr(PatternList[i],'-');

		if (tok != NULL) //Range Delim
		{
			long lRangeStart,lRangeEnd,lPrefix;

			char PANprefix[25+1];

			(*tok) = '\0';

			prefixlen = strlen(PatternList[i]);
			lRangeStart = atol(PatternList[i]);
			lRangeEnd = atol(tok+1);

			strncpy(PANprefix,PAN,prefixlen);
			PANprefix[prefixlen] = '\0';

			lPrefix = atol(PANprefix);

			if (lRangeStart <= 0 || lRangeEnd <=0 || lPrefix <= 0)
				return -1;

			if (lPrefix >= lRangeStart && lPrefix <= lRangeEnd )
				return 1;
			else
			{
				i++;
				continue;
			}
		}
		//PIN Delim
		prefixlen = strlen(PatternList[i]);

		if (strncmp(PatternList[i],PAN,prefixlen) == 0)
		{
			return 1;
		}
		i++;
	}
	return 0;
}//CRD_MNGR_isInPatternList
bool CardValidator::ComparePattern(const std::string & reference, const std::string & dbValue)
{

	char pattern[128+1]={'\0'};
	char* PatternList[10+1]={NULL};
	int retVal = -1;
	retVal = CRD_MNGR_analyzePattern(PatternList,(char* )dbValue.c_str()) ;

	if (retVal < SUCCESS)
	{
		Free_Pattern_List(PatternList);
		return false;
	}//if

	retVal = CRD_MNGR_isInPatternList(PatternList,reference.c_str());
	if (retVal < 0)
	{
		Free_Pattern_List(PatternList);
		return retVal;
	}

	if (1 == retVal )
	{
		/*check Pan length*/

		Free_Pattern_List(PatternList);
		return true;
	}
	else//--HSHM--241216--
	{

		Free_Pattern_List(PatternList);
	}

	return false;
}
	/*size_t min = reference.length() > dbValue.length() ? dbValue.length() : reference.length();
    int ret = reference.compare(0, min, dbValue);
    DBGF_TRACE("PAN [%s] DB Val [%s] [%d][%d]", reference.c_str(), dbValue.c_str(), min, ret);
    if(ret >= 0)
    {
        return true;//CARD_VALIDATION_OK;
    }

    return false;//CARD_VALIDATION_PAN_OUT_OF_RANGE;
*/


//--HSHM--050917-- used for compare
/*CardValidationResult*/ bool CardValidator::ComparePanLow(const std::string & reference, const std::string & dbValue)
{
    size_t min = reference.length() > dbValue.length() ? dbValue.length() : reference.length();
    int ret = reference.compare(0, min, dbValue);
    DBGF_TRACE("PAN [%s] DB Val [%s] [%d][%d]", reference.c_str(), dbValue.c_str(), min, ret);
    if(ret >= 0)
    {
        return true;//CARD_VALIDATION_OK;
    }

    return false;//CARD_VALIDATION_PAN_OUT_OF_RANGE;
}

//--HSHM--050917-- used for compare
/*CardValidationResult*/ bool CardValidator::ComparePanHigh(const std::string & reference, const std::string & dbValue)
{
    size_t min = reference.length() > dbValue.length() ? dbValue.length() : reference.length();
    int ret = reference.compare(0, min, dbValue);
    DBGF_TRACE("PAN [%s] DB Val [%s] Min[%d] [%d]", reference.c_str(), dbValue.c_str(), min, ret);
    if(ret <= 0)
    {
        return true;//CARD_VALIDATION_OK;
    }
    return false;//CARD_VALIDATION_PAN_OUT_OF_RANGE;
}

bool CardValidator::CompareAidPartial(const std::string & reference, const std::string & dbValue)
{
    size_t length = dbValue.length();
    int ret = reference.compare(0, length, dbValue);
    DBGF_TRACE("Aid [%s] DB Val [%s] [%d][%d]", reference.c_str(), dbValue.c_str(), length, ret);
    if(ret == 0)
    {
        return true;
    }
    return false;
}

bool CardValidator::ValidateLuhn(const std::string & acctNumber)
{
    int acctLen = 0, index = 0;
    unsigned char chkSum = 0, value = 0;

    acctLen = acctNumber.length();

    // perform a MOD-10 check
    for(index = ( acctLen - 2 ); index >= 0; index -= 2 )
    {
        value = ( acctNumber[index] - '0' ) * 2;
        if(value >= 10 )
            chkSum += (value % 10 ) + 1;
        else
            chkSum += value;

        if((index - 1 ) < 0 )
            break;
        else
            chkSum += ( acctNumber[index - 1] - '0' );
    }

    if(chkSum % 10)
        chkSum = ((chkSum / 10 ) + 1 ) * 10 - chkSum;
    else
        chkSum = 0;

    if((acctNumber[acctLen - 1] - '0' ) == chkSum)
        return true;

    return false;
}

int CardValidator::GetCentury(int year)
{
    return /*((year >= 50) && (year <= 99)) ? 1900 :*/ 2000;
}

void CardValidator::UpdateMaskPANDigit(transaction::GenericDataContainer &cardDataContainer)
{
    std::string merchMaskPANDigit, custMaskPANDigit;

    int cardEntryMode = 0;
    cardDataContainer.GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

    merchMaskPANDigit = custMaskPANDigit = "";

    switch(cardEntryMode)
    {
        case card::ICard::CONTACT:
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_MC, merchMaskPANDigit);
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_CC, custMaskPANDigit);
            break;

        case card::ICard::MANUAL:
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_MC, merchMaskPANDigit);
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_CC, custMaskPANDigit);
            break;

        case card::ICard::MSR:
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_MC, merchMaskPANDigit);
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_CC, custMaskPANDigit);
            break;

        case card::ICard::CTLS:
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_MC, merchMaskPANDigit);
            m_ConfigManager->get(config::CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_CC, custMaskPANDigit);
            break;
    }

    //Update data container
    cardDataContainer.SetDataString(TAG_TXN_MASK_FORMAT_MERCH_COPY, merchMaskPANDigit);
    cardDataContainer.SetDataString(TAG_TXN_MASK_FORMAT_CUST_COPY, custMaskPANDigit);

    // Update Expiry date masking into data container
    bool maskExpiryDate = false;
    m_ConfigManager->get(config::CONFIG_CARD_MASK_EXPIRY_DATE_ENABLED, maskExpiryDate);
    cardDataContainer.SetDataBool(TAG_TXN_MASK_EXPIRY_DATE, maskExpiryDate);
}

CardValidationResult CardValidator::ValidateExpiryDate(const std::string & cardExpiryDate)
{
    using namespace std;

    DBGF_TRACE("Getting local time");
    time_t t = time(0);
    struct tm *time = ::localtime(&t);
    if (!time)
    {
        DBGF_ERROR("Cannot retrieve local time");
    	return CARD_VALIDATION_INSUFFICIENT_INPUTS;
    }

    unsigned char temp = '\0';
    int cardYear = 0;
    int cardMonth = 0;
    //int centuryYear = 1900;

    DBGF_TRACE("Extracting Year");
    utility::bcd::ascii_to_hex(cardExpiryDate[0], temp);
    cardYear = temp * 10;
    utility::bcd::ascii_to_hex(cardExpiryDate[1], temp);
    cardYear += temp;

    DBGF_TRACE("Extracting Month");
    utility::bcd::ascii_to_hex(cardExpiryDate[2], temp);
    cardMonth = temp * 10;
    utility::bcd::ascii_to_hex(cardExpiryDate[3], temp);
    cardMonth += temp;

    if (cardMonth < 1 || cardMonth > 12)
    {
        DBGF_ERROR("Month %d is out of range", cardMonth);
        return CARD_VALIDATION_EXPDATE_INVALID;
    }

    DBGF_TRACE("Correcting century");
    cardYear += GetCentury(cardYear);

    DBGF_TRACE("Comparing expiration date with current");
    if ((((time->tm_year + 1900) * 100) + time->tm_mon) >= ( (cardYear * 100) + cardMonth))
    {
        DBGF_ERROR("Card is expired mm/yy %d/%d", cardMonth, cardYear);
        return CARD_VALIDATION_EXPDATE_EXPIRED;
    }

    return CARD_VALIDATION_OK;
}

CardValidationResult CardValidator::ValidateCardNumber(const std::string & pan, transaction::GenericDataContainer * cardDataContainer)
{
    std::string configId = config::CONFIG_CARD;
    std::map<std::string, std::string> searchContext;
    std::map<std::string, config::compare> pred;

    pred[config::CONFIG_CARD_CARD_DEF] = &CardValidator::ComparePattern;
    //pred[config::CONFIG_CARD_PAN_RANGE_HIGH] = &CardValidator::ComparePanHigh;

    searchContext[config::CONFIG_CARD_CARD_DEF] = pan;
    //searchContext[config::CONFIG_CARD_PAN_RANGE_HIGH] = pan;
    bool result = m_ConfigManager->loadConfig(configId, searchContext, pred);
    DBGF_TRACE("LoadConfig result %d", result);
    if (!result)
    {
        ERROR_RETURN(/*CARD_NOT_SUPPORTED*/CARD_VALIDATION_CARD_NOT_SUPPORTED);
    }

    // Check the issuer record based on Card entry
    int issuerId = -1;
    m_ConfigManager->get(config::CONFIG_CARD_ISSUER_NUMBER, issuerId);

    configId = config::CONFIG_ISSUER;
    searchContext.clear();
    searchContext[config::CONFIG_ISSUER_ID] = utility::inttostr(issuerId);
    result = m_ConfigManager->loadConfig(configId, searchContext);
    if (!result)
    {
        DBGF_TRACE("Issuer table entry is missing %d", issuerId);
        ERROR_RETURN(/*CARD_NOT_SUPPORTED*/CARD_VALIDATION_CARD_NOT_SUPPORTED);
    }

    // Check PAN Length
    int panLength = pan.length();
    int panMin = 0;
    int panMax = 0;

    m_ConfigManager->get(config::CONFIG_CARD_MAX_PAN_DIGIT, panMax);
    m_ConfigManager->get(config::CONFIG_CARD_MIN_PAN_DIGIT, panMin);

    if ((panLength < panMin) || (panLength > panMax))
    {
        DBGF_TRACE("Bad card length [%d][%d];[%d]", panMin, panMax, panLength);
        ERROR_RETURN(/*CARD_BAD_PAN_LENGTH*/CARD_VALIDATION_BAD_PAN_LENGTH);
    }
	/*DBGF_TRACE("Before SetCardType");
    SetCardType(cardDataContainer);
	DBGF_TRACE("SetCardType is done");*/



    return /*CARD_SUCCESS*/CARD_VALIDATION_OK;
}

int CardValidator::ValidateEmvData(transaction::GenericDataContainer * cardDataContainer)
{
//    std::string aidConfigId = config::CONFIG_EMV_AID_CONFIG;
//    std::string schemeConfigId;
//    std::string schemeRidKeyName;
//    std::string schemeEnableKeyName;
//    std::string schemeAddTagKeyName;
//    std::map<std::string, std::string> searchContext;
//    std::map<std::string, config::compare> pred;
//
//    std::string aid;
//    std::string aidHexStr;
//    std::string ridHexStr;
//
//    int cardEntryMode = 0;
//    cardDataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
//
//    if (cardEntryMode == card::ICard::CONTACT)
//    {
//        schemeConfigId = config::CONFIG_EMVCT_SCHEME_CONFIG;
//        schemeRidKeyName = config::CONFIG_EMVCT_SCHEME_CONFIG_RID;
//        schemeEnableKeyName = config::CONFIG_EMVCT_SCHEME_CONFIG_EMV_ENABLED;
//        schemeAddTagKeyName = config::CONFIG_EMVCT_SCHEME_CONFIG_ADDITIONAL_SCHEME_TAGS;
//    }
//    else if (cardEntryMode == card::ICard::CTLS)
//    {
//        schemeConfigId = config::CONFIG_EMVCTLS_SCHEME_CONFIG;
//        schemeRidKeyName = config::CONFIG_EMVCTLS_SCHEME_CONFIG_RID;
//        schemeEnableKeyName = config::CONFIG_EMVCTLS_SCHEME_CONFIG_CONTACTLESS_ENABLED;
//        schemeAddTagKeyName = config::CONFIG_EMVCTLS_SCHEME_CONFIG_ADDITIONAL_SCHEME_TAGS;
//    }
//    else
//    {
//        return CARD_SUCCESS;
//    }
//
//    bool isSchemeFound = false;
//    bool isAidFound = false;
//
//    if (cardDataContainer->GetDataString(TAG_CARD_9F06_AID, aid) == transaction::TAG_NOTFOUND)
//    {
//        DBGF_TRACE("AID not available in data container");
//        return CARD_AID_NOT_SUPPORTED; // Not doing ERROR_RETURN() bcz txn may continue with other technologies
//    }
//
//    aidHexStr = utility::bytes_to_hex((unsigned char *)aid.c_str(), aid.length());
//    ridHexStr = aidHexStr.substr(0, 10);
//    DBGF_TRACE("AID [%s] RID [%s]", aidHexStr.c_str(), ridHexStr.c_str());
//
//    searchContext[schemeRidKeyName] = ridHexStr;
//    bool result = m_ConfigManager->loadConfig(schemeConfigId, searchContext);
//    DBGF_TRACE("LoadConfig result %d", result);
//    if (!result)
//    {
//        return CARD_AID_NOT_SUPPORTED;
//    }
//
//    bool isEmvEnable = false;
//    m_ConfigManager->get(schemeEnableKeyName, isEmvEnable);
//    if (!isEmvEnable)
//    {
//        return CARD_AID_NOT_SUPPORTED;
//    }
//
//    searchContext.clear();
//    searchContext[config::CONFIG_EMV_AID_CONFIG_AID] = aidHexStr;
//    result = m_ConfigManager->loadConfig(aidConfigId, searchContext);
//    if (!result)
//    {
//        searchContext.clear();
//        searchContext[config::CONFIG_EMV_AID_CONFIG_PARTIAL_SELECTION] = "1";
//        searchContext[config::CONFIG_EMV_AID_CONFIG_AID] = aidHexStr;
//
//        pred.clear();
//        pred[config::CONFIG_EMV_AID_CONFIG_AID] = &CardValidator::CompareAidPartial;
//        result = m_ConfigManager->loadConfig(aidConfigId, searchContext, pred);
//        if (!result)
//        {
//            return CARD_AID_NOT_SUPPORTED;
//        }
//    }
//
//    // TAG_CARD_SCHEME_ADD_TAG
//    std::string schemeAddTag;
//    if(m_ConfigManager->get(schemeAddTagKeyName, schemeAddTag))
//    {
//        std::string schemeAddTagHex;
//        utility::bcd::ascii_to_hex_buffer(schemeAddTag, schemeAddTagHex);
//        cardDataContainer->SetDataBinary(TAG_CARD_SCHEME_ADD_TAG, schemeAddTagHex.length(), schemeAddTagHex.c_str());
//    }

    return CARD_SUCCESS;
}

CardValidationResult CardValidator::ValidateCard(transaction::GenericDataContainer * dataContainer, unsigned int & validationOption)
{
    /*int*/CardValidationResult ret = /*CARD_SUCCESS*/CARD_VALIDATION_OK;

    int cardEntryMode = 0;
    dataContainer->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

    std::string trackData;
    // check the track 2 data
    if ((cardEntryMode!=card::ICard::MANUAL)&&(dataContainer->GetDataString(TAG_CARD_TRACK2_DATA, trackData) != transaction::TAG_FOUND))
    {
        DBGF_TRACE("Track 2 data is missing");
        ERROR_RETURN(/*CARD_BAD_TRACK2*/CARD_VALIDATION_CARD_BAD_TRACK2);
    }

    // Get the card number
    std::string cardNumber;
    std::string expiryDate;
    dataContainer->GetDataString(TAG_CARD_PAN, cardNumber);
    dataContainer->GetDataString(TAG_CARD_EXPIRY_DATE, expiryDate);

    // Validate the card number with CDT and ISSUER tabele; validate MAX and MIN PAN
    if ((ret = ValidateCardNumber(cardNumber,dataContainer)) != /*CARD_SUCCESS*/CARD_VALIDATION_OK)
    {
        DBGF_TRACE("card number [%s] not supported from table configuration; ret [%d]", cardNumber.c_str(), ret);
        ERROR_RETURN(ret);
    }

    // Set card label
    std::string cardName = "";
    m_ConfigManager->get(config::CONFIG_CARD_CARD_NAME, cardName);
    dataContainer->SetDataString(TAG_CARD_LABEL, cardName);

    // Set issuer label
    std::string issuerLabel = "";
    m_ConfigManager->get(config::CONFIG_ISSUER_ISSUER_NAME, issuerLabel);
    dataContainer->SetDataString(TAG_CARD_ISSUER_NAME, issuerLabel);

    // Set issuer id
    int issuerId = -1;
    m_ConfigManager->get(config::CONFIG_CARD_ISSUER_NUMBER, issuerId);
    dataContainer->SetDataInt(TAG_CARD_ISSUER_ID, issuerId);

    // Set Merchant pan mask digits and customer pan mask digits
    UpdateMaskPANDigit(*dataContainer);


  /*  LuhnCheckService,
    		ServiceCodeCheckService,
    		ExpiryDateCheckService,
			if(allowedServices.size() >common::SaleService +1)
						service = allowedServices[common::SaleService];*/


    std::string cardServices ="";
    m_ConfigManager->get(config::CONFIG_CARD_GLOBAL_SERVICES, cardServices);

	if(cardEntryMode==card::ICard::MANUAL){
		if(cardServices.size() >common::KeyedService){
			if(cardServices[common::KeyedService] == '0'){
					DBGF_TRACE("card number [%s]; KEYED check failed", cardNumber.c_str());
					ERROR_RETURN(/*CARD_BAD_LUHN*/CARD_VALIDATION_LUHN_FAILED);

			}
			else if(cardServices[common::KeyedService] == '3' || cardServices[common::KeyedService] == '4'){

				std::string PWD ="";
				 m_ConfigManager->get(config::CONFIG_TERMINAL_MANUAL_PWD, PWD);
				std::string trxPassword = utility::util::getPassword();
				if(trxPassword != PWD){
					generic::AlertMessageViewController::displayError("Keyed","Invaid Password");
					DBGF_TRACE("card number [%s]; KEYED check failed", cardNumber.c_str());
					ERROR_RETURN(/*CARD_BAD_LUHN*/CARD_VALIDATION_LUHN_FAILED);
				}
			}
		 }
	}



	// Validate luhn
    if(cardServices.size() >common::LuhnCheckService){
		if(cardServices[common::LuhnCheckService] == '1'){

			//bool luhnCheck = true;
			//m_ConfigManager->get(config::CONFIG_CARD_LUHN_CHECK_ENABLED, luhnCheck);
			if (!ValidateLuhn(cardNumber))
			{
				DBGF_TRACE("card number [%s]; LUHN check failed", cardNumber.c_str());
				ERROR_RETURN(/*CARD_BAD_LUHN*/CARD_VALIDATION_LUHN_FAILED);
			}
		}
    }



    // Validate the expiry date
    if(cardServices.size() >common::ExpiryDateCheckService){
		if(cardServices[common::ExpiryDateCheckService] == '1'){
			//bool expiryCheck = true;
			//m_ConfigManager->get(config::CONFIG_CARD_EXPIRY_DATE_CHECK_ENABLED, expiryCheck);

			/*int validateDateResult*/ ret= ValidateExpiryDate(expiryDate);

			if (/*expiryCheck &&*/ /*validateDateResult*/ret != /*CARD_SUCCESS*/CARD_VALIDATION_OK)
			{
				DBGF_TRACE("Validate Exp Date [%s];", expiryDate.c_str());
				ERROR_RETURN(/*validateDateResult*/ret);
			}
		}
	}


    // check the service code
    if(cardServices.size() >common::ServiceCodeCheckService){
   		if(cardServices[common::ServiceCodeCheckService] == '1'){
			//bool serviceCodeCheck = true;
			//m_ConfigManager->get(config::CONFIG_CARD_SERVICE_CODE_CHECK_ENABLED, serviceCodeCheck);
			if ((cardEntryMode == card::ICard::MSR)  && (validationOption & VALIDATE_SERVICE_CODE))
			{
				std::string serviceCode;
				dataContainer->GetDataString(TAG_CARD_SERVICE_CODE, serviceCode);
				if ((serviceCode.at(0) & card::ICard::crInternationalInterchangeWithChip) ||
						(serviceCode.at(0) & card::ICard::crNationalInterchangeExceptBilateralWithChip))
				{
					DBGF_TRACE("Service Code Check failed [%d] [%d]", serviceCode[0], serviceCode[1]);
					return /*CARD_PROCESS_AS_CHIP*/CARD_VALIDATION_PROCESS_AS_CHIP;
				}
			}
   		}
   	}


    if ((cardEntryMode == card::ICard::CONTACT) || (cardEntryMode == card::ICard::CTLS))
    {
       int ValidateEmvDataRet = ValidateEmvData(dataContainer);
        if (ValidateEmvDataRet != CARD_SUCCESS)
        {
            DBGF_TRACE("ValidateEmv ret %u", ValidateEmvDataRet);
            return /*ret*/CARD_VALIDATION_CARD_NOT_SUPPORTED;
        }
    }

/*
	//aelshal Validate Transaction Support

	int txnType = common::UNDEFINED;
	dataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	std::string trxEnabled= "";
	switch(txnType){
	case common::PURCHASE:
		 m_ConfigManager->get(config::CONFIG_CARD_PURCHASE_TXN_ENABLED, trxEnabled);
		break;
	case common::REFUND:
		 m_ConfigManager->get(config::CONFIG_CARD_REFUND_ENABLED, trxEnabled);
		break;
	case common::PURCHASE_OFFLINE:
		 m_ConfigManager->get(config::CONFIG_CARD_OFFLINE_ENABLED, trxEnabled);
		break;
	case common::PRE_AUTH:
		 m_ConfigManager->get(config::CONFIG_CARD_PREAUTH_ENABLED, trxEnabled);
		break;
	case common::VOID:
		 m_ConfigManager->get(config::CONFIG_CARD_VOID_ENABLED, trxEnabled);
		break;
	case common::COMPLETION:
		 m_ConfigManager->get(config::CONFIG_CARD_COMPLETION_ENABLED, trxEnabled);
		break;
	case common::INSTALLMENT:
		 m_ConfigManager->get(config::CONFIG_CARD_INSTALLMENT_ENABLED, trxEnabled);
		break;
	}
	//
	if (trxEnabled == "0"){
		//generic::StatusVC::displayAlertStatus("Alert","Transaction not Supported",generic::CHECK_ICON);
		generic::AlertMessageViewController::displayError("Failed", "Transaction not Supported");
		DBGF_TRACE("Transaction not supported for this card");
		ERROR_RETURN(CARD_VALIDATION_TRANSACTION_NOT_SUPPORTED);
	}
*/
    return /*CARD_SUCCESS*/CARD_VALIDATION_OK;
}
void CardValidator::SetCardType(transaction::GenericDataContainer *cardDataContainer)
{
	/*bool savings, cheque, credit;
	int cardType = 0;
	savings = cheque = credit = false;

	m_ConfigManager->get(config::CONFIG_CARD_SAVINGS_ENABLED,savings);
	m_ConfigManager->get(config::CONFIG_CARD_CHEQUE_ENABLED,cheque);
	m_ConfigManager->get(config::CONFIG_CARD_CREDIT_ENABLED,credit);

	if((savings || cheque ) && credit )
		cardType = common::DUAL_CARD;
	else if(savings || cheque )
		cardType = common::DEBIT_CARD;
	else if(credit)
		cardType = common::CREDIT_CARD;
	else
		cardType = common::CHARGE_CARD;
	DBGF_TRACE("inside SetCardType");
	cardDataContainer->SetDataInt(TAG_CARD_CARD_TYPE,cardType);*/
	return ;
}

} /* namespace Card */

