//  CallStackReport.h
//  VrX
//
//  Created by Artak G on 7/17/14.
//
//

#ifndef _CALLSTACKREP_H_
#define _CALLSTACKREP_H_
#include <string>
#include <vector>


class CallStackReport
{
public:
	CallStackReport(){}
	~CallStackReport(){ CleanUp(); }

	void AddLine(const char *line) { _vevLines.push_back(std::string(line)); }
	void AddLineFormat(const char *fmt, ...);
	void Print();
private:

	void CleanUp() { _vevLines.clear(); }
	std::vector<std::string> _vevLines;
};


#endif /* _CALLSTACKREP_H_ */

