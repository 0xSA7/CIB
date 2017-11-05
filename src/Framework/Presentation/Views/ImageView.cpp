/*
 * ImageView.cpp
 *
 *  Created on: Mar 16, 2015
 *      Author: t_manojg1
 */

#include "ImageView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"

namespace generic
{

using namespace ImageViewNS;

//std::map<ImageViewType, std::string> ImageView::imageMap = ImageView::InitializeImageMap();

ImageView::ImageView(const std::string &id, ImageViewType type)
 :BaseView(id, "")
{
	this->imageType = type;
    init();
}

//std::map<ImageViewType, std::string> ImageView::InitializeImageMap()
//{
//	// Set the variable for image name in html
//	imageMap[ImageViewRemoveCard] = "removecard.gif";
//
//	// Add additional images to be supported by the view in this function
//
//	return imageMap;
//}

ImageView::~ImageView()
{
}

void ImageView::init()
{
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;

 	//setHtmlVariables(imageName, imageMap[imageType]);
}

}
