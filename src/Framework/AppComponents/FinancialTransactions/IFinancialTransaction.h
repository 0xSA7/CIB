/*
 * IFinancial.h
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#ifndef IFINANCIAL_TRANSACTION_H_
#define IFINANCIAL_TRANSACTION_H_

class IFinancialTransaction {
public:
	virtual bool execute(int& extendedError) = 0;
};


#endif /* IFINANCIAL_TRANSACTION_H_ */
