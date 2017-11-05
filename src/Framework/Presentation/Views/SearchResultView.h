#ifndef SEARCHRESULTVIEW_H_
#define SEARCHRESULTVIEW_H_

#include "ButtonsView.h"
#include "Framework\Presentation\Views\UIControls\FlatMenuButton.h"


namespace vdefc {

	using namespace generic;

/**
* This class defines SearchResult view functionality, which will be used by the VCs to
* display SearchResultView HTML page.
*/
class SearchResultView: public ButtonsView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    SearchResultView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    SearchResultView(const std::string &id);

	/**
	 * class destructor
	 */
    virtual ~SearchResultView();

    //TODO: Need to research more on the functionality
	void addUIButtonToList(FlatMenuButton *control);
	//TODO: Need to research more on the functionality
	void clearUIButtonsList();
	//TODO: Need to research more on the functionality
	std::list<FlatMenuButton*> getVisibleUIButtons();

protected:
	void init();
	virtual void preparePage();

    virtual bool isNextPageAvailable();
    virtual bool isPrevPageAvailable();

private:
	std::list<FlatMenuButton*> uiButtonsList;

};

}

#endif /* SEARCHRESULTVIEW_H_ */
