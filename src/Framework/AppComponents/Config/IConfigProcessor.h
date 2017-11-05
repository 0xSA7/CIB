#ifndef _ICONFIGPROCESSOR_H
#define _ICONFIGPROCESSOR_H

class IConfigProcessor
{
public:
	virtual int ImplementConfiguration()=0;
	virtual int CacheConfiguration(const std::string &configData,int dataLength,int &addInfo)=0;
};
#endif
