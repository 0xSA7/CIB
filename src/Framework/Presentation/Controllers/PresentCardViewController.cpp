/*
 * File: PresentCardViewController.cpp
 * Creation Date: 04/10/2014
 * Author: Manoj Gupta
 *
 * Description: This VC is for handling the present card entry transactions on the 
 *              terminal.
 */
//To be removed
#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include <log/liblog.h>
#include <html/gui.h>
#include <tec/tec.h>
#include <msr/msr.h>

#include <time.h>
#include <iomanip>
#include <sstream>
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework\Presentation\UI\Translation.h"
// added
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Utilities\string_utils.h"

#include "PresentCardViewController.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Core\Card\CardFactory.h"
#include "Framework\Presentation\Views\PresentCardView.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "BViewController.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\AppComponents\AppComponents.h"
#include "AmountEntryViewController.h"
#include "Framework\Core\Card\CardValidator.h"
#include <typeinfo>

#include "StatusVC.h"

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"

#include "Framework/AppComponents/Acquirer/IPN_Tags.h"

#include  <sysinfo/sysbeep.h>

using namespace presentCardVC;
using namespace generic;

//PresentCardViewController::PresentCardViewController(transaction::GenericDataContainer * dataContainer) :
//        BViewController(view_controller::vcIDPresentCard)
//        , card::PresentCardMonitor()
//        //, card::CardValidator(AppComponents::getInstance()->getConfig())
//{
//    eventMask = EVENT_KBD | EVENT_USER;
//    m_Card = 0;
//
//    m_FallbackOptions = 0;
//    m_EnabledTechnologies = 0;
//    m_TimeOut = 0;
//    m_ValidationOptions = 0;
//    m_CardResult = CARD_INTERNAL_ERROR;
//    m_MonitorTechnologies = 0;
//
//    m_ChipMaxRetry = 3;
//    m_ChipRetryCount = 0;
//    m_RetryChip = false;
//    m_Fallback = false;
//    m_DataContainer = dataContainer;
//    init();
//}

PresentCardViewController::PresentCardViewController(vfiafc::TransactionParams &params,transaction::GenericDataContainer * dataContainer):
        BViewController(view_controller::vcIDPresentCard), card::PresentCardMonitor()
{
    this->params = params;
//	mConfigProvider = AppComponents::getInstance()->getConfig();
    eventMask = EVENT_KBD | EVENT_USER | EVENT_CTLS;
    m_Card = NULL;
	m_cancelled = false;

    m_FallbackOptions = SCHEME_FALLBACK|TECHNICAL_FALLBACK;
    m_EnabledTechnologies = 0;
    m_TimeOut = 0;
    m_ValidationOptions = 0;
    m_CardResult = CARD_INTERNAL_ERROR;
    m_MonitorTechnologies = 0;

    m_ChipMaxRetry = 3;
    m_ChipRetryCount = 0;
    m_RetryChip = false;
    m_Fallback = false;
    m_DataContainer = dataContainer;//--HSHM--071117--
    init();

    cardValidator = new card::CardValidator();
}
PresentCardViewController::PresentCardViewController(vfiafc::TransactionParams &params):
        BViewController(view_controller::vcIDPresentCard), card::PresentCardMonitor()
{
    this->params = params;
//	mConfigProvider = AppComponents::getInstance()->getConfig();
    eventMask = EVENT_KBD | EVENT_USER | EVENT_CTLS;
    m_Card = NULL;
	m_cancelled = false;

    m_FallbackOptions = 1;
    m_EnabledTechnologies = 0;
    m_TimeOut = 0;
    m_ValidationOptions = 0;
    m_CardResult = CARD_INTERNAL_ERROR;
    m_MonitorTechnologies = 0;

    m_ChipMaxRetry = 3;
    m_ChipRetryCount = 0;
    m_RetryChip = false;
    m_Fallback = false;
    m_DataContainer = new transaction::GenericDataContainer();;//--HSHM--071117--
    init();

    cardValidator = new card::CardValidator();
}

//card::ICard * PresentCardViewController::getCard()
//{
//    return m_Card;
//}

void PresentCardViewController::init()
{
   int txnType=0;
	m_DataContainer->GetDataInt(TAG_TXN_TRN_TYPE, txnType);

    PresentCardView *view = new PresentCardView();

    view->setIPNShow(false);
    bool tempBool = true;
    m_DataContainer->GetDataBool(TAG_IPN_Hide, tempBool);
    if (!tempBool){
        view->setEnterIPNRetcode(VC_EVT_RET_INSTAPAY);
		view->setIPNShow(true);
    }

    view->setBackRetcode(VC_EVT_RET_INVALID);
    view->setCancelRetcode(VC_EVT_RET_CANCEL);
    view->setEnterRetcode(VC_EVT_RET_VALUE);
    view->SetTimeoutInMillisecs(-1);
    std::string str;
	
	common::Amount totalAmt = params.totalAmount;
	if(txnType == common::PURCHASE||txnType ==common::MPGS_PURCHASE||txnType == common::REFUND)
		view->setHeader(tr(UI_PRESENT_CARD));
	else
		view->setHeader("Insert CHIP or Swipe Card");
	view->setMessage(totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	view->setTitle(params.name);
  
    addView(PresentCardViewId, view);
    setActiveViewByName(PresentCardViewId);

    // retrieve card options and configure
    int option = 0;



    if(txnType == common::PURCHASE||txnType ==common::MPGS_PURCHASE||txnType == common::INSTALLMENT||txnType == common::MPGS_INSTALMENT||txnType == common::REFUND)
    	m_MonitorTechnologies =   card::ICard::MSR |card::ICard::CONTACT | card::ICard::CTLS | card::ICard::MANUAL ; //
    else
    	m_MonitorTechnologies =   card::ICard::MSR |card::ICard::CONTACT | card::ICard::MANUAL ; //

    setTechnologies(m_MonitorTechnologies);
    // make default timeout as 100
    option = 100;
//    m_DataContainer->GetDataInt(TAG_CARD_TIME_OUT, option);

    m_TimeOut = 120;

//    m_DataContainer->GetDataInt(TAG_CARD_ALLOWED_FB_MODE, option);
 //   m_FallbackOptions = option;  //EID

//    m_DataContainer->GetDataInt(TAG_CARD_VALIDATION_OPTION, option);
 //   m_ValidationOptions = (unsigned int)option;  //EID
    //config::ApplicationConfiguration::ledState = 0;

    // Set Currency Code
    str.clear();
    std::string hexValue;
    if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_CODE, str) && str != "NA")
    {
    	std::stringstream strm;
        strm.str(std::string());
        hexValue.clear();

        strm << std::setw(4) << std::setfill('0') << std::right << str;
        utility::bcd::ascii_to_hex_buffer(strm.str(), hexValue);
        m_DataContainer->SetDataBinary(TAG_CARD_5F2A_TRANS_CURRENCY, hexValue.length(), hexValue.c_str());
        LOGF_TRACE("5F2A [%d] [%d]", hexValue[0], hexValue[1]);
    }

    int fallbackTryCount = 0;
    if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_FALLBACK_TRY_COUNT, fallbackTryCount))
    {
        m_ChipMaxRetry = fallbackTryCount;
        DBGF_TRACE("Fallback try count[%d]", m_ChipMaxRetry);
    }

    int currencyExponent = 0;
    if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_DECIMALS, currencyExponent) && currencyExponent != 0)
    {
        m_DataContainer->SetDataInt(TAG_CARD_5F36_TXN_CURRENCY_EXPO, currencyExponent);
        LOGF_TRACE("5F36 [%d]", currencyExponent);
    }

    LOGF_TRACE("[%d] [%d] [%d] [%u]", m_EnabledTechnologies, m_TimeOut, m_FallbackOptions, m_ValidationOptions);

    if (m_MonitorTechnologies & card::ICard::CTLS)
    {
        // TODO[kasi]: This is work around and need to be corrected by EMV ADK
        unsigned long long ctlsTxnLimit = 0LL;
        unsigned long long totalAmount=0LL;
        totalAmt.GetValue(totalAmount);
        std::string ctlsTxnLimitstr="";
        AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CTLS_LIMIT,ctlsTxnLimitstr);

        utility::strtoull((const char *)ctlsTxnLimitstr.c_str(), &ctlsTxnLimit, 10);
        //ctlsTxnLimit = std::stoull(ctlsTxnLimitstr);
        if (totalAmount > ctlsTxnLimit)
        {
            LOGF_TRACE("Disabling CTLS bcz of Limit [%ld] [%ld]", ctlsTxnLimit, totalAmount);
            m_MonitorTechnologies &= ~card::ICard::CTLS;
        }
        else
        {
            m_Card = card::CardFactory::GetCard(card::ICard::CTLS);
            if (!m_Card)
            {
                m_MonitorTechnologies &= ~card::ICard::CTLS;
            }
            else
            {

                m_Card->SetCardContainer(m_DataContainer);
                m_Card->setTransacitonType(params.type, params.name);
                m_Card->setTransactionAmount(params.totalAmount, params.cashoutAmount);
                if (m_Card->InitSession() != CARD_SUCCESS)
                {
                    clearCard();
                    DBGF_TRACE("CTLS InitSession session failed ");
                    m_MonitorTechnologies &= ~card::ICard::CTLS;
                }
            }
        }

        int isRetry = 0;
        m_DataContainer->GetDataInt(TAG_TXN_IS_RETRY, isRetry);
        if(isRetry){
        	LOGF_TRACE("Disabling CTLS");
			m_MonitorTechnologies &= ~card::ICard::CTLS;
        }

    }
    DBGF_TRACE("m_MonitorTechnologies [%x]", m_MonitorTechnologies);

    PresentCardMonitor::Start(m_MonitorTechnologies, m_TimeOut);
    setTechnologies(m_MonitorTechnologies);
}

void PresentCardViewController::registerCardValidator(card::ICardValidator *cardValidator)
{
    if (this->cardValidator != NULL)
    {
        delete this->cardValidator;
        this->cardValidator = NULL;
    }

    this->cardValidator = cardValidator;
}

bool PresentCardViewController::isCardAvailable()
{
    if (m_Card != NULL)
    {
        return true;
    }
    else
    {
        return false;
    }
}

int PresentCardViewController::handleCardRemovalEvent()
{
    int result = TerminateExecution;
    if (m_RetryChip || m_Fallback)
    {
        int ret = restartCardMonitor();
        if (ret != CARD_SUCCESS)
        {
            ERROR_RETURN(TerminateExecution);
        }
        m_Fallback = m_RetryChip = false;
        result = ContinueExecution;

    }
    DBGF_TRACE("CardRemovalViewController::Card is removed [%d]", result);
    return result;
}

int PresentCardViewController::handleCtlsEvent(long ledState)
{
    DBGF_TRACE("handleCtlsEvent... ledstate [%x]", ledState);
//    BaseView * view = getView(PresentCardViewId);
//    if (view == 0)
//    {
//        scheduleShowView();
//        return ContinueExecution;
//    }
//    DBGF_TRACE("ledstate [%d] [%d]", ledState, config::ApplicationConfiguration::ledState);
//    std::string ledPercent;
//    switch (config::ApplicationConfiguration::ledState)
//    {
//        case 0:
//            ledPercent = "0%";
//            break;
//
//        case 1:
//            ledPercent = "25%";
//            break;
//
//        case 3:
//            ledPercent = "50%";
//            break;
//
//        case 7:
//            ledPercent = "75%";
//            break;
//
//        case 15:
//            ledPercent = "100%";
//            break;
//    }
//    if (!ledPercent.empty())
//    {
//        view->setHtmlVariables(presentCardView::presentcardProgressId, ledPercent);
//        scheduleRefreshView();
//    }

    return ContinueExecution;
}

int PresentCardViewController::handleCardEvent()
{
//    generic::StatusVC statusMsg;
//
//    statusMsg.setStyle(generic::WAIT_STYLE);
//    statusMsg.setTitle(params.name);
//    statusMsg.setHeader("Please Wait");
//    statusMsg.setMessage("Processing Now");
//    statusMsg.executeAsMessage();

	generic::StatusVC::displayWaitingStatus(params.name,
			"Please Wait",
			"Processing Now");
    int ret = TerminateExecution;
    int tech = card::ICard::CARD_TECH_UNDEFINED;
    int techResult = PresentCardMonitor::GetSelectedTechnology(tech);
	m_cancelled = false;

    DBGF_TRACE("PresentCardViewController::handleCardEvent: result [%d] selected technology = %d", techResult, tech);

    // Deriving the card using card object and validation
    switch (tech)
    {
        case card::ICard::MSR:
            DBGF_TRACE("MSR:Card is swiped");
           // clearCard();
            if(!m_Fallback)
            {
            ret = processMSR();
            }
            else
            {
            	ret=processMSR_FallBack();
            }
            break;

        case card::ICard::CONTACT:
            DBGF_TRACE("Contact:Card is inserted");
            //clearCard();
            ret = processEMVContact();
            break;

        case card::ICard::CTLS:
            DBGF_TRACE("CTLS:Card is tapped");
            ret = processEMVContactless();
            break;

        case card::ICard::CARD_TECH_UNDEFINED:
        default:
            if (techResult == CARD_CHIP_NOT_INITIALIZED)
            {
                return processTechFallback();
            }
 //           clearCard();
            PresentCardMonitor::Stop();

            m_CardResult = CARD_BAD_DATA;
//            m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_BAD_DATA);
            ERROR_RETURN(TerminateExecution);
    }

    return ret;
}

int PresentCardViewController::handleUIEvent(int retCode)
{
    int ret = TerminateExecution;
    std::string keyPressed = "";
	m_cancelled = false;

    DBGF_TRACE("handleUIEvent [%d]", retCode);
    switch (retCode)
    {
        case VC_EVT_RET_WAIT_TIMEOUT:
            return ContinueExecution;

        case VC_EVT_RET_TIMEOUT:
            PresentCardMonitor::Stop();
            m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_TIME_OUT);//--HSHM--071117--
            ret = TerminateExecution;
            break;

        case VC_EVT_RET_INSTAPAY:
        	m_cancelled = false;
        	m_DataContainer->SetDataInt(TAG_CARD_ENTRY_MODE, card::ICard::INSTAPAY);
        	ret = TerminateExecution;
        	scheduleRefreshView();
        	break;


        case VC_EVT_RET_BACK_BUTTON:
        case VC_EVT_RET_CANCEL:
        case VC_EVT_RET_CLEAR:
			m_cancelled = true;
            PresentCardMonitor::Stop();
            m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_USER_ABORT);//--HSHM--071117--
            ret = TerminateExecution;
            break;

        case KeyCode_0:
        case KeyCode_1:
        case KeyCode_2:
        case KeyCode_3:
        case KeyCode_4:
        case KeyCode_5:
        case KeyCode_6:
        case KeyCode_7:
        case KeyCode_8:
        case KeyCode_9:
        case VC_EVT_RET_VALUE:
            if(!(m_MonitorTechnologies & card::ICard::MANUAL))
            {
            	if((!(m_MonitorTechnologies & card::ICard::MANUAL))&&
            			(!(m_MonitorTechnologies & card::ICard::MSR))&&
						(!(m_MonitorTechnologies & card::ICard::CTLS)))
            	{
            		//and is not even another tech then terminate
            		ret = TerminateExecution;
            	}
            	else{
                ret = ContinueExecution;
                scheduleRefreshView();
            	}
                break;
            }

            PresentCardMonitor::Stop();
            if(retCode != VC_EVT_RET_VALUE)
                m_DataContainer->SetDataString(TAG_CARD_INITIAL_PAN_DIGIT, utility::inttostr(retCode - 10));//--HSHM--071117-- ?? get the first digit of the pan

            clearCard();
            ret = processManual();///should process with manual

            break;

        default:
            PresentCardMonitor::Stop();
            m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_USER_ABORT);//--HSHM--071117--
            ret = TerminateExecution;
            break;
    }

    return ret;
}

PresentCardViewController::~PresentCardViewController()
{
    clearCard();

    if (cardValidator != NULL)
    {
        delete cardValidator;
        cardValidator = NULL;
    }

    PresentCardMonitor::Stop();
}

int PresentCardViewController::processManual()
{
	std::string terminalGlobalServices="";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_GLOBAL_SERVICES, terminalGlobalServices);

	if(terminalGlobalServices.size() >common::KeyedService){
		if(terminalGlobalServices[common::KeyedService] == '0'){
			generic::AlertMessageViewController::displayError("Keyed","Manual Keyed is not supported");
			ERROR_RETURN(TerminateExecution);
		}
		if(terminalGlobalServices[common::KeyedService] == '3' || terminalGlobalServices[common::KeyedService] == '4'){

			std::string PWD ="";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_MANUAL_PWD, PWD);
			std::string trxPassword = utility::util::getPassword();
			if(trxPassword != PWD){
				generic::AlertMessageViewController::displayError("Keyed","Invalid Password");
				ERROR_RETURN(TerminateExecution);
			}
		}
	}

	if (m_Card != NULL)
	    {
	    clearCard();
	    }
    m_Card = card::CardFactory::GetCard(card::ICard::MANUAL);
    if (0 == m_Card)
    {
        m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_INTERNAL_ERROR);
        ERROR_RETURN(TerminateExecution);
    }

    m_Card->SetCardContainer(m_DataContainer);
    m_Card->InitSession();
   int cardResult= m_Card->StartCardTransaction();

//    ManualCardEntryViewController manualCardVC(m_DataContainer);
//    manualCardVC.execute();
//
//    if(manualCardVC.getReturnType() != VC_EVT_RET_VALUE)
//    {
//        DBGF_TRACE("ManualCard Entry failed %d", manualCardVC.getReturnType());
//        ERROR_RETURN(TerminateExecution);
//    }

    m_DataContainer->SetDataInt(TAG_CARD_RESULT, cardResult);
    if (cardResult != CARD_SUCCESS)
       {
    	   clearCard();
           ERROR_RETURN(TerminateExecution);
       }

  /*   int lCardValidationOptions=0;
        m_DataContainer->GetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);
      /*  std::string str;
	   if (mConfigProvider->get(config::CONFIG_CARD_LUHN_CHECK_ENABLED, str) && str == "0")
	   {
		   lCardValidationOptions&= (~VALIDATE_LUHN);
	   }
	   else
	   {
		   lCardValidationOptions|= VALIDATE_LUHN;
	   }
	   str.clear();
	   if (mConfigProvider->get(config::CONFIG_CARD_EXPIRY_DATE_CHECK_ENABLED, str) && str == "0")
	   {
		   lCardValidationOptions&= (~VALIDATE_EXPIRY_DATE);
	   }
	   else
	   {
		   lCardValidationOptions|= VALIDATE_EXPIRY_DATE;
	   }
	   str.clear();
	   if (mConfigProvider->get(config::CONFIG_CARD_SERVICE_CODE_CHECK_ENABLED, str) && str == "0")
	   {
		   lCardValidationOptions&= (~VALIDATE_SERVICE_CODE);
	   }
	   else
	   {
		   lCardValidationOptions|= VALIDATE_SERVICE_CODE;
	   }
	   m_DataContainer->SetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);
*/
       card::CardValidationResult validationRes = cardValidator->Validate(m_Card);
       if (validationRes != card::CARD_VALIDATION_OK)
          {
              DBGF_ERROR("Card Validation failed. Clear card");
              cardResult = CARD_UNKNOWN;
              clearCard();
      		//m_Card is invalid after clearCard. return here
      		ERROR_RETURN(TerminateExecution);
         }

    return TerminateExecution;
}

int PresentCardViewController::processMSR()
{
    m_ChipRetryCount = 0;
	if (m_Card != NULL)
	    {
	    clearCard();
	    }
    m_Card = card::CardFactory::GetCard(card::ICard::MSR);
    if (m_Card == NULL)
    {
        m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_INTERNAL_ERROR);
        ERROR_RETURN(TerminateExecution);
    }

    m_Card->SetCardContainer(m_DataContainer);//--HSHM--071117-- use the same flow container

    m_Card->setTransacitonType(params.type, params.name);
    m_Card->setTransactionAmount(params.totalAmount, params.cashoutAmount);

    DBGF_TRACE("init session");
    m_Card->InitSession();
    DBGF_TRACE("init session done");

    DBGF_TRACE("init StartCardTransaction");
    int cardResult = m_Card->StartCardTransaction();
    DBGF_TRACE("StartCardTransaction returned %d", cardResult);
    if (cardResult != CARD_SUCCESS)
    {
    	clearCard();
        ERROR_RETURN(TerminateExecution);
    }

     int lCardValidationOptions=0;
     m_DataContainer->GetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);

	 lCardValidationOptions|= VALIDATE_LUHN;
	 lCardValidationOptions|= VALIDATE_EXPIRY_DATE;
	 lCardValidationOptions|= VALIDATE_SERVICE_CODE;

 	 m_DataContainer->SetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);

    card::CardValidationResult validationRes = cardValidator->Validate(m_Card);

    if (validationRes == /*CARD_PROCESS_AS_CHIP*/card::CARD_VALIDATION_PROCESS_AS_CHIP)
    {

		clearCard();
    	if((m_Fallback == true))
    	{
    		return TerminateExecution;
    	}
        int ret = 0;
        // Assuming service code check is done in validation with the knowledge of fallback
        m_MonitorTechnologies = card::ICard::CONTACT;
        setPrompt(/*tr(UI_STR_INSERT_CARD)*/"Please Insert Chip");
        if (restartCardMonitor() != CARD_SUCCESS)
        {
            ERROR_RETURN(TerminateExecution);
        }
        return ContinueExecution;
    }
    if (validationRes != card::CARD_VALIDATION_OK)
       {
           DBGF_ERROR("Card Validation failed. Clear card");
           cardResult = CARD_UNKNOWN;
           clearCard();
   		//m_Card is invalid after clearCard. return here
   		ERROR_RETURN(TerminateExecution);
      }

//    m_Card->demoPinParams();
//
//    DBGF_TRACE("init ContinueCardTransaction");
//    cardResult = m_Card->ContinueCardTransaction();
//    DBGF_TRACE("ContinueCardTransaction returned %d", cardResult);
//
//
//
//    generic::StatusVC statusMsg;
//
//    statusMsg.setStyle(generic::WAIT_STYLE);
//    statusMsg.setTitle("Purchase");
//    statusMsg.setHeader("Please Wait");
//    statusMsg.setMessage("Processing Now");
//    statusMsg.executeAsMessage();
//
//    if (cardResult != CARD_SUCCESS)
//    {
//            ERROR_RETURN(TerminateExecution);
//    }

    return TerminateExecution;
}

int PresentCardViewController::processMSR_FallBack()
{

	if (m_Card != NULL)
	    {
	    clearCard();
	    }
    m_Card = card::CardFactory::GetCard(card::ICard::MSR);
    if (m_Card == NULL)
    {
        m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_INTERNAL_ERROR);
        ERROR_RETURN(TerminateExecution);
    }

    m_Card->SetCardContainer(m_DataContainer);//--HSHM--071117-- use the same flow container

//	m_MonitorTechnologies = card::ICard::MSR;
//	m_ValidationOptions &= ~VALIDATE_SERVICE_CODE;
//
//	int ret = restartCardMonitor();
//	 if (ret != 0)
//	 {
//
// 		clearCard();
//		 ERROR_RETURN(TerminateExecution);
//	 }
//
//	setPrompt(tr(UI_STR_REMOVE_AND_SWIPE));
//	PresentCardMonitor::RemoveCard();
////	generic::AlertMessageViewController::displayError("Remove Card","Remove Card");


	m_Fallback = true;
	long txnInfo = 0L;

	m_Card->GetCardContainer()->GetDataLong(TAG_TXN_INFO, txnInfo);
	txnInfo |= TXN_INFO_CARD_FALLBACK_CT;
	m_Card->GetCardContainer()->SetDataLong(TAG_TXN_INFO, txnInfo);


    m_ChipRetryCount = 0;

    m_Card->setTransacitonType(params.type, params.name);
    m_Card->setTransactionAmount(params.totalAmount, params.cashoutAmount);

    DBGF_TRACE("init session");
    m_Card->InitSession();
    DBGF_TRACE("init session done");

    DBGF_TRACE("init StartCardTransaction");
    int cardResult = m_Card->StartCardTransaction();
    DBGF_TRACE("StartCardTransaction returned %d", cardResult);
    if (cardResult != CARD_SUCCESS)
    {

		clearCard();
        ERROR_RETURN(TerminateExecution);
    }
    int lCardValidationOptions=0L;
	 m_DataContainer->GetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);

	lCardValidationOptions|= VALIDATE_LUHN;
	lCardValidationOptions&= (~VALIDATE_EXPIRY_DATE);
	lCardValidationOptions|= VALIDATE_EXPIRY_DATE;

	lCardValidationOptions&= (~VALIDATE_SERVICE_CODE);

	m_DataContainer->SetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);

    card::CardValidationResult validationRes = cardValidator->Validate(m_Card);

    if (validationRes != card::CARD_VALIDATION_OK)
       {
           DBGF_ERROR("Card Validation failed. Clear card");
           cardResult = CARD_UNKNOWN;
           clearCard();
   		//m_Card is invalid after clearCard. return here
   		ERROR_RETURN(TerminateExecution);
      }


    return TerminateExecution;
}

int PresentCardViewController::processEMVContact()
{
//	int res = MSR_Deactivate();
	if (m_Card != NULL)
	    {
	    clearCard();
	    }
    m_Card = card::CardFactory::GetCard(card::ICard::CONTACT);
    if (m_Card == NULL)
    {
        m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_INTERNAL_ERROR);//--HSHM--071117--
        ERROR_RETURN(TerminateExecution);
    }
    m_Card->SetCardContainer(m_DataContainer);//--HSHM--071117-- use the same flow container

    m_Card->setTransacitonType(params.type, params.name);
    m_Card->setTransactionAmount(params.totalAmount, params.cashoutAmount);

    DBGF_TRACE("init session");
    m_Card->InitSession();
    DBGF_TRACE("init session done");

    DBGF_TRACE("StartCardTransaction...");
    int cardResult = m_Card->StartCardTransaction();
    DBGF_TRACE("StartCardTransaction returned %d", cardResult);
    if (cardResult != CARD_SUCCESS)
    {
    	if(cardResult == CARD_CHIP_MSR_FALLBACK)
    	{
    		//Last
//    		clearCard();
//			cardResult = processMSR_FallBack();

			//return TerminateExecution;
//			clearCard();
    		if (!(m_FallbackOptions & SCHEME_FALLBACK))
			{
				clearCard();
				ERROR_RETURN(TerminateExecution);
			}
			m_MonitorTechnologies = card::ICard::MSR;
			  m_ValidationOptions &= ~VALIDATE_SERVICE_CODE;
			  setPrompt(tr(UI_STR_REMOVE_AND_SWIPE));
			  clearCard();
			  int ret = restartCardMonitor();
			  if (ret != 0)
			  {
				  ERROR_RETURN(TerminateExecution);
			  }

			  m_Fallback = true;
			  long txnInfo = 0L;

			  cardResult = ContinueExecution;

				return cardResult;

    	}
    	else
    	{
			 DBGF_ERROR("Card Start transaction failed. Clear card");//--HSHM--071117--
			 m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_INTERNAL_ERROR);//--HSHM--071117-- added
			clearCard();//--HSHM--071117--
			ERROR_RETURN(TerminateExecution);
    	}
    }

	int lCardValidationOptions=0;
	m_DataContainer->GetDataInt(TAG_CARD_VALIDATION_OPTION,lCardValidationOptions);

	lCardValidationOptions|= VALIDATE_LUHN;

	lCardValidationOptions|= VALIDATE_EXPIRY_DATE;

	lCardValidationOptions|= VALIDATE_SERVICE_CODE;

	m_DataContainer->SetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);

    card::CardValidationResult validationRes = cardValidator->Validate(m_Card);
    if (validationRes != card::CARD_VALIDATION_OK)
    {
        DBGF_ERROR("Card Validation failed. Clear card");
        cardResult = CARD_UNKNOWN;
        m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);//--HSHM--071117-- added
        clearCard();
        ERROR_RETURN(TerminateExecution);
    }

//    m_Card->demoPinParams();
//
//    DBGF_TRACE("init ContinueCardTransaction");
//    cardResult = m_Card->ContinueCardTransaction();
//    DBGF_TRACE("ContinueCardTransaction returned %d", cardResult);
//
//    if (cardResult != CARD_SUCCESS)
//    {
//    	m_cancelled = true;//--HSHM--130917--
//        ERROR_RETURN(TerminateExecution);
//    }
//
//    generic::StatusVC statusMsg;
//
//    statusMsg.setStyle(generic::WAIT_STYLE);
//    statusMsg.setTitle(params.name);
//    statusMsg.setHeader("Please Wait");
//    statusMsg.setMessage("Processing Now");
//    statusMsg.executeAsMessage();
//
////    m_DataContainer->SetDataInt(TAG_CARD_RESULT, cardResult);
////    DBGF_TRACE("TAG_CARD_RESULT %d", cardResult);
//
////    int ret = analyseEmvContact(cardResult);
////    DBGF_TRACE("analyseCTResult ret %d", ret);
//
    return TerminateExecution;
}

int PresentCardViewController::processEMVContactless()
{
    m_ChipRetryCount = 0;

    DBGF_TRACE("StartCardTransaction...");
    int cardResult = m_Card->StartCardTransaction();
    DBGF_TRACE("StartCardTransaction %d", cardResult);
    if (cardResult == CARD_SUCCESS)
    {
//        cardResult = card::CardValidator::ValidateCard(m_DataContainer, m_ValidationOptions);
    }

//    m_DataContainer->SetDataInt(TAG_CARD_RESULT, cardResult);
//    DBGF_TRACE("TAG_CARD_RESULT %d", cardResult);

    int ret = analyseEMVContactless(cardResult);
    DBGF_TRACE("analyseEMVContactless ret %d", ret);

    // the next api should be called after present card screen
    if (cardResult != CARD_SUCCESS)
        return ret;
//***add card validation
    int lCardValidationOptions=0;
	m_DataContainer->GetDataInt(TAG_CARD_VALIDATION_OPTION,lCardValidationOptions);
	lCardValidationOptions|= VALIDATE_LUHN;
	lCardValidationOptions|= VALIDATE_EXPIRY_DATE;
	lCardValidationOptions|= VALIDATE_SERVICE_CODE;
	m_DataContainer->SetDataInt(TAG_CARD_VALIDATION_OPTION, lCardValidationOptions);

   card::CardValidationResult validationRes = cardValidator->Validate(m_Card);
   if (validationRes != card::CARD_VALIDATION_OK)
   {
       DBGF_ERROR("Card Validation failed. Clear card");
       cardResult = CARD_UNKNOWN;
       m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);//--HSHM--071117-- added
       clearCard();
       ERROR_RETURN(TerminateExecution);
   }



   std::string strCVMRes="";
   std::string issuerName="";
   m_DataContainer->GetDataBinary(TAG_CARD_9F34_CVM_RES,strCVMRes);

   m_DataContainer->GetDataString(TAG_CARD_ISSUER_NAME,issuerName);
   DBGF_TRACE("IssuerName :%s",issuerName.c_str());
   if(strCVMRes[0]==0x00 && issuerName =="MASTERCARD"){
	   ret = analyseEMVContactless(CARD_CTLS_CHIP_ONLY_FALLBACK);
	   return ret;
   }

////////////////////////
   //comment as it is called by flow
//    m_Card->demoPinParams();
//
//    DBGF_TRACE("init ContinueCardTransaction");
//    cardResult = m_Card->ContinueCardTransaction();
//    DBGF_TRACE("ContinueCardTransaction returned %d", cardResult);

//    generic::StatusVC statusMsg;
//
//    statusMsg.setStyle(generic::WAIT_STYLE);
//    statusMsg.setTitle(params.name);
//    statusMsg.setHeader("Please Wait");
//    statusMsg.setMessage("Processing Now");
//    statusMsg.executeAsMessage();
	generic::StatusVC::displayWaitingStatus(params.name,
			"Please Wait",
			"Processing Now");
    return     TerminateExecution;
}

int PresentCardViewController::analyseEMVContactless(int cardResult)
{
    int ret = 0;
    int result = TerminateExecution;
    DBGF_TRACE("analyseEMVContactless [%d]", cardResult);
    switch (cardResult)
    {
        case CARD_SUCCESS:
            result = TerminateExecution;
            break;

        case CARD_DECLINED:
            result = TerminateExecution;
            break;

        case CARD_CTLS_CHIP_ONLY_FALLBACK:
        {

			m_MonitorTechnologies = card::ICard::CONTACT;
			setPrompt(tr(UI_STR_INSERT_SWIPE_CARD));
			clearCard();
			ret = restartCardMonitor();
			if (ret != 0)
			{
				ERROR_RETURN(TerminateExecution);
			}

//			m_Fallback = true; //HSHM don't consider as fallback
			long txnInfo = 0L;
//            m_DataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
//            txnInfo |= TXN_INFO_CARD_FALLBACK_CTLS;
//            m_DataContainer->SetDataLong(TAG_TXN_INFO, txnInfo);

			result = ContinueExecution;
			break;
		}
        case CARD_CTLS_MSR_FALLBACK:
        {

            m_MonitorTechnologies = card::ICard::MSR | card::ICard::CONTACT;
//            m_ValidationOptions &= ~VALIDATE_SERVICE_CODE; //HSHM don't consider as fallback
            setPrompt(tr(UI_STR_INSERT_SWIPE_CARD));
            clearCard();
            ret = restartCardMonitor();
            if (ret != 0)
            {
                ERROR_RETURN(TerminateExecution);
            }

//            m_Fallback = true; //HSHM don't consider as fallback
            long txnInfo = 0L;
//            m_DataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
//            txnInfo |= TXN_INFO_CARD_FALLBACK_CTLS;
//            m_DataContainer->SetDataLong(TAG_TXN_INFO, txnInfo);

            result = ContinueExecution;
            break;
        }
        case CARD_USE_OTHER_CARD:
            m_Card->CloseSession();
//            m_DataContainer->SetDataInt(TAG_CARD_CTLS_RETAP, 1);
            setPrompt(tr(UI_STR_PRESENT_ANOTHER_CARD));
            m_Card->InitSession();
            ret = restartCardMonitor();
            if (ret != 0)
            {
                clearCard();
                ERROR_RETURN(TerminateExecution);
            }
            result = ContinueExecution;
            break;

        case CARD_CTLS_RETAP_SEEPHONE:
		   //m_MonitorTechnologies = card::ICard::CTLS;
		   m_Card->CloseSession();
//            m_DataContainer->SetDataInt(TAG_CARD_CTLS_RETAP, 1);
		   setPrompt(tr(UI_STR_MOBILE));
		   m_Card->InitSession();

		   ret = restartCardMonitor();
		   if (ret != 0)
		   {
			   clearCard();
			   ERROR_RETURN(TerminateExecution);
		   }
		   result = ContinueExecution;
		   break;

        case CARD_CTLS_RETAP:
            //m_MonitorTechnologies = card::ICard::CTLS;
            m_Card->CloseSession();
//            m_DataContainer->SetDataInt(TAG_CARD_CTLS_RETAP, 1);
            setPrompt(tr(UI_STR_RETAP_CARD));
            m_Card->InitSession();

            ret = restartCardMonitor();
            if (ret != 0)
            {
                clearCard();
                ERROR_RETURN(TerminateExecution);
            }
            result = ContinueExecution;
            break;

        case CARD_CT_FRAMEWORK_INIT_FAILED:
        case CARD_INTERNAL_ERROR:
        case CARD_BACKSPC_PRESSED:
        case CARD_USER_ABORT:
        case CARD_BAD_TRACK2:
        case CARD_BAD_DATA:
        case CARD_BAD_LUHN:
        case CARD_EXPIRED:
        case CARD_NOT_SUPPORTED:
        default:
            ERROR_RETURN(TerminateExecution);
    }
    return result;
}

int PresentCardViewController::analyseEmvContact(int cardResult)
{
    int ret = 0;
    int result = TerminateExecution;
    DBGF_TRACE("analyseEmvContact [%d]", cardResult);
    switch (cardResult)
    {
        case CARD_SUCCESS:
            result = TerminateExecution;
            break;

        case CARD_CHIP_NOT_INITIALIZED:
                result = processTechFallback();
                break;

#ifndef NO_CONTACT                                              // temp fix to build VOS
        case CARD_CHIP_MSR_FALLBACK:
        {
           // clearCard();
            if (!(m_FallbackOptions & SCHEME_FALLBACK))
            {
                ERROR_RETURN(TerminateExecution);
            }
            m_MonitorTechnologies = card::ICard::MSR;
            m_ValidationOptions &= ~VALIDATE_SERVICE_CODE;
            setPrompt(tr(UI_STR_REMOVE_AND_SWIPE));
            PresentCardMonitor::RemoveCard();
            setTechnologies(m_MonitorTechnologies);
//            m_Card->GetCardContainer()->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);
//            m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);

            m_Fallback = true;
            long txnInfo = 0L;
            //m_DataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);
            m_Card->GetCardContainer()->GetDataLong(TAG_TXN_INFO, txnInfo);
            txnInfo |= TXN_INFO_CARD_FALLBACK_CT;
            //m_DataContainer->SetDataLong(TAG_TXN_INFO, txnInfo);
            m_Card->GetCardContainer()->SetDataLong(TAG_TXN_INFO, txnInfo);

            result = ContinueExecution;

            scheduleShowView();
            break;
        }
#endif

        case CARD_CHIP_NO_APPLICATION:
        case CARD_CT_FRAMEWORK_INIT_FAILED:
        case CARD_INTERNAL_ERROR:
        case CARD_BACKSPC_PRESSED:
        case CARD_USER_ABORT:
        case CARD_BAD_TRACK2:
        case CARD_BAD_DATA:
        case CARD_BAD_LUHN:
        case CARD_EXPIRED:
        case CARD_NOT_SUPPORTED:
        default:
            ERROR_RETURN(TerminateExecution);
    }
    return result;
}

int PresentCardViewController::processTechFallback()
{
    int result = TerminateExecution;
    int ret = 0;

    if ((m_ChipRetryCount < m_ChipMaxRetry))
    {
#ifndef NO_CONTACT                                              // temp fix to build VOS
        m_ChipRetryCount += 1;
//        clearCard();
        m_MonitorTechnologies = card::ICard::CONTACT;

        setPrompt(tr(UI_STR_REMOVE_AND_INSERT));
        //PresentCardMonitor::RemoveCard();//HSHM-- Immediate return
        do{
       		generic::AlertMessageViewController::displayError("Remove Card","Remove Card");
        	ret=cts_WaitCardRemoval2(10);
        }while(ret!=CTS_OK);
        setTechnologies(m_MonitorTechnologies);
        //m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);
//        m_Card->GetCardContainer()->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);

        ret = restartCardMonitor();
		 if (ret != 0)
		 {

			clearCard();
			 ERROR_RETURN(TerminateExecution);
		 }
        m_RetryChip = true;
        result = ContinueExecution;

        scheduleShowView();
#endif
    }
    else if (m_FallbackOptions & TECHNICAL_FALLBACK)
    {
      //  clearCard();
        m_MonitorTechnologies = card::ICard::MSR;
        m_ValidationOptions &= ~VALIDATE_SERVICE_CODE;
        setPrompt(tr(UI_STR_REMOVE_AND_SWIPE));
//        PresentCardMonitor::RemoveCard();
        setTechnologies(m_MonitorTechnologies);
//        m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);//--HSHM--071117--
//        m_Card->GetCardContainer()->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);//--HSHM--071117--

        do{
           		generic::AlertMessageViewController::displayError("Remove Card","Remove Card");
             	ret=cts_WaitCardRemoval2(10);
             }while(ret!=CTS_OK);
        ret = restartCardMonitor();
		 if (ret != 0)
		 {

			clearCard();
			 ERROR_RETURN(TerminateExecution);
		 }

        m_Fallback = true;
        long txnInfo = 0L;
        m_DataContainer->GetDataLong(TAG_TXN_INFO, txnInfo);//--HSHM--071117--
    //    m_Card->GetCardContainer()->GetDataLong(TAG_TXN_INFO, txnInfo);
        txnInfo |= TXN_INFO_CARD_FALLBACK_CT;
        m_DataContainer->SetDataLong(TAG_TXN_INFO, txnInfo);//--HSHM--071117--
   //     m_Card->GetCardContainer()->SetDataLong(TAG_TXN_INFO, txnInfo);

        result = ContinueExecution;

        scheduleShowView();
    }
    else
    {
        ERROR_RETURN(TerminateExecution);
    }

    return result;
}

void PresentCardViewController::setTechnologies(int techs)
{
    BaseView * view = getView(PresentCardViewId);
    if (typeid(*view) != typeid(PresentCardView))
    {
        DBGF_TRACE("Conversion failed");
        return;
    }

    PresentCardView *presentCardView = dynamic_cast<PresentCardView *> (view);
    presentCardView->setSwipeVisibility(false);
    presentCardView->setInsertVisibility(false);
    presentCardView->setTapVisibility(false);

    if (techs & card::ICard::MSR)
    {
        presentCardView->setSwipeVisibility(true);
    }

    if (techs & card::ICard::CONTACT)
    {
        presentCardView->setInsertVisibility(true);
    }

    if (techs & card::ICard::CTLS)
    {
        presentCardView->setTapVisibility(true);
    }
}

void PresentCardViewController::setPrompt(const std::string & header)
{
    BaseView * view = getView(PresentCardViewId);
    if (typeid(*view) != typeid(PresentCardView))
    {
        DBGF_TRACE("Conversion failed");
        return;
    }

    PresentCardView *presentCardView = dynamic_cast<PresentCardView *> (view);
    presentCardView->setHeader(header);
}

void PresentCardViewController::clearCard()
{
    if (m_Card != NULL)
    {
        m_Card->CloseSession();
        delete m_Card;
    }
    m_Card = NULL;
}

int PresentCardViewController::restartCardMonitor()
{
    int ret = 0;
    ret = PresentCardMonitor::Start(m_MonitorTechnologies, m_TimeOut);
    if (ret != 0)
    {
        ERROR_RETURN(CARD_INTERNAL_ERROR);
    }
    setTechnologies(m_MonitorTechnologies);
    scheduleShowView();
    m_DataContainer->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);//--HSHM--071117--
    return CARD_SUCCESS;
}

void PresentCardViewController::populate(vfiafc::TransactionParams &params)
{
    if (m_Card == NULL)
    {
        DBGF_TRACE("Card is not defined");
        return;
    }

    transaction::GenericDataContainer *dataContainer = m_Card->GetCardContainer();
    if (dataContainer == NULL)
    {
        DBGF_TRACE("Card's data container is not defined");
        return;
    }

    params.accountType = common::DEFAULT;
    //params.cardType = common::CREDIT_CARD;
    params.cardEntryMode = m_Card->getCardKind();
    dataContainer->GetDataString(TAG_CARD_PAN, params.cardPAN);
    DBGF_TRACE("PAN %s", params.cardPAN.c_str());

    dataContainer->GetDataString(TAG_CARD_EXPIRY_DATE, params.cardExpiryDate);

    DBGF_TRACE("Exp Date %s", params.cardExpiryDate.c_str());

    dataContainer->GetDataString(TAG_CARD_TRACK2_DATA, params.track2Data);
    dataContainer->GetDataInt(TAG_CARD_TRACK2_LENGTH, params.track2DataLen);
    dataContainer->GetDataInt(TAG_CARD_CVV, params.track2DataLen);
    params.cardCVV = "";
    dataContainer->GetDataString(TAG_CARD_CVV, params.cardCVV);
    params.cvvBypassReason = card::ICard::CVV_REASON_UNDEFINED;
    int lManEntryType=card::ICard::UNSPECIFY;
    dataContainer->GetDataInt(TAG_CARD_MANUAL_ENTRY_TYPE,lManEntryType);
    params.manualEntryType = (card::ICard::ManualEntryType)lManEntryType;
}
int PresentCardViewController::continueCardProcessing()
{

	 if (m_Card == NULL)
	    {
	        DBGF_TRACE("Card is not defined");

	        ERROR_RETURN(CARD_UNKNOWN);
	    }

	 switch(m_Card->getCardKind())
	 {

//	 case card::ICard::MANUAL:
//		 break;
//	 case card::ICard::MSR:
//		 return continueMSRProcessing();
//	 case card::ICard::CONTACT:
//		 return continueEMVContactProcessing();
//	 case card::ICard::CTLS:
//		 return continueEMVContactlessProcessing();
	 case card::ICard::MANUAL:
	 case card::ICard::MSR:
	 case card::ICard::CONTACT:
	 case card::ICard::CTLS:
	 {
		 DBGF_TRACE("init ContinueCardTransaction");
		int cardResult = m_Card->ContinueCardTransaction();
		DBGF_TRACE("ContinueCardTransaction returned %d", cardResult);

		if (cardResult != CARD_SUCCESS)
		{
			if(cardResult == CARD_CHIP_MSR_FALLBACK)
			{
	    		//Last
//	    		clearCard();
//				cardResult = processMSR_FallBack();
//				return TerminateExecution;
	    		//


				//  clearCard();
				if (!(m_FallbackOptions & SCHEME_FALLBACK))
				{
					ERROR_RETURN(TerminateExecution);
				}
				m_MonitorTechnologies = card::ICard::MSR;
				  m_ValidationOptions &= ~VALIDATE_SERVICE_CODE;
				  setPrompt(tr(UI_STR_REMOVE_AND_SWIPE));
				  clearCard();
				  int ret = restartCardMonitor();
				  if (ret != 0)
				  {
					  ERROR_RETURN(TerminateExecution);
				  }

				  m_Fallback = true;
				  long txnInfo = 0L;

				  cardResult = ContinueExecution;

				return cardResult;

			}
			else
			{

			m_cancelled = true;//--HSHM--130917--
			ERROR_RETURN(cardResult);
			}
		}

//		generic::StatusVC statusMsg;
//
//		statusMsg.setStyle(generic::WAIT_STYLE);
//		statusMsg.setTitle(params.name);
//		statusMsg.setHeader("Please Wait");
//		statusMsg.setMessage("Processing Now");
//		statusMsg.executeAsMessage();
		generic::StatusVC::displayWaitingStatus(params.name,
				"Please Wait",
				"Processing Now");
		return cardResult;
	 }
	 case card::ICard::POS_MSR:
	 case card::ICard::POS_MANUAL:
	 case card::ICard::CARD_TECH_UNDEFINED:
		 break;
	 }

    ERROR_RETURN(CARD_UNKNOWN);
}
int PresentCardViewController::completeCardProcessing()
{//--HSHM--
	 if (m_Card == NULL)
	    {
	        DBGF_TRACE("Card is not defined");

	        ERROR_RETURN(CARD_UNKNOWN);
	    }

	 switch(m_Card->getCardKind())
		 {

		 case card::ICard::MANUAL:
			// break;
		 case card::ICard::MSR:
		 case card::ICard::CONTACT:
		 case card::ICard::CTLS:
		 {
			 //--need to update amounts before continue
			 m_Card->setTransactionAmount(params.totalAmount, params.cashoutAmount);

			 int cardResult = m_Card->CompleteCardTransaction();
			 DBGF_TRACE("CompleteCardTransaction returned %d", cardResult);

				if (cardResult != CARD_SUCCESS)
				{
					m_cancelled = true;//--HSHM--130917--
					ERROR_RETURN(cardResult);
				}
				 return cardResult;
		 }
		 case card::ICard::POS_MSR:
		 case card::ICard::POS_MANUAL:
		 case card::ICard::CARD_TECH_UNDEFINED:
			 break;
		 }
     ERROR_RETURN(CARD_UNKNOWN);
}
int PresentCardViewController::updateParams(vfiafc::TransactionParams &params)
{
	this->params = params;
}
int PresentCardViewController::alertRemoveCard(){
	if (m_Card == NULL){
		DBGF_TRACE("Card is not defined");
		ERROR_RETURN(CARD_UNKNOWN);
	}

	switch(m_Card->getCardKind()){
		 case card::ICard::MANUAL:
		 case card::ICard::MSR:
		 case card::ICard::CTLS:
		 case card::ICard::POS_MSR:
		 case card::ICard::POS_MANUAL:
		 case card::ICard::CARD_TECH_UNDEFINED:
			 break;
		 case card::ICard::CONTACT:
		 {
			 int ret = 0;
			 do{
				vfisysinfo::sysBeepError(70);
				generic::StatusVC::displayWaitingCardRemoval("Alert","Please Remove Card","Remove Card");
				ret=cts_WaitCardRemoval2(5);
			 }while(ret!=CTS_OK);
		 }
	 }
     ERROR_RETURN(CARD_UNKNOWN);
}
