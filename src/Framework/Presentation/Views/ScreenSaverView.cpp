/*
 * ScreenSaverView.cpp
 *
 *  Created on: Mar 16, 2015
 *      Author: t_manojg1
 */

#include "ScreenSaverView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"

namespace generic
{

using namespace ScreenSaverViewNS;

//std::map<ScreenSaverViewType, std::string> ScreenSaverView::imageMap = ScreenSaverView::InitializeImageMap();

ScreenSaverView::ScreenSaverView(const std::string &id, ScreenSaverViewType type)
 :BaseView(id, "")
{
	this->imageType = type;
    init();
}

//std::map<ScreenSaverViewType, std::string> ScreenSaverView::InitializeImageMap()
//{
//	// Set the variable for image name in html
//	imageMap[ScreenSaverViewVerifone] = "removecard.gif";
//
//	// Add additional images to be supported by the view in this function
//
//	return imageMap;
//}

ScreenSaverView::~ScreenSaverView()
{
}

void ScreenSaverView::init()
{
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;

 	//setHtmlVariables(scrImageName, imageMap[imageType]);
}

}
