/*
 * ImageButton.h
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#ifndef IMAGEBUTTON_H_
#define IMAGEBUTTON_H_

#include <string>
#include "Button.h"

namespace generic
{

typedef enum
{
    ImageButtonIdSavings,
    ImageButtonIdCheck,
    ImageButtonIdVisa
} ImageButtonIds;

/**
* This class defines ImageButton functionality, which will be used by the VCs to
* display relevant HTML page.
*/
class ImageButton : public Button
{
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    ImageButton();

    /**
     * class destructor
     */
    virtual ~ImageButton();

    /**
     *	This function adds a image button
     *	@param[in] imgFileName as string
     *	@param[in] caption as string
     *	@param[in] retcode as integer - The result of the dialog
     */
    ImageButton(const std::string &imgFileName, const std::string &caption, int retcode);

    /** Overloaded function: Just using ImageButtonIds for imgId  */
    ImageButton(const ImageButtonIds &imgId, const std::string &caption, int retcode);

    std::string ImgFileName;
};

}

#endif /* IMAGEBUTTON_H_ */
