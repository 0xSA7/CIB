
#include "ScrollListView.h"
#include <log/liblog.h>

namespace vdefc
{
	const std::string ScrHTML = "ScrollListView.html";

	ScrollListView::ScrollListView()
	{
		init();
	}

	ScrollListView::ScrollListView(const std::string &id) : ButtonsView(id)
	{
		init();
	}

	ScrollListView::~ScrollListView()
	{

	}

	void ScrollListView::init()
	{
		htmlSourceFileName = ScrHTML;
	}

}
