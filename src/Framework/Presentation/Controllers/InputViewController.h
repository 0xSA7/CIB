/*
 * File: InputViewController.h
 * Creation Date: 06/18/2014
 * Author: Manoj Gupta
 *
 * Description: This VC is for handling the input entry transactions on the
 *              terminal.
 */

#ifndef _INPUTVIEWCONTROLLER_H_
#define _INPUTVIEWCONTROLLER_H_

#include "BViewController.h"
#include "Framework\Presentation\Views\InputView.h"

namespace generic
{

/**
 * The Input View Controller class provides user interface functionality for the App's screen using Input View
 * This class is derived from BViewController
 */
    class InputViewController : public BViewController
    {
    public:

    	/**
    	 * class constructor
    	 * Constructor calls the init()
    	 */
        InputViewController();

        void setMaxSize(int inputSize);

        /**
         *      Sets the title in the HTML
         *      @param[in] title as string
         */
        void setTitle(const std::string &title);

        /**
         *      Sets the header in the HTML
         *      @param[in] header as string
         */
        void setHeader(const std::string &header);

        /**
         *      Sets the body message in the HTML
         *      @param[in] message as string
         */
        void setMessage(const std::string &message);

        /**
         *      Sets the positive button caption in the HTML
         *      @param[in] caption as string
         */
        void setPositiveButtonCaption(const std::string &caption);

        /**
         *      Sets the negative button caption in the HTML
         *      @param[in] caption as string
         */
        void setNegativeButtonCaption(const std::string &caption);

        /**
         *      Sets the input data type
         *      @param[in] type as INPUT_ALLOWED_DATA_TYPES
         */
        void setInputDataType(INPUT_ALLOWED_DATA_TYPES type);

        /**
         *      Sets the a placeholder in the input box
         *      @param[in] placeholder as string
         */
        void setPlaceholder(const std::string &placeholder);

        /**
         * This function handles view events appropriately
         * called whenever EVENT_USER is received. the return code is taken from getCurrentViewRetcode.
         * @param[in]  takes a retcode which is taken from current view by calling getCurrentViewRetcode
         * @param[out] returns a code from current view
         * @return returns ContinueExecution in case of continuing execution
         * 		   returns TerminateExecution in case of terminating execution
         * 		   returns returns a code from current view (list of common return codes defined in Common4Views.h)
         */
        virtual int handleUIEvent(int retcode);

        /**
         * Gets data from the input box
         * @param[out] returns the input data as string
         */
        std::string getData();

        void addKeyValue(const std::string &key, const std::string &value);

    	/**
    	 * class destructor
    	 */
        virtual ~InputViewController();

    protected:

        /**
         *      Sets the title in the HTML
         *      @param[in] title as string
         */
        virtual void init();

    private:
        std::string _val;
        const std::string viewID;
        InputView* getCurrentView();
    };
}
#endif /* _INPUTVIEWCONTROLLER_H_ */
