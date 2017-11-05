#pragma once

#include <string>
//class IConfigSettings;

class IConfig
{
public:

	virtual bool get(const std::string &key, std::string & value) = 0;
	virtual bool get(const std::string &key, bool & value) = 0;
	virtual bool get(const std::string &key, int & value) = 0;

	//////////////////////////////////////////////////////////////////////////

	virtual bool set(const std::string &key, const std::string &value) = 0;
	virtual bool set(const std::string &key, int value) = 0;
	virtual bool set(const std::string &key, bool value) = 0;

	//////////////////////////////////////////////////////////////////////////

	virtual int SelectNode(const std::string &nodeQuery) { ; }

	//void SetSettings(IConfigSettings *);
	//IConfigSettings *GetSettings();

	//////////////////////////////////////////////////////////////////////////
	virtual int Connect(const char *szConnectionString) { ; }
	virtual int Close() { ; }
	virtual int Flush() { ; }
	//////////////////////////////////////////////////////////////////////////


	//////////////////////////////////////////////////////////////////////////
};

