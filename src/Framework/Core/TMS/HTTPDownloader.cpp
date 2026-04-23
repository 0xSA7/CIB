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
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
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
	DBGF_TRACE("write_data size:%d, nmemb:%d",size, nmemb);
	 size_t written = fwrite(ptr, size, nmemb, (FILE *)stream);
	  return written;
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
		//Conn TEST //generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");

		return CURL_SOCKET_BAD;
	}
	int lSocket=acquirer->GetHost()->GetSocketID();
	if(-1== lSocket)
		return CURL_SOCKET_BAD;


	int txnType =0;
	pGenericDataContainer->GetDataInt(TAG_TXN_TRN_TYPE,txnType);
	if(common::TMS_FULL == txnType){
		generic::StatusVC::displaySplashScreen("Downloading....0%\nDon't Turn OFF The Terminal" , 0);
	}

	return lSocket;
}
int closesocket_callback(void *clientp, curl_socket_t item){

	Acquirer* acquirer = (Acquirer*)AppComponents::getInstance()->getCIBAcquirer();
	if((!acquirer) || (!clientp))
		return 0;
	//transaction::GenericDataContainer* pGenericDataContainer=(transaction::GenericDataContainer*) clientp;
	int result = acquirer->Disconnect();

	return 0;

}
int sockopt_callback(void *clientp,curl_socket_t curlfd,curlsocktype purpose)
{
	return CURL_SOCKOPT_OK;
}
//

HTTPDownloader::HTTPDownloader() {
	//curl_global_init(CURL_GLOBAL_ALL);
    //curl = curl_easy_init();
	appTotalSize=0;
	currenSize=0;
	percentage =0;
	InitCurl();
}
int HTTPDownloader::InitCurl() {
	mCurl_Resp_data_buff ="";

	CURL *hnd = NULL;
	hnd = curl_easy_init();
	if (hnd <= 0) {
		DBGF_TRACE("curl_easy_init Failed!!!!");
		ERROR_RETURN(common::commInitError);
	}
	mptrCurlHnd = hnd;
	DBGF_TRACE("curl_easy_init done");
}
int HTTPDownloader::CleanCurl() {
	if (NULL != mptrCurlHnd)
		curl_easy_cleanup(mptrCurlHnd);
	mptrCurlHnd = NULL;
}

HTTPDownloader::~HTTPDownloader() {
   // curl_easy_cleanup(curl);
    //curl_global_cleanup();

	CleanCurl();
}


int CURL_debug_callback_tms(CURL *handle, curl_infotype type, char *data,
		size_t size, void *userdata) {
	DBGF_TRACE("libcurl debug_callback start");
	char* data_buff = (char*) malloc(size + 1);
	memset(data_buff, 0, size + 1);
	memcpy(data_buff, data, size);
	switch (type) {
	case CURLINFO_HEADER_IN: /* 1 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_HEADER_IN");
		break;
	case CURLINFO_HEADER_OUT: /* 2 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_HEADER_OUT");
		break;
	case CURLINFO_DATA_IN: /* 3 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_DATA_IN");
		((HTTPDownloader*) userdata)->SetCurlRespData(std::string(data_buff));
		break;
	case CURLINFO_DATA_OUT: /* 4 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_DATA_OUT");
		break;
	case CURLINFO_SSL_DATA_IN: /* 5 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_SSL_DATA_IN");
		break;
	case CURLINFO_SSL_DATA_OUT: /* 6 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_SSL_DATA_OUT");
		break;
	case CURLINFO_TEXT:
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_TEXT");
		//generic::AlertMessageViewController::displayStatus("Uploading Receipt image", data_buff);
		break;
	}

	DBGF_TRACE("data  :%s", data_buff);
	free(data_buff);

	DBGF_TRACE("libcurl debug_callback end");
	return 0;
}
//new*
bool HTTPDownloader::Download(const char* FileName,const char* url,std::map<std::string,std::string>&params,transaction::GenericDataContainer& TxnDataContainer)
{
	mCurl_Resp_data_buff="";
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}

	curl_easy_setopt(mptrCurlHnd, CURLOPT_CUSTOMREQUEST, "GET");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_URL, url);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETFUNCTION, opensocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETFUNCTION, closesocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SOCKOPTFUNCTION, sockopt_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETDATA,&TxnDataContainer);


	curl_easy_setopt(mptrCurlHnd, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_TCP_KEEPALIVE, 0L);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGDATA, this);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGFUNCTION, CURL_debug_callback_tms);

	CURLcode ret = curl_easy_perform(mptrCurlHnd);
	DBGF_TRACE("curl_easy_perform retval:%d", ret);

	CleanCurl();
	if (CURLE_OK == ret){
		if(mCurl_Resp_data_buff.size()<=0)
			return false;
		std::ofstream out(FileName);
		if(out.is_open()){
			out << mCurl_Resp_data_buff;
			out.close();
		}
		return (ParseParamsFile(FileName,params));
	}
	return false;
}

//new*
bool HTTPDownloader::Download(const std::string& url,std::string& rsp,transaction::GenericDataContainer& TxnDataContainer,std::string method) {

	mCurl_Resp_data_buff ="";
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}

	if(method == "GET")
		curl_easy_setopt(mptrCurlHnd, CURLOPT_CUSTOMREQUEST, "GET");

	curl_easy_setopt(mptrCurlHnd, CURLOPT_URL, url.c_str());

	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETFUNCTION, opensocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETFUNCTION, closesocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SOCKOPTFUNCTION, sockopt_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETDATA,&TxnDataContainer);


	curl_easy_setopt(mptrCurlHnd, CURLOPT_VERBOSE, 1L);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGDATA, this);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGFUNCTION, CURL_debug_callback_tms);

	CURLcode ret = curl_easy_perform(mptrCurlHnd);
	DBGF_TRACE("curl_easy_perform retval:%d", ret);

	CleanCurl();
	if (CURLE_OK == ret){
		if(mCurl_Resp_data_buff.size()<=0)
			return false;
		rsp = mCurl_Resp_data_buff;
		return true;
	}
	return false;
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
	if(!strcmp(name,"TerminalData")){
		PARAMS[pkey] = pvalue;

		memset(pkey,0,sizeof(pkey));
		memset(pvalue,0,sizeof(pvalue));
	}

	setEelmName("");
}

void nopCharacterData(void *userData, const XML_Char *s, int len)
{
	memset(sEelemData,0,sizeof(sEelemData));
	memcpy(sEelemData,s,len);

	char* eleName = getEelmName();

	if(!strcmp(eleName,"ParNameLoc"))
	{
		//strcpy(pkey,sEelemData);
		//setEelmName("");
		strcat(pkey,sEelemData);
	}
	else if(!strcmp(eleName,"Value"))
	{
		//strcpy(pvalue,sEelemData);
		strcat(pvalue,sEelemData);
		//setEelmName("");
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

SizeWithUnit formatSize(double bytes) {
    SizeWithUnit result;

    if (bytes >= 1024 * 1024) {
        result.size = bytes / (1024 * 1024);
        result.unit = "MB";
    } else if (bytes >= 1024) {
        result.size = bytes / 1024;
        result.unit = "KB";
    } else {
        result.size = bytes;
        result.unit = "B";
    }

    return result;
}

int CURL_debug_download_app(CURL *handle, curl_infotype type, char *data,
		size_t size, void *userdata) {
	//DBGF_TRACE("libcurl debug_callback start");

	switch (type) {
	case CURLINFO_HEADER_IN: /* 1 */
		//DBGF_TRACE("download_app :%s", "*************CURLINFO_HEADER_IN");
		{
			std::string header = std::string(data,size);
			DBGF_TRACE("%s", header.c_str());

			std::istringstream iss(header);
			std::string var = "";

			iss >> var;

			if(var == "Content-Length:"){
				long long len = 0;
				iss >> len;
				DBGF_TRACE("len :%d", len);

				((HTTPDownloader*) userdata)->appTotalSize = len;
				DBGF_TRACE("appTotalSize :%d", ((HTTPDownloader*) userdata)->appTotalSize);
			}

		}
		break;

		case CURLINFO_DATA_IN: /* 3 */

			((HTTPDownloader*) userdata)->currenSize+=size;
			DBGF_TRACE("size :%d, currentSize: %d",size,((HTTPDownloader*) userdata)->currenSize);
			int percentage = (
					static_cast<double> (((HTTPDownloader*) userdata)->currenSize)
					/
					((HTTPDownloader*) userdata)->appTotalSize
					)  *100;
			DBGF_TRACE("percentage:%d",percentage);

			int interval = 10;
			for(int step=0; step<=100; step+=interval){
				if(percentage < step){
					percentage = step-interval;
					break;
				}
			}

			double downloadRate;
			curl_easy_getinfo(handle, CURLINFO_SPEED_DOWNLOAD, &downloadRate);

			auto rate = formatSize(downloadRate);
			auto currentSize = formatSize(((HTTPDownloader*)userdata)->currenSize);
			auto appTotalSize = formatSize(((HTTPDownloader*)userdata)->appTotalSize);

			char buffer[256];
			snprintf(buffer, sizeof(buffer),
					"Downloading.... %d%%\n%.2f %s/s\n%.2f %s / %.2f %s\nDon't Turn OFF The Terminal",
					percentage,
					rate.size, rate.unit.c_str(),
					currentSize.size, currentSize.unit.c_str(),
					appTotalSize.size, appTotalSize.unit.c_str());
			
			DBGF_TRACE("current:%d, stored:%d",percentage,((HTTPDownloader*) userdata)->percentage);
			if(percentage >((HTTPDownloader*) userdata)->percentage){
				((HTTPDownloader*) userdata)->percentage = percentage;
				generic::StatusVC::displaySplashScreen(buffer, percentage);
			}

			break;
	}

	//DBGF_TRACE("data  :%s", data_buff);
	//free(data_buff);

	//DBGF_TRACE("libcurl debug_callback end");
	return 0;
}

std::string HTTPDownloader::DoUrlEncode(std::string aStr){
   	std::string  lstrOut;
		if(mptrCurlHnd) {
		  char *output = curl_easy_escape(mptrCurlHnd, aStr.c_str(), aStr.length());

		  if(output) {

		     lstrOut.assign(output);
		     LOGF_INFO("Encoded: %s", output);
		    curl_free(output);
		  }

		}
   	 return lstrOut;
}
bool HTTPDownloader::DownloadBundle(const char* FileName,const char* url,transaction::GenericDataContainer& TxnDataContainer){

	DBGF_TRACE("app_url: %s",url);
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}

	generic::StatusVC::displaySplashScreen("Downloading....0%\nDon't Turn OFF The Terminal", percentage);

	 CURLcode res;
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_CUSTOMREQUEST, "GET");
	  /* set URL to get here */
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_URL, url);

	  /* Switch on full protocol/debug output while testing */
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_VERBOSE, 1L);

	  /* disable progress meter, set to 0L to enable and disable debug output */
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_NOPROGRESS, 1L);

	  /* send all data to this function  */
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_WRITEFUNCTION, write_data);
	//new
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETFUNCTION, opensocket_callback);
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);

	  curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETFUNCTION, closesocket_callback);
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_SOCKOPTFUNCTION, sockopt_callback);

	  curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGDATA, this);
	  curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGFUNCTION, CURL_debug_download_app);
	//
	  /* open the file */
	  FILE *file = fopen(FileName, "wb");
	  if(file) {

		/* write the page body to this file handle */
		curl_easy_setopt(mptrCurlHnd, CURLOPT_WRITEDATA, file);

		/* get it! */
	    res = curl_easy_perform(mptrCurlHnd);
		if (res != CURLE_OK) {
		        fprintf(stderr, "curl_easy_perform() failed: %s\n",curl_easy_strerror(res));
		    }

		/* close the header file */
		fclose(file);
	  }

	  return (res == CURLE_OK);

}
