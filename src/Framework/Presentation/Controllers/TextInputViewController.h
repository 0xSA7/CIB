
#ifndef _TEXTINPUTVIEWCONTROLLER_H
#define _TEXTINPUTVIEWCONTROLLER_H

#include "BViewController.h"
#include "Framework\Presentation\Views\Common4Views.h"
#include "Framework\Presentation\Views\TextInputView.h"

namespace generic
{

/**
 * The TextInput View Controller class provides user interface functionality for the App's screen using TextInput View
 * This class is derived from BViewController
 */
class TextInputViewController: public BViewController
{
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	TextInputViewController();

	/**
	 * The destructor of the VC class, made virtual so that if any specific
     * cleanup operations that need to be performed can be overridden.
	 */
    virtual ~TextInputViewController();

	/** Function to initialize the VC. This should include the steps to setup
	 * data required to manipulated by the VC.
	 */
    void init();

    /**
     *      Sets the title in the AlertMessageView HTML
     *      @param[in] title as string
     */
	void setTitle(const std::string &header);

	void setInputMaxVal(const std::string aMaxVal);

	void setInputMinVal( std::string aMinVal);
	void splitInputData( std::string aData,std::vector<std::string> &aSplittedData);
	void setInputMaxlength(const int aMaxLen);
	void setInputMinlength(const int aMinLen);

    /**
     *      Sets the header in the AlertMessageView HTML
     *      @param[in] header as string
     */
    void setHeader(const std::string &header);

    /**
     * Gets data from the input box
     * @param[out] returns the input data as string
     */
	std::string getData() { return m_strData; }
	void setData(std::string data);
	void setInputType(presentation::INPUT_ALLOWED_DATA_TYPES type);
	void setInputFormat(std::string aFormat){
		m_strFrmt=aFormat;
	}
 protected:

    /**
     * is called from execute when any event is returned from getEvent
     * @param[in] event id started with EVENT_. The single event is passed
     */
    virtual int handleUIEvent(int retcode);

    /**
     * funtcion is called whenever EVENT_TIMER is received and the timer is for this object.
     * @param[in] takes a timer handler as a timer identifier
     */
    virtual int handleTimerEvent(long timerId);


    /**
     * checks the updated input against its format
     * @param[in/out ] aInputUpdate: the user input data and the newly formatted value if needed
     * @return true/false if view refresh is needed or not.
     */
    bool checkInputUpdate(std::string &aInputUpdate);
    bool isInRange(std::string &aInputData);
    bool deformatInputData(std::string &aInputUpdate);

    int cmpSplittedData(std::vector<std::string> &aSplittedInputData_1,std::vector<std::string> &aSplittedInputData_2);
    /**
     * format the input against its format
     * @param[in/out ] aInputUpdate: deformatted input data and the newly formatted value if needed
     * @return true/false for valid/invalid input data.
     */
    bool formatInputData(std::string &aInputUpdate);
    void preExecute();
    void postExecute();
	BaseView *view;


	int mOrigUpdateEventProp;
	std::string m_strData;
	std::string m_strFrmt;
	unsigned int m_minInputLen;
	std::vector<std::string> m_MaxVal;
	std::vector<std::string> m_MinVal;
};

} // namespace
#endif /* _TEXTINPUTVIEWCONTROLLER_H */
