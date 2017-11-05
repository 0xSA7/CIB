
#include "SearchResultView.h"
#include <log/liblog.h>

namespace vdefc
{
	const std::string ScrHTML = "SearchResultView.html";         // 12

	SearchResultView::SearchResultView()
	{
		init();
	}

	SearchResultView::SearchResultView(const std::string &id) : ButtonsView(id)
	{
		init();
	}

	SearchResultView::~SearchResultView()
	{

	}

	void SearchResultView::init()
	{
		htmlSourceFileName = ScrHTML;
		
		int dev_height = 0;
		vfigui::uiGetPropertyInt(vfigui::UI_DEVICE_HEIGHT, &dev_height);
		if(dev_height == 240)
		{
			setPageSize(3);
		}
	}

	void SearchResultView::addUIButtonToList(FlatMenuButton *button)
	{
		uiButtonsList.push_back(button);
	}

	void SearchResultView::clearUIButtonsList()
	{
		uiButtonsList.clear();
		// Don't delete buttons here. only list should be empty.

		offset = 0;
	}


	std::list<FlatMenuButton*> SearchResultView::getVisibleUIButtons()
	{
		std::list<FlatMenuButton*> visibleButtons;
		std::list<FlatMenuButton*>::iterator it = uiButtonsList.begin();
		// we can keep the iterator on the first item on the page while doing pagination
		std::advance(it, offset);

		while (it != uiButtonsList.end())
		{
			FlatMenuButton *button = *it;
			visibleButtons.push_back(button);

			if (visibleButtons.size() >= pageSize)
			{
				break;
			}

			++it;
		}

		return visibleButtons;
	}

	void SearchResultView::preparePage()
	{
		std::list<FlatMenuButton*>::iterator it = uiButtonsList.begin();

		// Fetch the items from the list starting from the offset
		if (uiButtonsList.size() > pageSize)
		{
			std::advance(it, offset);
		}

		std::vector<utility::IConvertableToMap *> itemVec;
		while (it != uiButtonsList.end())
		{
			FlatMenuButton *button = *it;

			utility::StringsMap objPropertyMap = button->toMap();

			itemVec.push_back(button);
			if (itemVec.size() >= pageSize)
			{
				break;
			}
			++it;
		}

		std::string jsonString = utility::JsonPacker::ConvertToJson(itemVec);
		DBGF_TRACE("converted string: %s", jsonString.c_str());

		setHtmlVariables("ui_buttons_list", jsonString);
		adjustNavigation(uiButtonsList.size());
	}

    bool SearchResultView::isNextPageAvailable()
    {
        return ((offset + pageSize) < uiButtonsList.size());
    }

    bool SearchResultView::isPrevPageAvailable()
    {
        return (offset > 0);
    }

}
