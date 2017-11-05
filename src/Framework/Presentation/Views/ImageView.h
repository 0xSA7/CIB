/*
 * ImageView.h
 *
 *  Created on: Mar 16, 2015
 *      Author: t_manojg1
 */

#ifndef IMAGEVIEW_H_
#define IMAGEVIEW_H_

#include <string>
#include <map>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic
{

typedef enum
{
	// Image ID for Remove card
	ImageViewRemoveCard = 0,
	ImageViewInvalid = -1
} ImageViewType;

namespace ImageViewNS
{
	const std::string viewHtml = "ImageView.html";
	const std::string imageName = "image_name";
}

/**
* This class defines Image View functionality, which will be used by the VCs to
* display ImageView HTML page.
*/
class ImageView: public BaseView
{
public:

	/**
	 * class constructor
	 * @param[in,out] id - The view id
	 * @param[in] type - ImageViewType
	 * Constructor calls the init()
	 */
	ImageView(const std::string &id, ImageViewType type);

    /**
     * class destructor
     */
	virtual ~ImageView();

private:
	/**
	 * @brief the main place for basic view initialization
	 */
	void init();
	ImageViewType imageType;
    // singleton should be used instead. Danger to crash before main
	//static std::map<ImageViewType, std::string> imageMap;
	//static std::map<ImageViewType, std::string> InitializeImageMap();

};

}

#endif /* IMAGEVIEW_H_ */
