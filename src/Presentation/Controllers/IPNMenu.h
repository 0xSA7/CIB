/*
 * IPNMenu.h
 *
 *  Created on: 3 Jul 2024
 *      Author: MKK
 */

#ifndef SRC_PRESENTATION_CONTROLLERS_IPNMENU_H_
#define SRC_PRESENTATION_CONTROLLERS_IPNMENU_H_


#include "Framework/Presentation/Controllers/BViewController.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework/Presentation/Views/ScrollListView.h"
class IPNMenu : public BViewController
{
public:
	IPNMenu();
	virtual void init();
protected:
	virtual int handleUIEvent(int retcode);
private:

	const std::string IPNMenuId;
	BaseView *m_IPNMenuView;
};




#endif /* SRC_PRESENTATION_CONTROLLERS_MAINMENUVCR_H_ */
