#include "../headers/request.hpp"

std::string Request::getFilename()
{
    return filename;
}

bool Request::isFileOpen()
{
    return file_is_open;
}

static std::string url_decoder(const std::string& str)
{
    std::string decoded_str;
    for (size_t i = 0; i < str.size(); ++i) {
        if (str[i] == '%') {
            if (i + 2 < str.size()) {
                std::string hex = str.substr(i + 1, 2);
                char* end_ptr = NULL;
                long decoded_char = std::strtol(hex.c_str(), &end_ptr, 16);
                if (*end_ptr == '\0' && decoded_char >= 0 && decoded_char <= 255) {
                    decoded_str += static_cast<char>(decoded_char);
                    i += 2;
                } else {
                    std::string error;
                    return  error;
                }
            } else {
                std::string error;
                return error;
            }
        } else {
            decoded_str += str[i];
        }
    }
    return decoded_str;
}

std::string random_string(size_t length)
{
    static const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(0)));
        seeded = true;
    }

    std::string result;
    result.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        result += charset[std::rand() % (sizeof(charset) - 1)];
    }
    return result;
}


std::string Request::getMethod() const
{
    return method;
}
        


std::string Request::getPath() const
{
    return path;
}

std::string Request::getVersion() const
{
    return version;
}

std::map<std::string, std::string > Request::getHeaders() const
{
    return headers;
}

std::string Request::getBody() const
{
    return body;
}

std::string Request::getQueryParams() const
{
    return query_params;
}

int Request::getCode()
{
    return code;
}

void Request::setCode(int new_code)
{
    code = new_code;
}

static bool control(std::string str)
{
    for (size_t i = 0; i < str.size(); i++) {
        if (std::iscntrl(str[i])) {
            return true;
        }
    }
    return false;
}

std::string Request::get_extension()
{
    return extension;
}

static std::string validate_path(const std::string& path)
{
    if (path.empty() || path[0] != '/')
        return "";

    std::string normalized_path;
    size_t i = 0;

    while (i < path.size())
    {
        if (path[i] == '/')
        {
            if (normalized_path.empty() || (path[i -1] && (path[i - 1] != '/' && path[i - 1] != '.')))
                normalized_path += '/';
            i++;
        }
        else if (path[i] == '.' && i + 1 < path.size() && path[i + 1] == '.' && i + 2 < path.size() && path[i + 2] == '/')
            return "";
        else if (path[i] == '.' && path[i + 1] && path[i + 1] == '/')
            i++;
        else
        {
            normalized_path += path[i];
            i++;
        }
    }
    return  (normalized_path);
}

void Request::uriparser(void)
{
    std::string validated_path;

    if (control(path))
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }
    size_t start = 0;
    size_t end = path.find('?');
    if (end != std::string::npos)
    {
        validated_path = path.substr(start, end - start);
        query_params = path.substr(end + 1);
    }
    else
    {
        validated_path = path;
        query_params = "";
    }
    validated_path = validate_path(validated_path);
    if (validated_path.empty())
    {
        code = 400;
        setRequestState(ERROR);
        return;
    }
    path = url_decoder(validated_path);
}

static bool valid_tchar(char c)
{
    return (
        c == '!'  || c == '#'  || c == '$'  || c == '%' ||
        c == '&'  || c == '\'' || c == '*'  || c == '+' ||
        c == '-'  || c == '.'  || c == '^'  || c == '_' ||
        c == '`'  || c == '|'  || c == '~'
    );
}

static bool tchar(std::string str)
{
    for (size_t i = 0; i < str.size(); i++) {
        if (!std::isalnum(str[i]) && !valid_tchar(str[i])) {
            return false;
        }
    }
    return true;
}

static std::string trim_ows(const std::string& s1, const std::string& set) 
{
    bool quote = false;
    size_t start = 0;
    size_t end = s1.size();

    while (start < end && set.find(s1[start]) != std::string::npos && !quote) {
    
        if (s1[start] == '"') {
            quote = !quote;
        }
        start++;
    }
    while (end > start && set.find(s1[end - 1]) != std::string::npos && !quote) {
        if (s1[end - 1] == '"') {
            quote = !quote;
        }
        end--;
    }
    return s1.substr(start, end - start);
}

static bool is_field_vchar(unsigned char c) {
    return (c >= 0x21 && c <= 0x7E) || (c >= 0x80);
}

static bool is_obs_text(unsigned char c) {
    return (c >= 0x80);
}



static bool is_valid_field_value(const std::string& field_value) {

    for (size_t i = 0; i < field_value.size(); ++i) 
    {  
        unsigned char c = static_cast<unsigned char>(field_value[i]);
        if (is_field_vchar(c) || is_obs_text(c) || c == ' ' || c == '\t') {
            continue;
        }
        else {
            return false; 
        }
    }
    return true;
}

Request::Request(ServerConf &_server) :
    accumulated_data(""),
    method(""),
    path(""),
    version(""),
    headers(),
    body(""),
    request_state(REQUEST_LINE),
    query_params(""),
    code(0),
    server(_server),
    tracker(0),
    content_length_value(0),
    length_is_set(false),
    hex(true),
    chunk_size(0),
    extension(""),
    file_is_open(false),
    filename(""),
    content_length_exceeded(false),
    buffer_empty(false),
    total_body_size(0),
    last_active(0),
    client_phase(),
    is_server_selected(false) {};

Request::Request() : 
    dummy_server(),
    accumulated_data(""),
    method(""),
    path(""),
    version(""),
    headers(),
    body(""),
    request_state(REQUEST_LINE),
    query_params(""),
    code(0),
    server(dummy_server),
    tracker(0),
    content_length_value(0),
    length_is_set(false),
    hex(true),
    chunk_size(0),
    extension(""),
    file_is_open(false),
    filename(""),
    content_length_exceeded(false),
    buffer_empty(false),
    total_body_size(0),
    last_active(0),
    client_phase(),
    is_server_selected(false)
{
};

void Request::setRequest(std::string new_request)
{
    if (request_state == REQUEST_LINE || request_state == HEADERS || request_state == CHUNKED)
        accumulated_data += new_request;
    else 
        accumulated_data = new_request;
}

bool Request::hasCompleteLine(const std::string& data) {
    return data.find("\n") != std::string::npos;
}

std::string Request::extractNextLine(std::string& data) {
    size_t pos = data.find("\n");
    if (pos == std::string::npos) {
        return "";
    }

    std::string line = data.substr(0, pos + 1);
    data.erase(0, pos + 1);
    return line;
}

void Request::preBody()
{
    if (method == "POST")
    {
        if (headers.find("content-length") == headers.end() && headers.find("transfer-encoding") == headers.end())
        {
            code = 411;
            return setRequestState(ERROR);
        }
        else if (headers.find("content-length") != headers.end() && headers.find("transfer-encoding") != headers.end())
        {
            code = 400;
            return setRequestState(ERROR);; 
        }
        else if (headers.find("content-length") != headers.end())
        {
            std::string content_length = headers["content-length"];
            for (size_t i = 0; i < content_length.size(); i++)
            {
                if (!std::isdigit(content_length[i]))
                {
                    code = 400;
                    return setRequestState(ERROR);
                }
            }
            char* endptr;
            errno = 0;
            unsigned long long temp_value = std::strtoull(content_length.c_str(), &endptr, 10);
            if (errno == ERANGE || temp_value > std::numeric_limits<size_t>::max()) {
                code = 413;
                return setRequestState(ERROR);
            }
            else if (*endptr != '\0')
            {
                code = 400;
                return setRequestState(ERROR);
            }
            content_length_value = static_cast<size_t>(temp_value);
            return setRequestState(BODY);
       }
        else if (headers.find("transfer-encoding") != headers.end())
        {
 
            if (headers["transfer-encoding"] != "chunked")
            {
                code = 501;
                return setRequestState(ERROR);;
            }
            return setRequestState(CHUNKED);
        }
    }
    return setRequestState(COMPLETED);
}

void Request::parseRequest() {
    while (true) 
    {
        switch (request_state) 
        {
            case REQUEST_LINE:
                if (!hasCompleteLine(accumulated_data))
                    return;
                {
                    std::string line = extractNextLine(accumulated_data);
                    parseRequestLine(line);
                }
                break;
            case HEADERS:
                while (hasCompleteLine(accumulated_data)) {
                    std::string line = extractNextLine(accumulated_data);
                    if (line == "\r\n") 
                    {
                        if (headers.find("host") == headers.end()) {
                            code = 400;
                            return setRequestState(ERROR);;
                        }
                        else 
                          preBody();
                        break;
                    }
                    else
                        parseHeaders(line);
                }
                if (request_state == HEADERS)
                    return;   
                break;           
            case BODY:
                parseBody(accumulated_data);
                return;
            case CHUNKED:
                if (!hasCompleteLine(accumulated_data)) {
                    return;
                }
                {
                    std::string line = extractNextLine(accumulated_data);
                    ParseChunked(line);
                }
                break;
            default:
                return;
        }
    }
}

state Request::getRequestState() const
{
    return request_state;
}
void Request::setRequestState(state new_state)
{
    request_state = new_state;
}


void Request::parseRequestLine(std::string line)
{
    if (line.size() < 2 || line.substr(line.size() - 2) != "\r\n")
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }
     
    line = line.substr(0, line.size() - 2);
    
    size_t start = 0;
    size_t end = line.find(' ');
    
    if (end == std::string::npos)
    {
        code = 400;
        setRequestState(ERROR);
        return;
    }
    method = line.substr(start, end);
    start = end + 1;
    end = line.find(' ', start);
    if (end == std::string::npos)
    {
        code = 400;
        setRequestState(ERROR);
        return;
    }

    path = line.substr(start, end - start);
    start = end + 1;
    version = line.substr(start);

    if (method != "GET" && method   != "POST" && method != "DELETE")
    {
        setRequestState(ERROR);
        code = 405;
        return;
    }

    if (version != "HTTP/1.1")
    {
        setRequestState(ERROR);
        code = 505;
        return;
    }
    if (path.empty())
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }
    uriparser();
    size_t index = path.find_last_of('.');
    if (index != std::string::npos)
    {
        std::string tmp = path;
        extension = tmp.substr(index + 1);
    }
    else
        extension = "";
    setRequestState(HEADERS);
}



void Request::parseHeaders(std::string line)
{

    if (line.size() < 2 || line.substr(line.size() - 2) != "\r\n")
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }

    line = line.substr(0, line.size() - 2);
    size_t start = 0;
    size_t end = line.find(':');
    if (end == std::string::npos && !line.empty())
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }
    std::string header_name = line.substr(start, end - start);
 
    if (!tchar(header_name))
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }


    std::string value = line.substr(end + 1);
    std::string trimmed_value = trim_ows(value, " \t");
    if (trimmed_value.empty())
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }
    std::transform(header_name.begin(), header_name.end(), header_name.begin(), ::tolower);
    if (!is_valid_field_value(trimmed_value))
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }

    if (headers.find(header_name) != headers.end())
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }
    headers[header_name] = trimmed_value;
    if (header_name.empty())
    {
        setRequestState(ERROR);
        code = 400;
        return;
    }
}


void Request::parseBody(std::string line)
{

           
            if (total_body_size + line.size() >= content_length_value)
            {
                size_t remaining_size = content_length_value - total_body_size;
                line = line.substr(0, remaining_size);
                content_length_exceeded = true;

            }
            if (total_body_size + line.size() >= 8000 && !file_is_open)
            {
                filename = ".webservbody" + random_string(20) + ".tmp";
                std::ofstream file(filename.c_str(), std::ios::binary);
                if (!file.is_open())
                {
                    code = 500;
                    return setRequestState(ERROR);;
                }
                file.write(body.data(), body.size());
                if (file.fail())
                {
                    code = 500;
                    file.close();
                    return setRequestState(ERROR);
                }
                file.write(line.data(), line.size());
                if (file.fail())
                {
                    code = 500;
                    file.close();
                    return setRequestState(ERROR);
                }
                file.close();
                
                body.clear();
                file_is_open = true;
                total_body_size += line.size();
            }
            else if (file_is_open)
            {
                std::ofstream file(filename.c_str(), std::ios::binary | std::ios::app);
                if (!file.is_open())
                {
                    setRequestState(ERROR);
                    code = 500;
                    return setRequestState(ERROR);;
                }
                
                file.write(line.data(), line.size());
                if (file.fail())
                {
                    code = 500;
                    file.close();
                    return setRequestState(ERROR);;
                }
                file.close();
                total_body_size += line.size();
                if (total_body_size > content_length_value)
                        content_length_exceeded = true;

            }
            else
            {
                body += line;
                total_body_size += line.size();
            }
            if (content_length_exceeded || total_body_size >= content_length_value)
                return setRequestState(COMPLETED);
            return;
}




void Request::ParseChunked(std::string line)
{

    if (line.size() < 2 || line.substr(line.size() - 2) != "\r\n")
    {
        code = 400;
        return  setRequestState(ERROR);;
    }
    line = line.substr(0, line.size() - 2);

    if (hex)
    {
        if (line.empty() || line.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
        {
            code = 400;
            return  setRequestState(ERROR);;
        }
        char* endptr;
        errno = 0;
        unsigned long long result = strtoull(line.c_str(), &endptr, 16);

        if (errno == ERANGE || *endptr != '\0' || endptr == line.c_str())
        {
            code = 400;
            return setRequestState(ERROR);;
        }
        
        chunk_size = static_cast<size_t>(result);
        if (chunk_size + total_body_size > server.max_body_size)
        {
            code = 413;
            return setRequestState(ERROR);
        }

        if (chunk_size == 0)
            return setRequestState(COMPLETED);
        hex = false; 
    }
    else
    {
        if (line.size() != chunk_size)
        {
            code = 400;
            return setRequestState(ERROR);;
        }
        if (!file_is_open && (body.size() + line.size()) >= 6000)
        {
            filename = ".webservchunked" + random_string(20) + ".tmp";
            std::ofstream file(filename.c_str(), std::ios::binary);
            if (!file.is_open())
            {
                code = 500;
                return setRequestState(ERROR);;
            }
            if (!body.empty())
            {
                file.write(body.c_str(), body.size());
                if (file.fail())
                {
                    code = 500;
                    file.close();
                    return setRequestState(ERROR);;
                }
                body.clear();
            }
            file.write(line.c_str(), line.size());
            if (file.fail())
            {
                code = 500;
                file.close();
                return setRequestState(ERROR);;
            }
            file.close();
            file_is_open = true;
        }
        else if (file_is_open)
        {
            std::ofstream file(filename.c_str(), std::ios::binary | std::ios::app);
            if (!file.is_open())
            {
                code = 500;
                return setRequestState(ERROR);;
            }
            file.write(line.c_str(), line.size());
            if (file.fail())
            {
                code = 500;
                file.close();
                return setRequestState(ERROR);;
            }
            file.close();
        }
        else
            body += line;
        total_body_size += line.size();
        hex = true;
    }
}

ServerConf &Request::getServer() const
{
    return server;
}

void Request::SetBufferEmpty(bool value)
{
    buffer_empty = value;
}

size_t Request::total_body_size_get()
{
    return total_body_size;
}

size_t Request::content_length_get()
{
    return content_length_value;
}

time_t Request::getLastActive() const
{
    return last_active;
}

void Request::setLastActive(time_t new_last_active)
{
    last_active = new_last_active;
}

void Request::setClientPhase(clientPhase phase)
{
    client_phase = phase;
}

clientPhase Request::getClientPhase() const
{
    return client_phase;
}

void Request::setServer(ServerConf &_server)
{
    server = _server;
}

bool Request::isServerSelected() const
{
    return is_server_selected;
}

void Request::setServerSelected(bool selected)
{
    is_server_selected = selected;
}

void Request::setExtension(const std::string& ext)
{
    extension = ext;
}