/*
 * ScreenSaverView.h
 *
 *  Created on: Mar 16, 2015
 *      Author: t_manojg1
 */

#ifndef SCREENSAVERVIEW_H_
#define SCREENSAVERVIEW_H_

#include <string>
#include <map>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic
{

typedef enum
{
	// Image ID for Remove card
	ScreenSaverViewVerifone = 0,
	ScreenSaverViewInvalid = -1
} ScreenSaverViewType;

namespace ScreenSaverViewNS
{
	const std::string viewHtml = "ScreenSaverView.html";
	const std::string scrImageName = "image_name";
}

/**
* This class defines ScreenSaver view functionality, which will be used by the VCs to
* display ScreenSaverView HTML page.
*/
class ScreenSaverView: public BaseView
{
public:

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * @param[in] type - ScreenSaverViewType.
	 * Constructor calls the init()
	 */
	ScreenSaverView(const std::string &id, ScreenSaverViewType type);

	/**
	 * class destructor
	 */
	virtual ~ScreenSaverView();

private:
	/**
	 * @brief the main place for basic view initialization
	 */
	void init();
	ScreenSaverViewType imageType;
	//static std::map<ScreenSaverViewType, std::string> imageMap;
	//static std::map<ScreenSaverViewType, std::string> InitializeImageMap();

};

}

#endif /* IMAGEVIEW_H_ */
