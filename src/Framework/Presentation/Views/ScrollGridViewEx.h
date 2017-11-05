#ifndef PAGINATEDDESCVIEW_H_
#define PAGINATEDDESCVIEW_H_

#include "ButtonsView.h"
#include "KeyValDescButton.h"


namespace vdefc {

/**
* This class defines ScrollGridViewEx view functionality, which will be used by the VCs to
* display ScrollGridViewEx HTML page.
*/
class ScrollGridViewEx : public generic::ButtonsView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    ScrollGridViewEx();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    ScrollGridViewEx(const std::string &id);

    /**
     * class destructor
     */
    virtual ~ScrollGridViewEx();

    /**
     * This function allows the user to add a button
     * @param[in] button - KeyValDescButton
     */
	void addButton(const KeyValDescButton &button);

protected:
	void init();
	virtual void preparePage();

private:

};

}

#endif /* PAGINATEDDESCVIEW_H_ */
