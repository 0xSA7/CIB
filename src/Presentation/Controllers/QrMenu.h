/*
 * QrMenu.h
 *
 *  Created on: 14 Dec 2020
 *      Author: Emad
 */

#ifndef SRC_PRESENTATION_CONTROLLERS_QRMENU_H_
#define SRC_PRESENTATION_CONTROLLERS_QRMENU_H_


#include "Framework/Presentation/Controllers/BViewController.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework/Presentation/Views/ScrollListView.h"
class QrMenu : public BViewController
{
public:
	QrMenu();
	virtual ~QrMenu();
	virtual void init();
protected:
	virtual int handleUIEvent(int retcode);
private:

	const std::string QrMenuId;
	BaseView *m_QrMenuView;
};




#endif /* SRC_PRESENTATION_CONTROLLERS_MAINMENUVCR_H_ */
