/*
 * RMGeolocation.h
 *
 *  Created on: Oct 25, 2020
 *      Author: Lenovo
 */

#ifndef SRC_FLOWS_RMGEOLOCATION_H_
#define SRC_FLOWS_RMGEOLOCATION_H_

#include <Flows/BaseFlow.h>

namespace RefPayApp {

class RM_Geolocation: public BaseFlow {
public:
	RM_Geolocation();
	virtual ~RM_Geolocation();
	virtual FlowReturn execute();
private:

};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_RMGEOLOCATION_H_ */
