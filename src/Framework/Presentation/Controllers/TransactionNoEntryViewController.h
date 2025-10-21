/*
 * TransactionNoEntryViewController.h
 *
 *  Created on: Jul 15, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_TRANSACTIONNOENTRYVIEWCONTROLLER_H_
#define SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_TRANSACTIONNOENTRYVIEWCONTROLLER_H_

#include "BViewController.h"
#include "Framework\Presentation\Views\TextInputView.h"


class TransactionNoEntryViewController:  public BViewController {
public:
	TransactionNoEntryViewController();
	virtual ~TransactionNoEntryViewController();


	 /**
	 *      Gets the user entered amount
	 *      @param[out] return amount as unsigned long long
	 */
	std::string getTransactionNo() const;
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
	*      Sets the amount
	*      @param[in] amount as unsigned long long
	*/
   void setTransactionNo(unsigned long long amount);


   /**
    *      Sets the max length
    *      @param[in] maxlength as short
    */
   void setMaxLength();

protected:

	 /**
	 * This function is a virtual function, to be implemented by the ViewControllers.
	 * The handleUIEvent gets called when a EVENT_USER is received (e.g.: User presses a button, etc.,)
	 * @param[in]  retcode - The result of the dialog. Typically an ID of a button.
	 * @return The implementing class should return ContinueExecution or TerminateExecution.
	 * The execute() function will return if you return TerminateExecution.
	 */
    virtual int handleUIEvent(int returnCode);

    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     * init() is called from the constructor
     */
    virtual void init();

private:

    std::string title;
    std::string mTransactionNo;
    static const std::string VIEW_ID;
    presentation::TextInputView* getCurrentView();
    static const int INPUT_FIELD_SIZE = 12;


};


#endif /* SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_TRANSACTIONNOENTRYVIEWCONTROLLER_H_ */
