/*
 * ImageButton.cpp
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#include "ImageButton.h"
#include "Framework\Core\Utilities\string_utils.h"

namespace generic
{

ImageButton::ImageButton()
{

}

ImageButton::ImageButton(const std::string &imgFileName, const std::string &caption, int retcode)
: Button(caption, retcode)
{
    this->ImgFileName = imgFileName;
}

ImageButton::ImageButton(const ImageButtonIds &imgId, const std::string &caption, int retcode)
: Button(caption, retcode)
{
    switch (imgId)
    {
        case ImageButtonIdSavings:
        {
            this->ImgFileName = "eftpos-SAV";
            break;
        }
        case ImageButtonIdCheck:
        {
            this->ImgFileName = "eftpos-CHQ";
            break;
        }
        case ImageButtonIdVisa:
        {
            this->ImgFileName = "visa";
            break;
        }
    }
}

ImageButton::~ImageButton()
{
    // TODO Auto-generated destructor stub
}

}
