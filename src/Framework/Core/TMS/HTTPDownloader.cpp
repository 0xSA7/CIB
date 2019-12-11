/**
 * HTTPDownloader.cpp
 *
 * A simple C++ wrapper for the libcurl easy API.
 *
 * Written by Uli K�hler (techoverflow.net)
 * Published under CC0 1.0 Universal (public domain)
 */
#include <svc.h>
#include <log/liblog.h>
#include <string.h>
#include <curl/curl.h>
#include <expat.h>
#include <vector>
#include "HTTPDownloader.h"

//new
#include "Framework/AppComponents/Acquirer/IAcquirer.h"
#include "Framework/AppComponents/AppComponents.h"
#include "Framework/AppComponents/Acquirer/CIBAcquirer/Acquirer.h"
//
struct FtpFile {
	  const char *filename;
	  FILE *stream;
	};

static size_t my_fwrite(void *buffer, size_t size, size_t nmemb, void *stream)
{
  struct FtpFile *out = (struct FtpFile *)stream;
  if(!out->stream) {
	/* open file for writing */
	out->stream = fopen(out->filename, "w+");
	if(!out->stream)
	  return -1; /* failure, can't open file to write */
  }
  return fwrite(buffer, size, nmemb, out->stream);
}

static size_t write_data(void *ptr, size_t size, size_t nmemb, void *stream)
{
	// size_t written = fwrite(ptr, size, nmemb, (FILE *)stream);
	 // return written;


/*	int unsecapedLength=0;
	CURL *curl = curl_easy_init();
	if(curl) {
	  char *output = curl_easy_unescape(curl, (const char*)ptr, nmemb,&unsecapedLength);
	  if(output) {

		DBGF_TRACE("write_data unscaped: %s\n", output);
		std::string message(output);

		 size_t written = fwrite(message.c_str(), size, message.length(), (FILE *)stream);
		curl_free(output);
		curl_easy_cleanup(curl);
		curl = NULL;
		return nmemb;
	  }
	}*/
	std::string str((char*)ptr,size*nmemb);

	size_t index = 0;
	while (true) {

		index = str.find("&amp;", index);
		if (index == std::string::npos) break;
		str.replace(index, 5, "#*#");
	}

	DBGF_TRACE("%s\n", str.c_str());
	size_t written = fwrite(str.c_str(), size, str.length(), (FILE *)stream);
	return nmemb;

}

size_t write_data_stream(void *ptr, size_t size, size_t nmemb, void *stream) {
    std::string data((const char*) ptr, (size_t) size * nmemb);
    *((stringstream*) stream) << data ;
    return size * nmemb;
}

//new
curl_socket_t opensocket_callback(void *clientp,curlsocktype purpose,struct curl_sockaddr *address)
{

	Acquirer* acquirer = (Acquirer*)AppComponents::getInstance()->getCIBAcquirer();
	if((!acquirer) || (!clientp))
		return CURL_SOCKET_BAD;

	transaction::GenericDataContainer* pGenericDataContainer=(transaction::GenericDataContainer*) clientp;
	int result = 0;//acquirer->ConnectAsync(*pGenericDataContainer);
	result = acquirer->ConnectAsyncWait(*pGenericDataContainer,common::ActiveMediaModes::TMS);
	if (result != SUCCESS){//(result == HOST_COMM_CONNECT_ERROR) {

		return CURL_SOCKET_BAD;
	}
	int lSocket=acquirer->GetHost()->GetSocketID();
	if(-1== lSocket)
		return CURL_SOCKET_BAD;

	return lSocket;
}
int closesocket_callback(void *clientp, curl_socket_t item){

	Acquirer* acquirer = (Acquirer*)AppComponents::getInstance()->getCIBAcquirer();
	if((!acquirer) || (!clientp))
		return 0;
	transaction::GenericDataContainer* pGenericDataContainer=(transaction::GenericDataContainer*) clientp;
	int result = acquirer->Disconnect();

	return 0;

}
int sockopt_callback(void *clientp,curl_socket_t curlfd,curlsocktype purpose)
{
	return CURL_SOCKOPT_OK;
}
//

HTTPDownloader::HTTPDownloader() {
	curl_global_init(CURL_GLOBAL_ALL);
    curl = curl_easy_init();
}

HTTPDownloader::~HTTPDownloader() {
    curl_easy_cleanup(curl);
    curl_global_cleanup();
}


//new*
bool HTTPDownloader::Download(const char* FileName,const char* url,transaction::GenericDataContainer& TxnDataContainer)
{
  CURLcode res;

  /* set URL to get here */
  curl_easy_setopt(curl, CURLOPT_URL, url);

  /* Switch on full protocol/debug output while testing */
  curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

  /* disable progress meter, set to 0L to enable and disable debug output */
  curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 1L);

  /* send all data to this function  */
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
//new
  curl_easy_setopt(curl, CURLOPT_OPENSOCKETFUNCTION, opensocket_callback);
  curl_easy_setopt(curl, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);

  curl_easy_setopt(curl, CURLOPT_CLOSESOCKETFUNCTION, closesocket_callback);
  curl_easy_setopt(curl, CURLOPT_SOCKOPTFUNCTION, sockopt_callback);
//
  /* open the file */
  FILE *file = fopen(FileName, "w+");
  if(file) {

	/* write the page body to this file handle */
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);

	/* get it! */
	CURLcode res = curl_easy_perform(curl);
	if (res != CURLE_OK) {
	        fprintf(stderr, "curl_easy_perform() failed: %s\n",curl_easy_strerror(res));
	    }

	/* close the header file */
	fclose(file);

  }


  return (res == CURLE_OK);
}
//new*
bool HTTPDownloader::Download(const char* FileName,const char* url,std::map<std::string,std::string>&params,transaction::GenericDataContainer& TxnDataContainer)
{
 CURLcode res;
  curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "GET");
  /* set URL to get here */
  curl_easy_setopt(curl, CURLOPT_URL, url);

  /* Switch on full protocol/debug output while testing */
  curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

  /* disable progress meter, set to 0L to enable and disable debug output */
  curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 1L);

  /* send all data to this function  */
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
//new
  curl_easy_setopt(curl, CURLOPT_OPENSOCKETFUNCTION, opensocket_callback);
  curl_easy_setopt(curl, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);

  curl_easy_setopt(curl, CURLOPT_CLOSESOCKETFUNCTION, closesocket_callback);
  curl_easy_setopt(curl, CURLOPT_SOCKOPTFUNCTION, sockopt_callback);
//
  /* open the file */
  FILE *file = fopen(FileName, "w+");
  if(file) {

	/* write the page body to this file handle */
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);

	/* get it! */
    res = curl_easy_perform(curl);
	if (res != CURLE_OK) {
	        fprintf(stderr, "curl_easy_perform() failed: %s\n",curl_easy_strerror(res));
	    }

	/* close the header file */
	fclose(file);

	if(res == CURLE_OK)
	{
		return (ParseParamsFile(FileName,params));
	}
  }


  return (res == CURLE_OK);
}

//new*
bool HTTPDownloader::Download(const std::string& url,std::string& rsp,transaction::GenericDataContainer& TxnDataContainer,std::string method) {

	if(method == "GET")
		curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "GET");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    /* example.com is redirected, so we tell libcurl to follow redirection */
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1); //Prevent "longjmp causes uninitialized stack frame" bug
    curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "deflate");
    std::stringstream out;
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data_stream);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &out);
//new
    curl_easy_setopt(curl, CURLOPT_OPENSOCKETFUNCTION, opensocket_callback);
    curl_easy_setopt(curl, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);

    curl_easy_setopt(curl, CURLOPT_CLOSESOCKETFUNCTION, closesocket_callback);
    curl_easy_setopt(curl, CURLOPT_SOCKOPTFUNCTION, sockopt_callback);
//
    /* Perform the request, res will get the return code */
    CURLcode res = curl_easy_perform(curl);
    /* Check for errors */
    if (res != CURLE_OK) {
        fprintf(stderr, "curl_easy_perform() failed: %s\n",curl_easy_strerror(res));
    }
    rsp =  out.str();

    return (res == CURLE_OK);
}


///////////////////////////////////////////////////
static char sEelemName[50];
static char sEelemData[182];

static char pkey[100];
static char pvalue[128];

std::map<std::string,std::string> PARAMS;


void setEelmName(char* name)
{
	memset(sEelemName,0,sizeof(sEelemName));
	strcpy(sEelemName,name);
}

char* getEelmName()
{
	return sEelemName;
}
void startElement(void *userData, const char *name, const char **atts)
{
	setEelmName((char*)name);
}
void endElement(void *userData, const char *name)
{
	if(!strcmp(name,"TerminalData"))
		PARAMS[pkey] = pvalue;

}

void nopCharacterData(void *userData, const XML_Char *s, int len)
{
	memset(sEelemData,0,sizeof(sEelemData));
	memcpy(sEelemData,s,len);

	char* eleName = getEelmName();

	if(!strcmp(eleName,"ParNameLoc"))
	{
		strcpy(pkey,sEelemData);
		setEelmName("");
	}
	else if(!strcmp(eleName,"Value"))
	{
		strcpy(pvalue,sEelemData);
		setEelmName("");
	}

}
bool HTTPDownloader::ParseParamsFile(const char* FileName,std::map<std::string,std::string>&params)
{
 FILE* xmlFile =  fopen(FileName, "r");
 if(!xmlFile)
	  return false;

  char buf[4096];
  int done;
  int depth = 0;
  int len;

  PARAMS.clear();
  params.clear();
  bool result = false;

  XML_Parser parser = XML_ParserCreate(NULL);
  XML_SetUserData(parser, &depth);
  XML_SetElementHandler(parser, startElement, endElement);
  XML_SetCharacterDataHandler(parser, nopCharacterData);

 do {
      len = (int)fread(buf, 1, sizeof(buf),xmlFile );
	  done = len < sizeof(buf);

	  if (XML_Parse(parser, buf, len, done) == XML_STATUS_ERROR)
		{
		  fprintf(stderr,
				  "%s at line %lu\n",
				  XML_ErrorString(XML_GetErrorCode(parser)),
				  XML_GetCurrentLineNumber(parser));

		  fclose(xmlFile);
		  return false;
		}
	  else
	  {
		  params = PARAMS;
		  result = true;
//		  for(auto it = PARAMS.begin();it!= PARAMS.end();++it)
//		  {
//			  LOGF_INFO("parameter %s = %s",it->first.c_str(),it->second.c_str());
//
//		  }
	  }

  } while (!done);

   XML_ParserFree(parser);

   fclose(xmlFile);

	return result;
}

