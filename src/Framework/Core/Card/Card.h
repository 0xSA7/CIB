/*
 * iCard.h
 *
 *  Created on: May 14, 2014
 *      Author: kasin1
 */

#ifndef ICARD_H_
#define ICARD_H_

#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Core\Shared\AppException.h"
#include "CardError.h"
#include "sys/types.h"

namespace card
{

#ifndef EMV_PIN
#define EMV_PIN 0x0A
#endif

#ifndef POST_PROC_PIN
#define POST_PROC_PIN 0x0B
#endif

#define TRACK2_FIELD_SEPARATOR "="
#define TRACK2_DATA_MAX_LENGTH 41
#define TRACK1_DATA_MAX_LENGTH 81

// CARD PROCESS OPTION
#define VALIDATE_LUHN 1
#define VALIDATE_SERVICE_CODE 2
#define VALIDATE_EXPIRY_DATE 4
#define VALIDATE_CARD_TABLE 8
#define VALIDATE_MANDATE_TRACK1 16
#define VALIDATE_MANDATE_TRACK2 32

#define RID_VISA    "\xA0\x00\x00\x00\x03"
#define RID_MASTER  "\xA0\x00\x00\x00\x04"
#define RID_AMEX    "\xA0\x00\x00\x00\x25"
#define RID_EPAL    "\xA0\x00\x00\x03\x84"

#define EPAL_SAVING_PIX 0x10
#define EPAL_CHEQUE_PIX 0X20

struct PinParams
{
    std::string PinHtmlName;
    std::string CurrencySymbol;
	int PinEntryTimeout;
    int MinPINLength;
    int MaxPINLength;
    u_char HostId;
    u_char EHPFlags;
    bool PinBypassEnabled;
};

class ICard
{
public:

    typedef enum _CardEntryMode
    {
        CARD_TECH_UNDEFINED = 0,
        MANUAL = 1,
        MSR = 2,
        CONTACT = 4,
        CTLS = 8,
        POS_MSR = 16,
        POS_MANUAL = 32,
		INSTAPAY = 64
    }CardEntryMode;

    typedef enum _ManualEntryType
    {
    	CUSTOMER = 0,
    	MAIL,
    	PHONE,
    	ECS,
    	ECN,
    	RCUR,
    	UNSPECIFY
    }ManualEntryType;

    typedef enum _CardCvvBypassReason
    {
        CVV_REASON_UNDEFINED = 100,
        CVV_NOT_PROVIDED,
        CVV_NOT_READABLE,
        CVV_NOT_ON_CARD,
    }CardCvvBypassReason;

    typedef enum
    {
        crInterchangeReserved0 = 0,
        crInternationalInterchange,
        crInternationalInterchangeWithChip,
        crInterchangeReserved3,
        crInterchangeReserved4,
        crNationalInterchangeExceptBilateral,
        crNationalInterchangeExceptBilateralWithChip,
        crNoGeneralInterChangeExceptBilateral,
        crInterchangeReserved5,
        crInterchangeTest
    }CardServiceCodeTech;

    typedef enum
    {
        Gen_AC_Unknown = 0,
        First_Gen_AC,
        Second_Gen_AC
    }GenACProcessingType;

public:
    /**
     * The function gives you the type of "this" card
     * @return @_CardEntryMode
     */
    virtual _CardEntryMode getCardKind() = 0;
    virtual int InitSession() = 0;
    virtual int CloseSession() = 0;

    virtual int StartCardTransaction() = 0;
    virtual int ContinueCardTransaction() = 0;
    virtual int CompleteCardTransaction() = 0;
    virtual int ExcuteCardTransaction(int transactionId, unsigned char *inData, unsigned short inDataSize, unsigned char *outData, unsigned short & outDataSize) = 0;
    virtual int CheckCard() = 0;
    void SetCardPinParams(PinParams *pinParams)
    {
        this->m_PinParams = pinParams;
    }

    transaction::GenericDataContainer *GetCardContainer() const
    {
        return m_CardContainer;
    }

	void SetCardContainer(transaction::GenericDataContainer *m_CardContainer)
    {
    	if(m_CardContainer!=NULL)
    	{
    		this->m_CardContainer = m_CardContainer;
    	}
    }

    virtual void waitForCardPresent() = 0;
    /**
     * Demo function to set default values for pin entry procedure
     * In real app most likely all the values come from config
     */
    void demoPinParams()
    {
        m_PinParams = new PinParams();
        m_PinParams->PinBypassEnabled = true;
        m_PinParams->PinHtmlName.append((char*)"EnterOffPin.html");
        m_PinParams->HostId = 1;
        m_PinParams->EHPFlags = 0;
        m_PinParams->CurrencySymbol = "LE";
        m_PinParams->MinPINLength = 4;
        m_PinParams->MaxPINLength = 6;
        m_PinParams->PinEntryTimeout = 60;

    }

    // we need some basic data for communication with EMV
    void setTransacitonType(common::TransactionType type, const std::string &name)
    {
        if (m_CardContainer)
        {
            m_CardContainer->SetDataInt(TAG_TXN_TRN_TYPE, type);
            m_CardContainer->SetDataString(TAG_TXN_TRN_NAME, name);
        }
    }
    void setTransactionAmount(common::Amount &ttlAmount, common::Amount &cbAmount)
    {
        if (m_CardContainer)
        {
            m_CardContainer->SetDataAmount(TAG_TXN_TOTAL_AMT, ttlAmount);
            m_CardContainer->SetDataAmount(TAG_TXN_CASHBACK_AMT, cbAmount);
        }
    }

    virtual ~ICard() {};

protected:
    transaction::GenericDataContainer * m_CardContainer;
    PinParams *m_PinParams;
};
}





#endif /* ICARD_H_ */
