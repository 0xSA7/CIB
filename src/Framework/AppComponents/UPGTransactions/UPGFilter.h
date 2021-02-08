/*
 * UPGFilter.h
 *
 *  Created on: Jan 31, 2021
 *      Author: Emad
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGFilter_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGFilter_H_

#include "UPGTransaction.h"

namespace vfiafc {

class UPGFilter: public vfiafc::UPGTransaction {
public:
	UPGFilter(transaction::GenericDataContainer * dataContainer);
	virtual ~UPGFilter();
	virtual bool execute(int& extendedError);
	void PrintCopy();
	void commit();
};

} /* namespace vfiafc */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGFilter_H_ */
