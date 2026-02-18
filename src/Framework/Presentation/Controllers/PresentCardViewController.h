/*
 * File: PresentCardViewController.h 
 * Creation Date: 04/10/2014
 * Author: Manoj Gupta
 *
 * Description: This VC is for handling the present card entry transactions on the 
 *              terminal.
 */
#ifndef _PRESENTCARDVIEWCONTROLLER_H_
#define _PRESENTCARDVIEWCONTROLLER_H_

#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Card\ICardValidator.h"
#include "Framework\Core\Card\PresentCardMonitor.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "BViewController.h"
#include "Framework\AppComponents\FinancialTransactions\Transaction.h"
#include <string.h>

#define CARD_TIMED_OUT  -1
#define CARD_CANCEL     -2

namespace presentCardVC
{
    const std::string timeoutTimerId = "CardtimeoutTimerId";
    const std::string PresentCardViewId = "PresentCardViewId";

    #define SCHEME_FALLBACK     1
    #define TECHNICAL_FALLBACK  2

}

class PresentCardViewController : public BViewController, public card::PresentCardMonitor //, protected card::CardValidator
{
public:

	PresentCardViewController(vfiafc::TransactionParams &params);
	PresentCardViewController(vfiafc::TransactionParams &params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--s
	virtual ~PresentCardViewController();

//	card::ICard * getCard();

	void populate(vfiafc::TransactionParams &params);
    virtual int handleUIEvent(int retcode);
    virtual int handleCardEvent();
    virtual int handleCardRemovalEvent();
    virtual int handleCtlsEvent(long ledState);

    void registerCardValidator(card::ICardValidator *cardValidator);
    bool isCardAvailable();
	bool isCancelled() const { return m_cancelled; }
    int continueCardProcessing();
    int completeCardProcessing();
    int alertRemoveCard();

    //--
    int updateParams(vfiafc::TransactionParams &params);
private:
    void init();
    int processManual();
    //--MSR
    int processMSR();
    int processMSR_FallBack();
    //--EMV
    int processEMVContact();
    int analyseEmvContact(int cardResult);
    //--EMV CTLS
    int processEMVContactless();
    int analyseEMVContactless(int cardResult);
    //--

    int processTechFallback();
    int restartCardMonitor();
    void setTechnologies(int techs);
    void clearCard();
    void setPrompt(const std::string & header);

private:
 //   config::IConfigProvider* mConfigProvider;
    int m_FallbackOptions;
    int m_EnabledTechnologies;
    int m_TimeOut;
    unsigned int m_ValidationOptions;
    int m_CardResult;
    int m_MonitorTechnologies;
    int m_ChipRetryCount;
    int m_ChipMaxRetry;
    bool m_RetryChip;
    bool m_Fallback;
    transaction::GenericDataContainer * m_DataContainer;//--HSHM--071117--
    card::ICard *m_Card;
    card::ICardValidator *cardValidator;
    vfiafc::TransactionParams params;
	bool m_cancelled;
};

#endif /* _PRESENTCARDVIEWCONTROLLER_H_ */
