/*
 * File: AmountEntryViewController.h 
 * Creation Date: 04/10/2014
 * Author: Manoj Gupta
 *
 * Description: This VC is for handling the amount entry transactions on the 
 *              terminal.
 */

#ifndef _AMOUNTENTRYVIEWCONTROLLER_H_
#define _AMOUNTENTRYVIEWCONTROLLER_H_

#include "BViewController.h"
#include "Framework\Presentation\Views\TextInputView.h"


/**
 * The AmountEntry View Controller class provides user interface functionality for the App's amount entry screen
 * This class is derived from BViewController
 */
class AmountEntryViewController : public BViewController {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    AmountEntryViewController();

	/**
	 * class destructor
	 */
    virtual ~AmountEntryViewController();

    /**
     *      Gets the user entered amount
     *      @param[out] return amount as unsigned long long
     */
    unsigned long long getAmount() const;

    /**
     *      Sets the currency symbol
     *      @param[in] currencySymbol as string
     */
    void setCurrencySymbol(std::string currencySymbol);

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
    void setAmount(unsigned long long amount);

    /**
     *      Sets the max amount
     *      @param[in] amount as unsigned long long
     */
    void setMaxAmount(unsigned long long maxAmount);

    /**
     *      Sets the min amount
     *      @param[in] amount as unsigned long long
     */
    void setMinAmount(unsigned long long minAmount);

    /**
     *      Sets the max length
     *      @param[in] maxlength as short
     */
    void setMaxLength(short maxLength);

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
    unsigned long long amount;
    unsigned long long minAmount;
    unsigned long long maxAmount;
    static const std::string VIEW_ID;
    presentation::TextInputView* getCurrentView();
    static const int INPUT_FIELD_SIZE = 8;
};

#endif /* _AMOUNTENTRYVIEWCONTROLLER_H_ */
