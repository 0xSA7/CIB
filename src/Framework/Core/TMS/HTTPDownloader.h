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
#include <map>

using namespace std;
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
    bool Download(const char* FileName,const char* url);
    bool Download(const char* FileName,const char* url,std::map<std::string,std::string>&params);
    bool Download(const std::string& url,std::string& rsp,std::string method="POST");
    bool DownloadFtpFile(const char* remoteFile,const char* localFile,const char* appname,const char* ftpHost,const char* port);
    int DownloadFTPfile_Curl();
    bool ParseParamsFile(const char* FileName,std::map<std::string,std::string>&params);

private:
    void* curl;
};

#endif  /* HTTPDOWNLOADER_HPP */
