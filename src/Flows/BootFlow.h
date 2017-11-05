/*
 * BootFlow.h
 *
 *  Created on: Feb 12, 2015
 *      Author: John K Gummadi
 */

#ifndef BOOTFLOW_H_
#define BOOTFLOW_H_

#include "BaseFlow.h"

namespace RefPayApp {

class BootFlow : public BaseFlow {
public:
	BootFlow();
	virtual ~BootFlow();
    virtual FlowReturn execute();
    void setDisplayOOB(bool dislay) { mDisplayOOB = dislay; }
    bool getDisplayOOB() { return mDisplayOOB; }
protected:

	void readCommSettings();
    void ConfigureOOB();
	bool LogonCurrentMerchant();

private:
	bool mDisplayOOB;
	bool mOOBEnabled;

};

} /* namespace RefPayApp */
#endif /* BOOTFLOW_H_ */
