#ifndef REQUEST_HPP
#define REQUEST_HPP
 
#include "parser.hpp"
#include <cstdlib>
#include <ctime>
#include <cstddef>
#include <sstream>
#include <limits>
#include <cstdlib>
#include <cerrno>


#define OK_200                "HTTP/1.1 200 OK\r\n"
#define CREATED_201           "HTTP/1.1 201 Created\r\n"
#define ACCEPTED_202          "HTTP/1.1 202 Accepted\r\n"
#define NO_CONTENT_204        "HTTP/1.1 204 No Content\r\n"
#define SEE_OTHER_303         "HTTP/1.1 303 See Other\r\n"

#define MOVED_PERMANENTLY_301 "HTTP/1.1 301 Moved Permanently\r\n"
#define FOUND_302             "HTTP/1.1 302 Found\r\n"
#define NOT_MODIFIED_304      "HTTP/1.1 304 Not Modified\r\n"

#define BAD_REQUEST_400       "HTTP/1.1 400 Bad Request\r\n"
#define UNAUTHORIZED_401      "HTTP/1.1 401 Unauthorized\r\n"
#define FORBIDDEN_403         "HTTP/1.1 403 Forbidden\r\n"
#define NOT_FOUND_404         "HTTP/1.1 404 Not Found\r\n"
#define METHOD_NOT_ALLOWED_405 "HTTP/1.1 405 Method Not Allowed\r\n"
#define REQUEST_TIMEOUT_408   "HTTP/1.1 408 Request Timeout\r\n"
#define CONFLICT_409         "HTTP/1.1 409 Conflict\r\n"
#define LENGTH_REQUIRED_411   "HTTP/1.1 411 Length Required\r\n"
#define PAYLOAD_TOO_LARGE_413 "HTTP/1.1 413 Payload Too Large\r\n"
#define URI_TOO_LONG_414      "HTTP/1.1 414 URI Too Long\r\n"
#define TOO_MANY_REQUESTS_429 "HTTP/1.1 429 Too Many Requests\r\n"

#define INTERNAL_SERVER_ERROR_500 "HTTP/1.1 500 Internal Server Error\r\n"
#define NOT_IMPLEMENTED_501   "HTTP/1.1 501 Not Implemented\r\n"
#define BAD_GATEWAY_502       "HTTP/1.1 502 Bad Gateway\r\n"
#define SERVICE_UNAVAILABLE_503 "HTTP/1.1 503 Service Unavailable\r\n"
#define HTTP_VERSION_UNSUPPORTED_505 "HTTP/1.1 505 HTTP Version Not Supported\r\n"



enum  state {
    REQUEST_LINE,
    HEADERS,
    BODY,
    CHUNKED,
    COMPLETED,
    ERROR
};

enum clientPhase {
    WAITING_FOR_REQUEST,
    RECEIVING_HEADERS,
    RECEIVING_BODY,
    SENDING_RESPONSE,
    CGI_PROCESSING
};


class Request
{
private:
    ServerConf dummy_server;;
    std::string accumulated_data;
    std::string method;
    std::string path;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;
    state request_state;
    std::string query_params;
    size_t code;
    ServerConf &server;
    size_t tracker;
    size_t content_length_value;
    bool length_is_set;
    bool hex;
    size_t chunk_size;
    std::string extension;
    bool file_is_open;
    std::string filename;
    bool content_length_exceeded;
    bool buffer_empty;
    size_t total_body_size; 
    
    time_t last_active;
    clientPhase client_phase;
    bool is_server_selected;        

public:
    Request();
    Request(ServerConf &_server);
    void parseRequest();
    void parseRequestLine(std::string line);
    void parseHeaders(std::string line);
    void uriparser(void);
    void parseBody(std::string line);
    void parseQueryParams();
    std::string getMethod() const;
    std::string getPath() const;
    std::string getVersion() const;
    std::map<std::string, std::string> getHeaders() const;
    std::string getBody() const;
    state getRequestState() const;
    void setRequestState(state new_state);
    std::string getQueryParams() const;
    void setRequest(std::string new_request);
    int getCode();
    void setCode(int new_code);
    void SetBufferEmpty(bool value);
    bool hasCompleteLine(const std::string& data);
    std::string extractNextLine(std::string& data);
    std::string getFilename();
    bool isFileOpen();
    void preBody();
    void ParseChunked(std::string line);
    ServerConf &getServer() const;
    std::string get_extension();
    size_t total_body_size_get();
    size_t content_length_get();
    time_t getLastActive() const;
    void setLastActive(time_t new_last_active);
    void setClientPhase(clientPhase phase);
    clientPhase getClientPhase() const;
    void setServer(ServerConf &_server);
    bool isServerSelected() const;
    void setServerSelected(bool selected);
    void setExtension(const std::string& ext);
};





#endif 