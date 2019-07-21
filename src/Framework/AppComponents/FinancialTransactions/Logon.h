/*
 * Logon.h
 *
 *  Created on: Mar 31, 2015
 *      Author: Alex Paniutin
 */

#ifndef LOGON_H_
#define LOGON_H_

#include "Transaction.h"

namespace vfiafc
{

/*
 *
 */
class Logon: protected Transaction
{
public:
    Logon(const TransactionParams& params);
    virtual ~Logon();

    virtual bool execute(int& extendedError);

private:
    void prepareDataContainer();
    void processHostResponse();
};

} /* namespace vfiafc */
#endif /* LOGON_H_ */
