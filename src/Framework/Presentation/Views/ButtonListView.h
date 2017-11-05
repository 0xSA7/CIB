/*
 * ButtonListView.h
 *
 *  Created on: Mar 12, 2015
 *
 */
#ifndef ButtonListView_H_
#define ButtonListView_H_

#include <string>
#include <list>
#include "BaseView.h"
#include "Button.h"
#include "ImageButton.h"
#include "KeyValueButton.h"
#include "Framework\Presentation\Views\UIControls\FlatMenuButton.h"


namespace presentation {
/**
 * Limited Buttons View Style
 */
enum LimitedButtonsViewStyle {
    UNDEFINED_BUTTONS_STYLE = 0,    //  Screens
                                    //
    PAGINATED_LIST_STYLE,           // 12   13-14 (filtered)
    LIMITED_TILE_STYLE,             // 8
    PAGINATED_TILE_STYLE,           // 15   16-17 (filtered)
    PAGINATED_GRID_STYLE,           // 18
    LIMITED_IMAGE_LIST_STYLE,       //      38
    LIMITED_LIST_WBTTN_STYLE,       // 7
    LIMITED_TILE_WBTTN_STYLE,       //      39
    LIMITED_TILE_WBTTN_DBL_STYLE,   // 9
    PAGINATED_KEY_VALUE_BTTN_LIST,   //      19
    FLAT_MENU_STYLE,                 //

    MAX_BUTTONS_STYLE
};





	class ButtonListView: public BaseView {
	public:
		ButtonListView();
		ButtonListView(const std::string &id);
		virtual ~ButtonListView();

		void setStyle(LimitedButtonsViewStyle style);
		void setFacing(generic::FacingType facing);

		void setNextPageRetcode(int retcode);
		void setPrevPageRetcode(int retcode);
		void setExtraButtonCaption(const std::string &caption);
		void setExtraButtonRetcode(int retcode);
		void setExtraButtonStyle(generic::ButtonStyle style);

		void addButton(const generic::Button &button);
		void addButton(const generic::ImageButton &button);
		void cleanButtonsList();

		// temporary switch to a new controls style
		void useUIControls();
		void addUIButtonToList(generic::FlatMenuButton *control);
		void clearUIButtonsList();

		std::list<generic::FlatMenuButton*> getVisibleUIButtons();

	protected:
		std::list<generic::Button *> buttons;
		int style;
		int facing;

		virtual void preparePage();

		virtual void setEnterRetcode(int retcode) {}


	private:
		void init();
		void pickHtml();
		void prepareButtonsList();

        virtual bool isNextPageAvailable();
        virtual bool isPrevPageAvailable();

		// this contains only uiConrols for dynamic list
		std::list<generic::FlatMenuButton*> uiButtonsList;

		// special trigger that forces to use UIControls from uiButtonsList
		bool useNewControlsProcessing;


	}; // class ButtonListView
} //presentation

#endif /* ButtonListView_H_ */
