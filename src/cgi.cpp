#include "../headers/cgi.hpp"
#include "../headers/request.hpp"

std::string to_uppercase(const std::string& str)
{
    std::string upper = str;
    std::replace(upper.begin(), upper.end(), '-', '_'); 
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    return upper;
}

CgiHandler::CgiHandler(const Request& request, const RouteConf& route, const std::string& full_path)
    : request_(request), route_(route), pid(-1), script_path(full_path), done(false)
{
    in_pipe[0] = in_pipe[1] = out_pipe[0] = out_pipe[1] = -1;
    start_time = 0;
    last_activity_time = 0;
}

CgiHandler::~CgiHandler()
{
    close_pipes();
    if (pid > 0 && !done)
    {
        kill(pid, SIGKILL);
        waitpid(pid, NULL, 0);
    }
}

void CgiHandler::close_pipes()
{
    if (in_pipe[0] != -1)
    {
        close(in_pipe[0]);
        in_pipe[0] = -1;
    }
    if (in_pipe[1] != -1)
    {
        close(in_pipe[1]);
        in_pipe[1] = -1;
    }
    if (out_pipe[0] != -1)
    {
        close(out_pipe[0]);
        out_pipe[0] = -1;
    }
    if (out_pipe[1] != -1)
    {
        close(out_pipe[1]);
        out_pipe[1] = -1;
    }
}

bool CgiHandler::send_data()
{
    if (in_pipe[1] == -1)
    {
        return true;
    }
    const std::string& body = request_.getBody();
    if (!request_.isFileOpen())
    {
        if (body.empty() )
        {
            close(in_pipe[1]);
            in_pipe[1] = -1;
            return true;
        }
        size_t total_written = 0;
        ssize_t written;
        while (total_written < body.size())
        {
            written = write(in_pipe[1], body.c_str() + total_written, body.size() - total_written);
            if (written == -1)
            {
                close(in_pipe[1]);
                in_pipe[1] = -1;
                return false;
            }
            else if (written == 0)
            {
                close(in_pipe[1]);
                in_pipe[1] = -1;
                return true;
            }
            update_activity_time();
            total_written += written;
        }
        close(in_pipe[1]);
        in_pipe[1] = -1;
    }
    return true;
}

void CgiHandler::setup_env()
{
    env.clear();
    extern char** environ;
    for (char** var = environ; *var; var++)
    {
        std::string s(*var);
        size_t pos = s.find('=');
        if (pos != std::string::npos)
            env[s.substr(0, pos)] = s.substr(pos + 1);
    }
    std::string url_path = request_.getPath();
    env["REQUEST_METHOD"] = request_.getMethod();
    env["SERVER_PROTOCOL"] = "HTTP/1.1";
    env["GATEWAY_INTERFACE"] = "CGI/1.1";
    env["SERVER_SOFTWARE"] = "webserv/1.0";
    env["SCRIPT_FILENAME"] = script_path;
    env["PATH_INFO"] = script_path;
    env["SCRIPT_NAME"] = url_path;
    env["QUERY_STRING"] = request_.getQueryParams();
    env["REDIRECT_STATUS"] = "200";
    if (!route_.cgi_path.empty())
    {
        handler_path = "";
        for (size_t i = 0; i < route_.cgi_extension.size(); ++i)
        {
            if (route_.cgi_extension[i] == (request_.get_extension()))
            {
                handler_path = route_.cgi_path[i];
                break;
            }
            else if (route_.cgi_extension[i] == ("." + request_.get_extension()))
            {
                handler_path = route_.cgi_path[i];
                break;
            }
        }
        env["PATH_TRANSLATED"] = handler_path;
    }
    std::map<std::string, std::string> headers = request_.getHeaders();
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); 
         it != headers.end(); ++it)
    {
        std::string env_name = to_uppercase(it->first);
        if (env_name == "CONTENT_LENGTH" || env_name == "CONTENT_TYPE")
            env[env_name] = it->second;
        else
        {
            if (env_name == "COOKIE")
                continue;
            env["HTTP_" + env_name] = it->second;
        }
    }
}

void CgiHandler::clean_env_array(char** envp)
{
    if (!envp)
        return;
    for (int i = 0; envp[i]; i++)
        delete[] envp[i];
    delete[] envp;
}

char** CgiHandler::map_to_arr()
{
    char **envp = new char*[env.size()+1];
    int i = 0;
    for(std::map<std::string, std::string>::const_iterator it = env.begin(); it != env.end(); ++it)
    {
        std::string str = it->first + "=" + it->second;
        envp[i] = new char[str.size() + 1];
        std::strcpy(envp[i], str.c_str());
        i++;
    }
    envp[i] = NULL;
    return envp;
}

void CgiHandler::setup_child_process()
{
    std::string script_dir;
    size_t last_slash = script_path.find_last_of('/');
    if (last_slash != std::string::npos)
        script_dir = script_path.substr(0, last_slash);
    else
        script_dir = route_.root.empty() ? "." : route_.root;
    
    if (chdir(script_dir.c_str()) == -1)
    {
        std::exit(1);
    }

    if (!request_.isFileOpen())
    {
        if (dup2(in_pipe[0], STDIN_FILENO) == -1)
        {
            std::exit(1);
        }
    }
    else
    {
        int fd = open(request_.getFilename().c_str(), O_RDONLY);
        if (fd < 0)
            exit(EXIT_FAILURE);
        if (dup2(fd, STDIN_FILENO) < 0)
        {
            std::exit(1);
        }
        close(fd);
    }
    if (dup2(out_pipe[1], STDOUT_FILENO) == -1)
    {
        std::exit(1);
    }
    close(in_pipe[0]);
    close(in_pipe[1]);
    close(out_pipe[0]);
    close(out_pipe[1]);


    char **envp = map_to_arr();
    const char *av[] = {handler_path.c_str(), script_path.c_str(), NULL};

    execve(handler_path.c_str(), (char* const*)av, envp);
    
    clean_env_array(envp);
    std::exit(1);
}

bool CgiHandler::launch_script()
{
    if(pipe(in_pipe) == -1 || pipe(out_pipe) == -1)
    {
        return false;
    }
    fcntl(in_pipe[1], F_SETFL, O_NONBLOCK);
    fcntl(out_pipe[0], F_SETFL, O_NONBLOCK);

    pid = fork();
    if(pid == -1)
    {
        close(in_pipe[0]);
        close(in_pipe[1]);
        close(out_pipe[0]);
        close(out_pipe[1]);
        return false;
    }
    if(pid == 0)
    {
        setup_child_process();
        std::exit(1);
    }
    close(in_pipe[0]);
    close(out_pipe[1]);
    in_pipe[0] = -1;
    out_pipe[1] = -1;
    return true;
}

bool CgiHandler::is_done()
{
    if (done)
        return true;

    int status;
    pid_t result = waitpid(pid, &status, WNOHANG);

    if (result == 0)
        return false;
    else if (result == pid)
    {
        done = true;
        return true;
    }
    else if (result == -1)
    {
        done = true;
        return true;
    }
    done = true;
    return true;
}

bool CgiHandler::read_output()
{
    if (out_pipe[0] == -1)
    {
        return true;
    }

    char buffer[4096];
    ssize_t bytes_read;
    bool data_available = false;
    while((bytes_read = read(out_pipe[0], buffer, sizeof(buffer))) > 0)
    {
        output_.append(buffer, bytes_read);
        data_available = true;
    }
    if(data_available) 
        update_activity_time(); 
    if (bytes_read <= 0)
    {
        if (bytes_read == 0)
        {
            close(out_pipe[0]);
            out_pipe[0] = -1;
        }
        return true;
    }

    return true;
} 

bool CgiHandler::handle_io()
{
    if(request_.getMethod() == "POST")
    {
        if(!send_data())
        {
            return false;
        }
    }
    else
    {
        if (in_pipe[1] != -1)
        {
            close(in_pipe[1]);
            in_pipe[1] = -1;
        }
    }
    
    if(!read_output())
    {
        return false;
    }
    return true;
}

bool CgiHandler::execute()
{
    setup_env();
    if(!launch_script())
    {
        return false;
    }

    start_time = time(NULL);
    last_activity_time = start_time;

    if(!handle_io())
    {
        return false;
    }
    return true;
}

const std::string& CgiHandler::get_output() const
{
    return output_;
}

CgiHandler& CgiHandler::operator=(const CgiHandler& other)
{
	if (this != &other)
	{
		done = other.done;
	}
	return *this;
}

CgiHandler::CgiHandler()
	: request_(Request()), route_(RouteConf()), pid(-1), done(false)
{
	in_pipe[0] = in_pipe[1] = out_pipe[0] = out_pipe[1] = -1;
}

ssize_t send_all(int sockfd, const void* buffer, size_t length)
{
    size_t total_sent = 0;
    const char* ptr = static_cast<const char*>(buffer);
    while (total_sent < length)
    {
        ssize_t sent = send(sockfd, ptr + total_sent, length - total_sent, MSG_NOSIGNAL);
        if (sent < 0)
            continue;
        else if (sent == 0)
            break;
        total_sent += sent;
    }
    return total_sent;
}

static std::map<int, CgiHandler *> cgi_map;
void cleanup_cgi_for_client(int client_fd)
{
    if (cgi_map.count(client_fd)) {
        delete cgi_map[client_fd];
        cgi_map.erase(client_fd);
    }
}

std::string toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

int findContentLength(const std::string& headers) {
    std::istringstream header_stream(headers);
    std::string line;
    
    while (std::getline(header_stream, line)) {
        size_t colon_pos = line.find(':');
        if (colon_pos != std::string::npos) {
            std::string header_name = trim(toLower(line.substr(0, colon_pos)));
            std::string header_value = trim(line.substr(colon_pos + 1));
            
            if (header_name == "content-length") {
                return atoi(header_value.c_str());
            }
        }
    }
    return -1;
}

void generate_response(std::string& output) {
    if (output.empty()) {
        output = "HTTP/1.1 200 OK\r\n";
        output += "Content-Type: text/html\r\n";
        output += "\r\n";
        return;
    }
    size_t header_end_pos = output.find("\r\n\r\n");
    bool uses_crlf = true;
    
    if (header_end_pos == std::string::npos) {
        header_end_pos = output.find("\n\n");
        uses_crlf = false;
        if (header_end_pos == std::string::npos) {
            std::string body = output;
            output = "HTTP/1.1 200 OK\r\n";
            output += "Content-Type: text/html\r\n";
            std::ostringstream cl_stream;
            cl_stream << body.length();
            output += "Content-Length: " + cl_stream.str() + "\r\n";
            output += "\r\n";
            output += body;
            return;
        }
    }
    
    std::string headers = output.substr(0, header_end_pos);
    std::string body;
    
    if (uses_crlf) {
        body = output.substr(header_end_pos + 4);
    } else {
        body = output.substr(header_end_pos + 2);
    }
    bool has_http_response = (headers.find("HTTP/") != std::string::npos);
    int content_length = findContentLength(headers);
    bool has_content_length = (content_length >= 0);
    std::string final_output;
    if (!has_http_response) {
        final_output = "HTTP/1.1 200 OK\r\n";
    }
    if (!headers.empty()) {
        final_output += headers;
        if (headers[headers.length()-1] != '\n') {
            final_output += "\r\n";
        }
    } else if (has_http_response) {
        final_output += "Content-Type: text/html\r\n";
    }
    
    if (!has_content_length && !body.empty()) {
        std::ostringstream cl_stream;
        cl_stream << body.length();
        final_output += "Content-Length: " + cl_stream.str() + "\r\n";
    }
    final_output += "\r\n";
    if (has_content_length) {
        if (static_cast<int>(body.length()) >= content_length) {
            final_output += body.substr(0, content_length);
        } else {
            final_output += body;
        }
    } else {
        final_output += body;
    }
    output = final_output;
}


std::vector<int> check_cgi_processes()
{
    std::vector<int> finished_clients;
    if (cgi_map.empty()) {
        return finished_clients;
    }
    time_t now = time(NULL);
    std::vector<int> fds_to_check;
    for (std::map<int, CgiHandler *>::iterator it = cgi_map.begin(); it != cgi_map.end(); ++it) {
        fds_to_check.push_back(it->first);
    }

    for (size_t i = 0; i < fds_to_check.size(); ++i)
    {
        int client_fd = fds_to_check[i];
        if (cgi_map.find(client_fd) == cgi_map.end()) {
            continue;
        }
        
        CgiHandler* cgi = cgi_map[client_fd];
        bool timed_out = false;
        std::string reason;
        if (now - cgi->get_start_time() > 300) {
            reason = "total execution timeout";
            timed_out = true;
        }
        else if (now - cgi->get_last_activity_time() > 20) {
            reason = "idle timeout";
            timed_out = true;
        }
        if (timed_out) {
            kill(cgi->get_pid(), SIGKILL);
            waitpid(cgi->get_pid(), NULL, 0);

            Response response(client_fd, cgi->get_request());
            response.request.setCode(408);
            response.handle_error_response();
            
            finished_clients.push_back(client_fd);
            delete cgi;
            cgi_map.erase(client_fd);
            continue;
        }
        cgi->handle_io();
        if (cgi->is_done())
        {
            std::string output = cgi->get_output();
            generate_response(output);
            send_all(client_fd, output.c_str(), output.size());
            finished_clients.push_back(client_fd);
            delete cgi;
            cgi_map.erase(client_fd);
        }
    }
    return finished_clients;
}

bool handle_cgi_response(int client_fd, Request& request, const RouteConf& route, std::string full_path)
{
    if (route.index_files.size() > 0 && request.getMethod() == "GET" && request.getPath()[request.getPath().length() - 1] == '/')
        full_path += route.index_files[0];

    if (!(access(full_path.c_str(), F_OK) == 0 && access(full_path.c_str(), R_OK) == 0))
    {
        Response response(client_fd, request);
        response.request.setCode(404);
        response.handle_error_response();
        return false;
    }
    if (cgi_map.count(client_fd))
    {
        return false;
    }
    CgiHandler *cgi = new CgiHandler(request, route, full_path);

    if (cgi->execute())
    {
        cgi_map[client_fd] = cgi;
        return true;
    }
    else
    {
        Response response(client_fd, request);
        response.request.setCode(500);
        response.handle_error_response();
        delete cgi;
        return false;
    }
}

bool CgiHandler::getDone() const
{
    return done;
}
pid_t CgiHandler::get_pid() const
{
    return pid;
}

time_t CgiHandler::get_start_time() const
{
    return start_time;
}

time_t CgiHandler::get_last_activity_time() const
{
    return last_activity_time;
}

void CgiHandler::update_activity_time()
{
    last_activity_time = time(NULL);
}

Request &CgiHandler::get_request()
{
    return request_;
}
