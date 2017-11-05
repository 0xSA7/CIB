#ifndef PAGINATEDLISTVIEW_H_
#define PAGINATEDLISTVIEW_H_

#include "ButtonsView.h"


namespace vdefc {

/**
* This class defines ScrollList view functionality, which will be used by the VCs to
* display ScrollListView HTML page.
*/
class ScrollListView : public generic::ButtonsView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    ScrollListView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    ScrollListView(const std::string &id);

	/**
	 * class destructor
	 */
    virtual ~ScrollListView();


protected:

	void init();
private:

};

}

#endif /* PAGINATEDLISTVIEW_H_ */
