
#include "FileIO.h"
#include <string>
#include <string.h>
#include <iostream>
#include <fstream>
#include <sys/sendfile.h>  // sendfile
#include <sys/stat.h>      // fstat
#include <sys/types.h>     // fstat
#include <fcntl.h>
#include <unistd.h>
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//BinFile class implementation

namespace FOLEIO
{
BinFile::BinFile()
{
	m_pFile = NULL;
}

BinFile::~BinFile()
{
	Close();
}

bool BinFile::Open(const char *FileName, int flags)
{
	std::string strMode = "a+";

	if(flags & modeRead)
		strMode = "r";

	if(flags & modeWrite)
	{
		bool bReadWrite = flags & modeRead;

		if(flags & modeNoTruncate)
			strMode = bReadWrite ? "a+" : "a";
		else
			strMode = bReadWrite ? "w+" : "w";
	}

	m_pFile = fopen (FileName, strMode.c_str());
	return (m_pFile != NULL);
}

void BinFile::Close()
{
	if(m_pFile != NULL)
	{
		fclose (m_pFile);
		m_pFile = NULL;	
	}
}

int BinFile::Read(void *buffer, int NumBytesToRead)
{
	if(!IsOpen())
		return 0;

	int ret = fread(buffer, 1, NumBytesToRead, m_pFile);
	if(ret != NumBytesToRead)
		return 0;
	return ret;
}

int BinFile::Write(const void *data, int NumBytesToWrite)
{
	if(!IsOpen())
		return 0;

	int ret = fwrite(data, 1, NumBytesToWrite, m_pFile);
	if(ret != NumBytesToWrite)
		return 0;
	return ret;
}

bool BinFile::Copy(const char *src, const char *dst)
{
//	long lSrcSize = GetSize(Source);
//
//	std::ifstream source(Source, std::ios::binary);
//	std::ofstream dest(Target, std::ios::binary);
//
//	dest << source.rdbuf();
//
//	source.close();
//	dest.close();
//
//	long lDestSize = GetSize(Target);
//
//	return (lSrcSize == lDestSize);


	int source = open(src, O_RDONLY, 0);
	int dest = open(dst, O_WRONLY | O_CREAT |O_EXCL | O_TRUNC, 0755);


	// struct required, rationale: function stat() exists also
	struct stat stat_source;
	fstat(source, &stat_source);

	int rc = sendfile(dest, source, 0, stat_source.st_size);

	close(source);
	close(dest);

	return (rc != -1);

}

long BinFile::GetSize(const char *FileName)
{
	FILE *f = fopen (FileName, "r");
	if(f == NULL)
		return 0;
	
	fseek(f, 0L, SEEK_END);
	long lSize = ftell(f);
	fseek(f, 0L, SEEK_SET);

	fclose(f);

	return lSize;
}
//////////////////////////////////////////////////////////////////////////


//////////////////////////////////////////////////////////////////////////


//////////////////////////////////////////////////////////////////////////
//TextFile class implementation

int TextFile::WriteLine(const char *szLine)
{
	int l = strlen(szLine);
	int lw = Write(szLine, l);
	if(lw != l)
		return lw;

	char nl = '\n';
	Write(&nl, 1);

	return l + 1;
}

int TextFile::ReadLine(char *szLine, int lenP)
{
	static char line[256];

	if(!fgets(line, sizeof(line), m_pFile))
	{
		return 0;
	}

	int l = strlen(line);
	if(l > 2)
	{
		if(line[l - 1] == '\n')
		{
			line[l - 1] = 0;
			--l;
		}
	}

	if(l > lenP - 1)
		l = lenP - 1;

	strncpy(szLine, line, l);
	szLine[l] = 0;

	return l;
}

}


