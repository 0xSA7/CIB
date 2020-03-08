/*
 * UPGDetails.h
 *
 *  Created on: Sep 19, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FLOWS_UPGDETAILS_H_
#define SRC_FLOWS_UPGDETAILS_H_

#include "BaseFlow.h"

namespace RefPayApp {

class UPGDetails: public BaseFlow {
public:
	UPGDetails();
	virtual ~UPGDetails();

	virtual FlowReturn execute();

private:
	int PrintTrxDetails(transaction::GenericDataContainer& aDataContainer);

	int PrintHeader(transaction::GenericDataContainer& aDataContainer);
	int PrintDetailedRprt();
};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_UPGDETAILS_H_ */
