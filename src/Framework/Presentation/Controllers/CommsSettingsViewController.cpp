/*
 * CommsSettingsViewController.cpp
 *
 *  Created on: 30-Apr-2014
 *      Author: vinnoth_k1
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include <typeinfo>
#include <log/liblog.h>
#include <html/gui.h>
#include <com/libcom.h>

#include "CommsSettingsViewController.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\Views\ButtonsView.h"
#include "Framework\Presentation\Views\InputView.h"

#include "Framework\AppComponents\AppComponents.h"

CommsSettingsViewController::CommsSettingsViewController() : OutOfBoxViewController(true) {

}

CommsSettingsViewController::~CommsSettingsViewController() {


}

void CommsSettingsViewController::init() {

	initSelectComms();
	setActiveViewByName(SelectCommsViewId);
	initEthernetSettings();

	this->eventMask = EVENT_USER;
}
