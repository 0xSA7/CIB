
#include "ScrollGridViewEx.h"
#include <log/liblog.h>

namespace vdefc
{
	const std::string ScrHTML = "ScrollGridViewEx.html"; //PgnBttnDescrList.html

	ScrollGridViewEx::ScrollGridViewEx()
	{
		init();
	}

	ScrollGridViewEx::ScrollGridViewEx(const std::string &id) : ButtonsView(id)
	{
		init();
	}

	ScrollGridViewEx::~ScrollGridViewEx()
	{

	}

	void ScrollGridViewEx::init()
	{
		htmlSourceFileName = ScrHTML;
	}

	void ScrollGridViewEx::addButton(const KeyValDescButton &button)
	{
		Button *pButton = new KeyValDescButton(button);
		buttons.push_back(pButton);
	}

	void ScrollGridViewEx::preparePage()
	{
		std::list<Button *>::iterator liItr;
		liItr = buttons.begin();
		// Fetch the items from the list starting from the offset
		if (buttons.size() > pageSize)
		{
			std::advance(liItr, offset);
		}

		std::vector<utility::IConvertableToMap *> itemVec;
		unsigned short i = 1;
		while (liItr != buttons.end())
		{
			KeyValDescButton *kvPtr = dynamic_cast<KeyValDescButton*>(*liItr++);
			if (kvPtr == NULL)
			{
				continue;
			}
			kvPtr->num_key = i++;
			itemVec.push_back(kvPtr);

			if (itemVec.size() >= pageSize)
			{
				break;
			}
		}

		DBGF_TRACE("Total items to be displayed = [%d]", itemVec.size());

		std::string jsonString = utility::JsonPacker::ConvertToJson(itemVec);
		DBGF_TRACE("converted string: %s", jsonString.c_str());

		setHtmlVariables("select_items", jsonString);
		itemVec.clear();

		adjustNavigation(buttons.size());
	}

}
