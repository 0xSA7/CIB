/*
 * MainMenuVCr.h
 *
 *  Created on: 27 May 2019
 *      Author: Eid
 */

#ifndef SRC_PRESENTATION_CONTROLLERS_EDITCONFIG_H_
#define SRC_PRESENTATION_CONTROLLERS_EDITCONFIG_H_


#include "Framework/Presentation/Controllers/BViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "Framework/Core/Utilities/CommTree.h"
#include "Framework/Presentation/Views/ScrollListView.h"
#include <stack>
class EditConfig : public BViewController
{
public:
	EditConfig();
	~EditConfig();

	void setIsComm(int i);

	void displayTables();
	void displayTableRecords();
	void displayTableParamters();
	int getValue(int retCode, std::string & value);
    void editParm(std::string name, std::string parm, std::string level);
    std::string getConfig(std::string header, std::string value);


//comm
    std::vector<std::string> readTree(std::string path,bool readDB);
    friend int callback_types(void *data, const char *path, struct InfoReference *info);

    void displayCommTree(std::vector<std::string> menu);
    void editParm(std::string parm);
    std::string getConfig(std::string value);
protected:
	virtual int handleUIEvent(int retcode);
private:
	int isComm;
	const std::string EditConfigId;
	BaseView *m_EditConfigView;
	std::vector<std::string> list;
	std::string TableName;
	std::string TableRecord;
	std::string TableParamter;
//comm
	std::string fullPath;
	vdefc::ScrollListView *listView;
	std::string configurationBack;
	std::stack<std::string> comStack;
};




#endif /* SRC_PRESENTATION_CONTROLLERS_EDITCONFIG_H_ */
