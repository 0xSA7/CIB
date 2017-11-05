/*
 * OptionsViewContoller.cpp
 *
 *  Created on: Apr 8, 2014
 *      Author: gssdev
 */

#include "OptionsViewContoller.h"
#include "Framework\Core\Shared\Common.h"



namespace RefPayApp {

OptionsViewContoller::OptionsViewContoller() {
	init();
}

OptionsViewContoller::~OptionsViewContoller() {
	;
}

void OptionsViewContoller::init() {

	addFlatMenuItem("About", "1", common::ABOUT);
	addFlatMenuItem("Reset Terminal", "2", common::RESET_TERMINAL);
	addFlatMenuItem("Communication Settings", "3", common::COMMS_SETTINGS);
	addFlatMenuItem("Refund", "4", common::REFUND);
	addFlatMenuItem("Logon", "5", common::LOGON);
	addFlatMenuItem("Upload Advice", "6", common::UPLOAD_ADVICE);
	addFlatMenuItem("Settlement", "7", common::MANUAL_SETTLEMENT);
	addFlatMenuItem("Clear Batch", "8", common::CLEAR_BATCH);

}


} /* namespace RefPayApp */
