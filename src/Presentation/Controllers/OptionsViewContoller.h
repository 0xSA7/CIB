	/*
 * OptionsViewContoller.h
 *
 *  Created on: Apr 8, 2014
 *      Author: gssdev
 */

#ifndef OPTIONSVIEWCONTOLLER_H_
#define OPTIONSVIEWCONTOLLER_H_

#include "Framework\Presentation\Controllers\FlatMenuVC.h"


namespace RefPayApp {

class OptionsViewContoller : public generic::FlatMenuVC {

public:
	OptionsViewContoller();
	virtual ~OptionsViewContoller();

protected:
	void init();
};

} /* namespace RefPayApp */

#endif /* OPTIONSVIEWCONTOLLER_H_ */
