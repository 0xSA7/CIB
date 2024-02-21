
#ifndef _SELECTCURRENCYVIEWCONTROLLER_H
#define _SELECTCURRENCYVIEWCONTROLLER_H

#include "BViewController.h"
#include "Framework\Presentation\Views\Common4Views.h"

namespace generic
{

/**
 * The GridYesNo View Controller class provides user interface functionality for the App's screen using GridYesNo View
 * This class is derived from BViewController
 */
class SelectCurrencyViewController: public BViewController
{
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	SelectCurrencyViewController();

	/**
	 * class destructor
	 */
    virtual ~SelectCurrencyViewController();

    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     * init() is called from the constructor
     */
    void init();

    /**
     *      Sets the title in the HTML
     *      @param[in] title as string
     */
	void setTitle(const std::string &header);

    /**
     *      Sets the header in the HTML
     *      @param[in] header as string
     */
    void setHeader(const std::string &header);

    void setPositiveCaption(const std::string &pos);
    void setNegativeCaption(const std::string &neg);


	std::string getData() { return m_strData; }

	void addKeyValue(const std::string &key, const std::string &value);

	void addLocalFlag(const std::string& localFlag);
	void addForeignFlag(const std::string& foreignFlag);


	void addExchangeRate(const std::string& exchangeRate);
	void addMargin(const std::string& margin);

	void addLocalAmount(const std::string& localAmount);
	void addForeignAmount(const std::string& foreignAmount);

 protected:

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

	BaseView *view;

	std::string m_strData;
};

} // namespace
#endif /* _GRIDYESNOVIEWCONTROLLER_H */
