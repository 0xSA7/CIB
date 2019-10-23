/*
 * ManualCardTransaction.h
 *
 *  Created on: Jun 24, 2019
 *      Author: Lenovo
 */

#ifndef NO_CARD
#ifndef SRC_FRAMEWORK_CORE_CARD_MANUALCARDTRANSACTION_H_
#define SRC_FRAMEWORK_CORE_CARD_MANUALCARDTRANSACTION_H_

#include "Card.h"
#include "CardTags.h"

namespace card
{

class ManualCardTransaction: public card::ICard {
public:
	ManualCardTransaction();
	virtual ~ManualCardTransaction();

    virtual _CardEntryMode getCardKind() { return MANUAL; }
    virtual int InitSession();
    virtual int CloseSession();

    virtual int StartCardTransaction();
    virtual int ContinueCardTransaction();
    virtual int CompleteCardTransaction();
    virtual int ExcuteCardTransaction(int transactionId, unsigned char *inData, unsigned short inDataSize,
            unsigned char *outData, unsigned short & outDataSize);
    virtual int CheckCard();

    virtual void waitForCardPresent() {};
private:
    int GetOnlinePin();
    int GetPANFromUser();
    int GetEXPFromUser();
    int GetCVVFromUser();
};
}

#endif /* SRC_FRAMEWORK_CORE_CARD_MANUALCARDTRANSACTION_H_ */

#endif
