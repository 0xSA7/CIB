/*
 * This class defines the basic functionality for the Input View.
 * The input view can support multiple type of HTMLs based on the style provided
 * as input.
 */


#ifndef _PININPUTVIEW_H_
#define _PININPUTVIEW_H_

#include <string>
#include <vector>

#include "BaseView.h"
#include "Common4Views.h"

namespace presentation
{
enum PIN_INPUT_ALLOWED_DATA_TYPES
{
    PIN_INPUT,
};

/**
* This class defines PinInput view functionality, which will be used by the VCs to
* display PinInputView HTML page.
*/
class PinInputView : public BaseView
    {
    public:

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 */
	PinInputView();

		/**
		 * class constructor
		 * @param[in,out] id - The view id.
		 * Constructor calls the init()
		 */
	PinInputView(const std::string &id);

	/**
	 * class destructor
	 */
	virtual ~PinInputView();

    /**
     *      Sets the minimum size of input in the View HTML
     *      @param[in] inpSize as integer
     */
	void setMinSize(int size);

    /**
     *      Sets the maximum size of input in the View HTML
     *      @param[in] inpSize as integer
     */
	void setMaxSize(int inpSize);

protected:
	void pickHtml();

private:
	static const std::string VAR_HEADER_TITLE;

	static const std::string VAR_BODY_HEADER;
	static const std::string VAR_BODY_MESSAGE;
	static const std::string VAR_MIN_PIN_LENGTH;
	static const std::string VAR_MAX_PIN_LENGTH;
	static const std::string VAR_POSITIVE_BUTTON_NAME;
	static const std::string VAR_POSITIVE_BUTTON_RETCODE;
	static const std::string VAR_NEGATIVE_BUTTON_NAME;
	static const std::string VAR_NEGATIVE_BUTTON_RETCODE;
	static const std::string VAR_BACK_BUTTON_RETCODE;
	static const std::string VAR_CANCEL_BUTTON_RETCODE;
	static const std::string VAR_CLEAR_BUTTON_RETCODE;
	static const std::string VAR_INPUT_TYPE;
	static const std::string VAR_INPUT_ALLOWED_CHARS;
	static const std::string VAR_INPUT_SIZE;
	static const std::string INPUT_VALUE_NAME;
	static const std::string VAR_INPUT_RETCODE;

	void viewInit();

};
}
#endif /* _PININPUTVIEW_H_ */
