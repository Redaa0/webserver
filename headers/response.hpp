#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include <sys/stat.h>
#include "request.hpp"
#include "response.hpp"
#include <unistd.h>   
#include <errno.h>
#include <cstring>
#include <sstream>
#include <dirent.h>

#define OK "200 OK"
#define CREATED "201 Created"

class Response
{
private:
    std::string body;
    std::string headers;
    std::map<int, std::string> status_codes;
    int fd;
    std::string filepath;
    size_t data_size;
    std::string filename;
    std::map<std::string, std::string> content_types;
    std::ifstream file_stream;
    bool file_transfer_in_progress;
    std::streamsize total_content_length;
    bool headers_sent;
    std::streamsize bytes_sent;
    std::string system_path;
    bool cgi_in_progress;

public:
    Response();
    Request request;
    Response(int _fd, Request &_request);
    Response(const Response &other);
    Response& operator=(const Response &other);
    void setStatus(std::string _status);
    void setBody(std::string _body);
    void setHeaders(std::string _headers);
    void request_valide(RouteConf &route);
    void handle_error_response();
    void setSystemPath(std::string path);
    void handle_get(RouteConf &route);
    void handle_delete(RouteConf &route);
    void sendResponse(std::string to_read);
    void list_directory(RouteConf &route);
    bool isFileTransferInProgress() const;
    void resumeFileTransfer(const std::string& file_path);
    std::string getSystemPath();
    void setActiveResponse(int fd);
    static void removeActiveResponse(int fd);
    static Response& getActiveResponse(int fd);
    void handle_success_response(RouteConf &route);
    void setCgiInProgress(bool in_progress);
    bool getFileTransferInProgress() const;
    bool getCgiInProgress() const;
    void handle_post(RouteConf &route);
    bool isCgiInProgress() const;
};

bool craft_response(int fd, Request &request, Response &response);


#endif