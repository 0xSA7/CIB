/*
 * signView.cpp
 *
 */

#include "signView.h"
#include <log/liblog.h>
#include <fstream>
//#include "html/jsobject.h"
using namespace vfiapp;

// HTML Variables (these variable names are coming from main.html)
#define		TITLE				"var_title"
#define		HEADER				"var_header"
#define		BODYTEXT			"var_bodytext"
#define		STARTBTN_TEXT		"var_startbtn_text"
#define		INFOTEXT			"var_infotext"
#define		RETCODE_STARTBTN	"var_retcode_startbtn"
#define		RETCODE_CANCEL		"var_retcode_cancel"
#define CANCEL_RETURN_CODE		-27
#define START_RETURN_CODE		-13


signView::signView(const std::string &id, 
		const std::string& title, 
		const std::string& header, 
		const std::string& bodyText, 
		const std::string& infoText, 
		const std::string& buttonCaption, 
		int timeout) 
		: BaseView(id, "signView")
		, title_(title)
		, header_(header)
		, bodyText_(bodyText)
		, infoText_(infoText)
		, buttonCaption_(buttonCaption)
{
	Init();
}

signView::~signView() {
	;
}

void signView::Init() {

 	setHtmlSourceFileName("signature.html");
 	SetTimeoutInMillisecs(-1);

 	// Defaults
 	SetTitle(title_);
 	SetHeader(header_);
 	SetBodyText(bodyText_);
	SetInfoText(infoText_);
 	SetStartButtonCaption(buttonCaption_);
 	setHtmlVariables(RETCODE_STARTBTN, START_RETURN_CODE);
 	setHtmlVariables(RETCODE_CANCEL, CANCEL_RETURN_CODE);
}

void signView::SetTitle(const std::string& title) {
	title_ = title;
	setHtmlVariables(TITLE, title_);
}

void signView::SetHeader(const std::string& header) {
	header_ = header;
	setHtmlVariables(HEADER, header_);
}

void signView::SetBodyText(const std::string& bodyText) {
	bodyText_ = bodyText;
	setHtmlVariables(BODYTEXT, bodyText_);
}

void signView::SetInfoText(const std::string& infoText) {
	infoText_ = infoText;
	setHtmlVariables(INFOTEXT, infoText_);
}

void signView::SetStartButtonCaption(const std::string& buttonText) {
	buttonCaption_ = buttonText;
	setHtmlVariables(STARTBTN_TEXT, buttonCaption_);
}
void signView::SaveSign() {


	signature= getHtmlReturnValues("signature");
	DBGF_TRACE("elshal %s",signature.c_str());
	vfigui::JSObject v;
	v.load(signature);
	if(v.isArray())
	{
		DBGF_TRACE("signature was given");
		for(unsigned i=0;i<v.size();i++)
		{
			DBGF_TRACE("%d %d",int(v[i]("x")),int(v[i]("y")));
			//printf("%d %d\n",int(v[i]("x")),int(v[i]("y")));
		}
	}
	else
	{

		std::string sigfile=getHtmlReturnValues("signature");
		if(sigfile=="")
		{
			DBGF_TRACE("ahmed no");
		}
		FILE *fp=fopen(sigfile.c_str(),"rb");
		if(!fp)
		{
			DBGF_TRACE("ahmed no file");
		}

		fclose(fp);
		DBGF_TRACE("file=%s<br>",sigfile.c_str());

		std::ifstream infile(sigfile.c_str(), std::ios::in|std::ios::binary|std::ios::ate);
		if (infile.is_open())
		{

		infile.seekg (0, std::ios::beg);
		 std::ofstream out ("./www/print/SIGCAP.png", std::ios::out|std::ios::binary|std::ios::ate);
		 if (infile.is_open())
			{
			 out << infile.rdbuf();
			 out.close();
		 	}
		}
		infile.close();
	}

}

void signView::setSign()
{
	setHtmlReturnValues("signature",signature);
	DBGF_TRACE("ahmed %s",signature.c_str());
}
/*
void signView::SaveSign() {
//	std::string sigfile="";
	vfigui::JSObject v;
	std::string sigfile=getHtmlVariables("signature");
/*
	v.load(getHtmlVariables("signature"));
	if(v.isArray())
	{
		DBGF_TRACE("signature was given");
		for(unsigned i=0;i<v.size();i++)
		{
			DBGF_TRACE("%d %d",int(v[i]("x")),int(v[i]("y")));
			//printf("%d %d\n",int(v[i]("x")),int(v[i]("y")));
		}
	}
	else
	{
		std::string sigfile=getHtmlVariables("signature");
		if(sigfile=="")
		{
			DBGF_TRACE("ahmed no");
		}
		FILE *fp=fopen(sigfile.c_str(),"rb");
		if(!fp)
		{
			DBGF_TRACE("ahmed no file");
		}
		fclose(fp);
		DBGF_TRACE("file=%s<br>",sigfile.c_str());
	}
}
*/
