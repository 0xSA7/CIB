/*
 * RefPayAppApplication.h
 *
 *  Created on: Feb 3, 2015
 *      Author: JustinR2 
 */

#ifndef RefPayAppAPPLICATION_H_
#define RefPayAppAPPLICATION_H_

#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\AppComponents\AppComponents.h"
#include <string>
#include <vector>
namespace vfiafc {

typedef enum {
	APP_SUCCESS = 0,
	APP_FAILURE = 1
} AppResult;
struct AppStrct{
	std::string BaseDir;
	std::string DispName;
	std::string FileName;
	int ID;
	int ismApp;
	std::string TMS_APPName;
	std::string TMS_TID;
    bool operator==(const AppStrct& obj)
    {
     return obj.FileName==this->FileName;
    }
};
class Application {
	public:
		Application();
		virtual ~Application();
		virtual AppResult onCreate() = 0;
		virtual AppResult onStart(bool firstLaunch) = 0;
		virtual AppResult onIdle() = 0;
		virtual AppResult onStop() = 0;
		virtual AppResult onDestroy() = 0;
		virtual std::string getAppTitle() = 0;
		virtual std::string getAppVer() = 0;

		void initAppComponents(std::string aBaseDir="");
		int getApplicationByIndex(AppStrct& aSelectedApp,int aPref=0);
		std::string getLastActiveApp();
		void setLastActiveApp(std::string aApp);

		void setLastWKState(int aState);
		void setLastTMSPartState(int aState);
		void setLastTMSINITState(int aState);
		int  getLastTMSINITState();
		void setLastSettlState(int aState);
		void setReportUpdateSuccessState(int aState);
		int getReportUpdateSuccessState();

		int getLastSettlState();
		void initADK();
		void initApps();
		config::IConfigProvider* getConfig() { return /*mConfigProvider;*/
			    AppComponents::getInstance()->getConfig(); }
		int switchApplication(std::string aBaseDir);
		void  getScannedApplications(std::vector<AppStrct>& aAppsList){
			aAppsList=mAppsList;
		}
		int  getApplicationsCount(){
			return mAppsList.size();
		}
		std::string getApplicationBaseDire(){
			return mBaseDir;
		}

		int getApplicationByFileName(std::string aApp_FileName,AppStrct& aApp);
	private:
		bool initComDaemon(int retries);
		bool initEMV();
		bool initEMVCTLS();
		bool initCurl();//--HSM--
		int initPM();
		int scanApps();
		int getApplications(std::vector<AppStrct>& aAppsList);

		std::vector<AppStrct> mAppsList;
		std::string mBaseDir;
	protected:
	//	config::IConfigProvider* mConfigProvider;
};

}

#endif /* RefPayAppAPPLICATION_H_ */
