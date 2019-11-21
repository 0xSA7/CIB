//////////////////////////////////////////////////////////////////////////

#pragma once
#include <stdio.h>

namespace FOLEIO
{
class BinFile
{
public:
	enum OpenFlags {
		modeRead =         (int) 0x02,
		modeWrite =        (int) 0x04,
		modeReadWrite =    (int) 0x06,
		modeNoTruncate =   (int) 0x08,
	};

	BinFile();
	virtual ~BinFile();

	bool Open(const char *FileName, int flags);
	void Close();

	int Read(void *buffer, int NumBytesToRead);
	int Write(const void *data, int NumBytesToWrite);

	operator FILE *() { return m_pFile; }
	inline bool IsOpen() const { return m_pFile != NULL; }

	static long GetSize(const char *FileName);
	static bool Copy(const char *Source, const char *Target);
protected:
	FILE *m_pFile;
};


class TextFile : public BinFile
{
public:
	int WriteLine(const char *szLine);
	int ReadLine(char *szLine, int len);
};

}
