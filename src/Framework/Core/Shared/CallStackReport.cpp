

#include "CallStackReport.h"
#include <log/liblog.h>
#include <html/prt.h>
#include <html/gui.h>
#include <time.h> //localtime
#include "Framework\Core\Utilities\component_info.h"
#include <stdio.h> //for vsprintf
#include <stdarg.h> //for vsprintf

void CallStackReport::Print()
{
	typedef std::map<std::string, std::string> HTMLVals;
	using namespace vfigui;

	DBGF_TRACE("Print() dump", _vevLines.size());


	HTMLVals vals;

	time_t t = time(0);
	struct tm *tmPtr = ::localtime(&t);
	if(tmPtr != NULL)
		vals["date_time"] = asctime (tmPtr);

	std::string strSWVersion;
	utility::component_info::getVersion(strSWVersion, utility::component_info::vcSoftwareVersion);
	
	vals["sw_ver"] = strSWVersion;

	JSObject joTraceDump;
	int ind = 0;
	for(std::vector<std::string>::const_iterator it = _vevLines.begin(); it != _vevLines.end(); it++)
	{
		JSObject joLine;

		joLine("tline") = *it;

		joTraceDump[ind++] = joLine;
	}

	vals["trace_dump"] = joTraceDump.dump();

	DBGF_TRACE("Print() dump2", _vevLines.size());

	vfiprt::PrtError res = vfiprt::prtURL(vals, "ExceptionReport.html");
	if(res != 0)
	{
		DBGF_TRACE("vfiprt::prtURL failed %d", (int)res);
	}
}

void CallStackReport::AddLineFormat(const char *fmt, ...)
{
	static char buff[512];

	va_list args;
	//args.__ap = NULL;
	va_start(args, fmt);
	vsprintf(buff, fmt, args);
	va_end(args);

	DBGF_TRACE("CSR Added line %s", buff);
	_vevLines.push_back(std::string(buff));
}
