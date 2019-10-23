/*
 * MainMenuVCr.h
 *
 *  Created on: 27 May 2019
 *      Author: Eid
 */

#ifndef SRC_PRESENTATION_CONTROLLERS_MAINMENUVC_H_
#define SRC_PRESENTATION_CONTROLLERS_MAINMENUVC_H_


#include "Framework/Presentation/Controllers/BViewController.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework/Presentation/Views/ScrollListView.h"
class MainMenuVC : public BViewController
{
public:
	MainMenuVC();
	virtual ~MainMenuVC();
	virtual void init();
protected:
	virtual int handleUIEvent(int retcode);
private:

	std::string getDateTime( std::string value,std::string header);
	int CheckWorkingKey();
	bool checkPassword(common::TransactionType trx);
	std::string getPassword();
	const std::string MainMenuId;
	BaseView *m_MainMenuView;
	int backTrx;
	vdefc::ScrollListView *listView;
};




#endif /* SRC_PRESENTATION_CONTROLLERS_MAINMENUVCR_H_ */
