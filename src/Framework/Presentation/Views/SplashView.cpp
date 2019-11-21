/*
 * SplashView.cpp
 *
 *  Created on: Jun 20, 2014
 *      Author: gssdev
 */

#include "SplashView.h"
#include <vector>
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\direct.h"
#include "Framework\Presentation\UI\ui.h"
#include "Framework\Core\Utilities\string_utils.h"

namespace SplashViewNS
{
	const std::string HTML = "SplashView.html";
	const std::string PROGRESSID = "full_MF";
}

using namespace presentation;

SplashView::SplashView() {
    init();
}

SplashView::SplashView(const std::string &id) : BaseView(id, "") {
    init();
}

SplashView::~SplashView() {
	;
}

void SplashView::init() {
    pickHTML();
}

void SplashView::setProgress(int progress) {

	using namespace vfigui;

	JSObject trans_obj;
	std::string s = "(<(";
	for(int i=0;i <100;i=i+10)
	{
		if(i <progress)
			s.append("{\"key\": \"full\"},");
		else
			s.append("{\"key\": \"empty\"},");
	}
	s.append(")>)");


	values["progress_items"] = s;
}

void SplashView::pickHTML() {
	htmlSourceFileName = SplashViewNS::HTML;
}

void SplashView::show() {
	showAndWait();
}

void SplashView::showAndWait() {
    std::string fileName = ui::direct::resolve_file_name(htmlSourceFileName.c_str(), NULL);
    traceValues();
    DBGF_TRACE("showAndWait Invoking guiserver API uiInvokeURL %s", fileName.c_str());
    uiRequestId = vfigui::uiInvokeURL(regionId, values, fileName.c_str(), NULL, NULL);
}
