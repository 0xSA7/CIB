
#include "SearchView.h"
#include <log/liblog.h>

namespace vdefc
{
	const std::string ScrHTML = "SearchView.html";

	SearchView::SearchView()
	{
		init();
	}

	SearchView::SearchView(const std::string &id) : ButtonsView(id)
	{
		init();
	}

	SearchView::~SearchView()
	{

	}

	void SearchView::init()
	{
		htmlSourceFileName = ScrHTML;
	}

}
