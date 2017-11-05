/*
 * SplashView.h
 *
 *  Created on: Jun 20, 2014
 *      Author: gssdev
 */

#ifndef SPLASHVIEW_H_
#define SPLASHVIEW_H_

#include "BaseView.h"
#include <string>

namespace presentation {

/**
* This class defines Splash view functionality, which will be used by the VCs to
* display SplashView HTML page.
*/
	class SplashView: public BaseView {
	public:

		/**
		 * class constructor
		 * Constructor calls the init()
		 */
		SplashView();

		/**
		 * class constructor
		 * @param[in,out] id - The view id.
		 * Constructor calls the init()
		 */
		SplashView(const std::string &id);

		/**
		 * class destructor
		 */
		virtual ~SplashView();

		/**
		 *	display a dialog
		 */
		virtual void show();

		/**
		 * This function sets the progress bar on the splashView html
		 * @param[in] progress - integer value of the progress
		 */
		void setProgress(int progress);

	private:
		void showAndWait();

		/**
		 *	The main place for basic view initialization
		 */
		void init();
		/**
		 * Based on Style and Facing selects the right html file to show
		 */
		void pickHTML();
	}; // class SplashView
} //presentation

#endif /* SPLASHVIEW_H_ */
