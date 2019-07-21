/*
 * MsrCardTransaction.h
 *
 *  Created on: May 16, 2014
 *      Author: KasiN1
 */

#ifndef NO_CARD

#ifndef MSRCARDTRANSACTION_H_
#define MSRCARDTRANSACTION_H_

#include "Card.h"
#include "CardTags.h"

namespace card
{

class MsrCardTransaction: public ICard
{
public:
    MsrCardTransaction();
    virtual ~MsrCardTransaction();

    virtual _CardEntryMode getCardKind() { return MSR; }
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
};

} /* namespace Card */

#endif /* MSRCARDTRANSACTION_H_ */

#endif
