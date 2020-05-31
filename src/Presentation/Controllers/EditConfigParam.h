/*
 * EditCinfigParam.h
 *
 *  Created on: Nov 9, 2019
 *      Author: Lenovo
 */

#ifndef SRC_PRESENTATION_CONTROLLERS_EDITCONFIGPARAM_H_
#define SRC_PRESENTATION_CONTROLLERS_EDITCONFIGPARAM_H_

#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
namespace vfiafc {

class EditConfigParam {
public:
	EditConfigParam(std::string aParamName="");
	virtual ~EditConfigParam();
	void execute();
private:

	int getParamName(std::string& ,std::string& ,std::string& aRowId,bool& aIsComm);
	int editParamValue(std::string aParamName,std::string aDBParamName,std::string aRowId,bool aIsComm);

	std::string m_ParamName;
};
class EditConfigParamList: public BViewController
{
public:
	EditConfigParamList();
	~EditConfigParamList();


protected:

	int displayRecords();
	int displayTables();
	virtual int handleUIEvent(int retcode);
	   virtual void preExecute();
private:
	int isComm;
	const std::string EditConfigListId;
	BaseView *m_EditConfigListView;
	std::vector<std::string> list;
//comm
	std::string fullPath;
	std::string m_CurrentSectionName;
};

} /* namespace vfiafc */

#endif /* SRC_PRESENTATION_CONTROLLERS_EDITCONFIGPARAM_H_ */
