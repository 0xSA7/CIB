#ifndef SEARCHVIEW_H_
#define SEARCHVIEW_H_

#include "ButtonsView.h"


namespace vdefc {

/**
* This class defines Search view functionality, which will be used by the VCs to
* display SearchView HTML page.
*/
class SearchView: public generic::ButtonsView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    SearchView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    SearchView(const std::string &id);

	/**
	 * class destructor
	 */
    virtual ~SearchView();


protected:

	void init();
private:

};

}

#endif /* SEARCHVIEW_H_ */
