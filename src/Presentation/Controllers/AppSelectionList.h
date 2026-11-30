/*
 * AppSelectionList.h
 *
 *  Created on: Nov 20, 2019
 *      Author: Lenovo
 */

#ifndef SRC_PRESENTATION_CONTROLLERS_APPSELECTIONLIST_H_
#define SRC_PRESENTATION_CONTROLLERS_APPSELECTIONLIST_H_

#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"

#include "RefPayAppApp.h"
namespace vfiafc
{

	class AppSelectionList : public BViewController
	{
	public:
		AppSelectionList();
		~AppSelectionList();
		AppStrct getSelectedApp();

	protected:
		virtual int handleUIEvent(int retcode);
		virtual void preExecute();

	private:
		AppStrct mSelecctedApp;
		std::vector<AppStrct> mAvailableApps;

		const std::string AppSelectionListId;
		BaseView *m_AppSelectionListView;
	};

} /* namespace vfiafc */

#endif /* SRC_PRESENTATION_CONTROLLERS_APPSELECTIONLIST_H_ */
