/*
 * RefPayAppApplication.h
 *
 *  Created on: Feb 3, 2015
 *      Author: JustinR2 
 */

#ifndef RefPayAppAPPLICATION_H_
#define RefPayAppAPPLICATION_H_

#include "Framework\AppComponents\Config\IConfigProvider.h"
#include <string>

namespace vfiafc {

typedef enum {
	APP_SUCCESS = 0,
	APP_FAILURE = 1
} AppResult;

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

		void initAppComponents();
		void initADK();
		config::IConfigProvider* getConfig() { return mConfigProvider; }

	private:
		bool initComDaemon(int retries);
		bool initEMV();
		bool initEMVCTLS();

	protected:
		config::IConfigProvider* mConfigProvider;
};

}

#endif /* RefPayAppAPPLICATION_H_ */
