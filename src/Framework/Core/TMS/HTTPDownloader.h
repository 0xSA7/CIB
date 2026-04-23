/**
 * HTTPDownloader.hpp
 *
 * A simple C++ wrapper for the libcurl easy API.
 *
 * Written by Uli K�hler (techoverflow.net)
 * Published under CC0 1.0 Universal (public domain)
 */
#ifndef HTTPDOWNLOADER_HPP
#define HTTPDOWNLOADER_HPP

#include <string>
#include <sstream>
#include <fstream>
#include <map>
#include "Framework/Core/Shared/GenericDataContainer.h"
#include "curl/curl.h"

using namespace std;

struct SizeWithUnit{
    double size;
    std::string unit;
};

SizeWithUnit formatSize(double bytes);

/**
 * A non-threadsafe simple libcURL-easy based HTTP downloader
 */
class HTTPDownloader {
public:
    HTTPDownloader();
    ~HTTPDownloader();
    /**
     * Download a file using HTTP GET and store in in a std::string
     * @param url The URL to download
     * @return The download result
     */

    // downalod params
    bool Download(const char* FileName,const char* url,std::map<std::string,std::string>&params,transaction::GenericDataContainer& TxnDataContainer);

    bool Download(const std::string& url,std::string& rsp,transaction::GenericDataContainer& TxnDataContainer,std::string method="POST");

    bool ParseParamsFile(const char* FileName,std::map<std::string,std::string>&params);

    void SetCurlRespData(std::string aCurl_Resp_data_buff){mCurl_Resp_data_buff.append(aCurl_Resp_data_buff);};

    bool DownloadBundle(const char* FileName,const char* url,transaction::GenericDataContainer& TxnDataContainer);
    std::string DoUrlEncode(std::string aStr);
   	int appTotalSize;
    int currenSize;
    int percentage;
private:
    int InitCurl();
    int CleanCurl();

    CURL *mptrCurlHnd;
    std::string mCurl_Resp_data_buff;

};

#endif  /* HTTPDOWNLOADER_HPP */
