#include "../headers/response.hpp"
#include "../headers/active_responses.hpp"
#include "../headers/cgi.hpp"

Response::Response()
{}

Response::Response(int _fd, Request &_request) : fd(_fd), file_transfer_in_progress(false), total_content_length(0), headers_sent(false), bytes_sent(0), cgi_in_progress(false), request(_request)
{

	status_codes[0] = "";

	status_codes[200] = OK_200;
	status_codes[201] = CREATED_201;
	status_codes[202] = ACCEPTED_202;
	status_codes[204] = NO_CONTENT_204;


	status_codes[301] = MOVED_PERMANENTLY_301;
	status_codes[302] = FOUND_302;
	status_codes[304] = NOT_MODIFIED_304;
	status_codes[303] = SEE_OTHER_303;

	status_codes[400] = BAD_REQUEST_400;
	status_codes[401] = UNAUTHORIZED_401;
	status_codes[403] = FORBIDDEN_403;
	status_codes[404] = NOT_FOUND_404;
	status_codes[405] = METHOD_NOT_ALLOWED_405;
	status_codes[408] = REQUEST_TIMEOUT_408;
	status_codes[409] = CONFLICT_409;
	status_codes[411] = LENGTH_REQUIRED_411;
	status_codes[413] = PAYLOAD_TOO_LARGE_413;
	status_codes[414] = URI_TOO_LONG_414;
	status_codes[429] = TOO_MANY_REQUESTS_429;

	status_codes[500] = INTERNAL_SERVER_ERROR_500;
	status_codes[501] = NOT_IMPLEMENTED_501;
	status_codes[502] = BAD_GATEWAY_502;
	status_codes[503] = SERVICE_UNAVAILABLE_503;
	status_codes[505] = HTTP_VERSION_UNSUPPORTED_505;

	content_types["html"] = "text/html";
	content_types["htm"] = "text/html";
	content_types["css"] = "text/css";
	content_types["js"] = "application/javascript";
	content_types["mjs"] = "application/javascript";
	content_types["jpg"] = "image/jpeg";
	content_types["jpeg"] = "image/jpeg";
	content_types["png"] = "image/png";
	content_types["gif"] = "image/gif";
	content_types["bmp"] = "image/bmp";
	content_types["webp"] = "image/webp";
	content_types["svg"] = "image/svg+xml";
	content_types["ico"] = "image/x-icon";
	content_types["txt"] = "text/plain";
	content_types["json"] = "application/json";
	content_types["xml"] = "application/xml";
	content_types["pdf"] = "application/pdf";
	content_types["zip"] = "application/zip";
	content_types["tar"] = "application/x-tar";
	content_types["gz"] = "application/gzip";
	content_types["mp3"] = "audio/mpeg";
	content_types["wav"] = "audio/wav";
	content_types["ogg"] = "audio/ogg";
	content_types["mp4"] = "video/mp4";
	content_types["webm"] = "video/webm";
	content_types["avi"] = "video/x-msvideo";
	content_types["mov"] = "video/quicktime";
	content_types["csv"] = "text/csv";
	content_types["md"] = "text/markdown";
	content_types["wasm"] = "application/wasm";
	content_types["ts"] = "video/mp2t";
    content_types["m4a"] = "audio/mp4";
    content_types["flac"] = "audio/flac";
    content_types["aac"] = "audio/aac";
    content_types["midi"] = "audio/midi";
    content_types["mid"] = "audio/midi";
    content_types["aiff"] = "audio/aiff";
    content_types["aif"] = "audio/aiff";
    content_types["tiff"] = "image/tiff";
    content_types["tif"] = "image/tiff";
    content_types["apng"] = "image/apng";
    content_types["heic"] = "image/heic";
    content_types["heif"] = "image/heif";
    content_types["rtf"] = "application/rtf";
    content_types["doc"] = "application/msword";
    content_types["docx"] = "application/vnd.openxmlformats-officedocument.wordprocessingml.document";
    content_types["xls"] = "application/vnd.ms-excel";
    content_types["xlsx"] = "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet";
    content_types["ppt"] = "application/vnd.ms-powerpoint";
    content_types["pptx"] = "application/vnd.openxmlformats-officedocument.presentationml.presentation";
    content_types["odt"] = "application/vnd.oasis.opendocument.text";
    content_types["ods"] = "application/vnd.oasis.opendocument.spreadsheet";
    content_types["odp"] = "application/vnd.oasis.opendocument.presentation";
    content_types["epub"] = "application/epub+zip";
    content_types["7z"] = "application/x-7z-compressed";
    content_types["rar"] = "application/vnd.rar";
    content_types["sh"] = "application/x-sh";
    content_types["c"] = "text/x-c";
    content_types["cpp"] = "text/x-c";
    content_types["h"] = "text/x-c";
    content_types["hpp"] = "text/x-c";
    content_types["py"] = "text/x-python";
    content_types["php"] = "application/x-httpd-php";
    content_types["exe"] = "application/octet-stream";
    content_types["bin"] = "application/octet-stream";
    content_types["swf"] = "application/x-shockwave-flash";
    content_types["otf"] = "font/otf";
    content_types["ttf"] = "font/ttf";
    content_types["woff"] = "font/woff";
    content_types["woff2"] = "font/woff2";
}

RouteConf search_location(Request &request, RouteConf &route)
{
	std::vector<RouteConf> routes = request.getServer().routes;
	RouteConf best_match;
	for (size_t i = 0; i < routes.size() ; i++)
	{
		if (routes[i].path == route.redirection.second)
		{
			best_match = routes[i];
			return best_match;
		}
	}
	return best_match;
}


static bool check_redir(RouteConf &route, Request &request)
{
	if (!route.redirection.second.empty() && route.redirection.second == route.path)
	{
		return false;
	}
	std::vector<std::string> redirection_dups;
	redirection_dups.push_back(route.path);
	RouteConf redir_route = route;
	redir_route = search_location(request, redir_route);
	if (redir_route.path.empty())
	{
		return false;
	}
	int i = 0;
	while (1)
	{
		if (redir_route.redirection.second.empty())
		{
			break;
		}
		else if (!redir_route.redirection.second.empty())
		{
			if (std::find(redirection_dups.begin(), redirection_dups.end(), redir_route.path) != redirection_dups.end())
			{
				return false;
			}
			else
			{
				redirection_dups.push_back(redir_route.path);
				redir_route = search_location(request, redir_route);
				if (redir_route.path.empty())
				{
					return false;
				}
				i++;
			}
		}
	}
	request.setCode(301);
	route = redir_route;
	return true;
}

void Response::request_valide(RouteConf &route)
{
	std::vector<std::string> redirection_dups;

    
    std::vector<std::string> allowed_methods = route.allowed_methods;
    std::string method = request.getMethod();

	if (!route.path.empty())
	{
		if (std::find(allowed_methods.begin(), allowed_methods.end(), method) == allowed_methods.end())
		{
			request.setCode(405);
			return ;
		}
		if (!route.redirection.second.empty() && !check_redir(route, request))
		{
			request.setCode(500);
		}
	}


}

static RouteConf match_location(Request &request)
{
	std::string path = request.getPath();
	std::vector<RouteConf> routes = request.getServer().routes;
	RouteConf best_match;
	
	for (size_t i = 0; i < routes.size(); i++)
	{
		if ((path.compare(0, routes[i].path.size(), routes[i].path) == 0) &&
			(path[routes[i].path.size()] == '/' || path[routes[i].path.size()] == '\0'))
		{
			if (best_match.path.empty() || routes[i].path.size() > best_match.path.size())
				best_match = routes[i];
		}
	}
	if (best_match.path.empty())
	{
		for (size_t i = 0; i < routes.size(); i++)
		{
			if (routes[i].path == "/")
			{
				best_match = routes[i];
				break;
			}
		}
	}
	return best_match;
}

static bool is_cgi(Request &request, RouteConf route)
{
    if (route.cgi_path.empty() || route.cgi_extension.empty())
	{
        return false;
	}
	std::string ext = request.get_extension();
	if (ext.empty() && request.getPath()[request.getPath().length() - 1] != '/')
	{
		return false;
	}
	if (ext.empty())
    {
        if (route.index_files.empty())
            return false;
        for (size_t i = 0; i < route.index_files.size(); ++i)
        {
            std::string index_file = route.index_files[i];
            size_t dot_pos = index_file.find_last_of('.');
            if (dot_pos != std::string::npos)
            {
                std::string index_ext = index_file.substr(dot_pos);
                for (size_t j = 0; j < route.cgi_extension.size(); ++j)
                {
                    if (route.cgi_extension[j] == index_ext)
                    {
                        request.setExtension(index_ext);
						return true;
                    }
                }
            }
        }
        return false;
    }
    if (ext[0] != '.')
        ext = "." + ext;
    for (size_t i = 0; i < route.cgi_extension.size(); ++i)
    {
        if (route.cgi_extension[i] == ext)
            return true;
    }
    
    return false;
}

void Response::setCgiInProgress(bool in_progress)
{
	cgi_in_progress = in_progress;
}

bool isInvalidContentType(const std::string& content_type)
{
	std::vector<std::string> forbidden_types;
	forbidden_types.push_back("application/x-www-form-urlencoded");
	forbidden_types.push_back("multipart/form-data");
	forbidden_types.push_back("multipart/related");
	forbidden_types.push_back("multipart/mixed");
	forbidden_types.push_back("application/xml");
	forbidden_types.push_back("text/xml");
	forbidden_types.push_back("text/html");
	forbidden_types.push_back("text/css");
	forbidden_types.push_back("application/javascript");
	forbidden_types.push_back("message/rfc822");
    
	for (std::vector<std::string>::const_iterator it = forbidden_types.begin(); it != forbidden_types.end(); ++it) {
		const std::string& forbidden = *it;
        if (content_type.find(forbidden) == 0) {
            size_t pos = forbidden.length();
            if (pos == content_type.length() || 
                content_type[pos] == ';' || 
                std::isspace(content_type[pos])) {
                return true;
            }
        }
    }
    return false;
}

bool craft_response(int client_fd, Request &request, Response &response)
{
    RouteConf route = match_location(request);
	std::string old_path = route.redirection.second;

	std::string full_path;
	if (route.path.empty())
		full_path = request.getServer().root + request.getPath();
	else
	{
		std::string root = !route.root.empty() ? route.root : request.getServer().root;
		if (!root.empty() && root[root.length() - 1] != '/')
			root += '/';
		std::string trimmed = request.getPath().substr(route.path.size());
		full_path = root + trimmed;
	}
	response.setSystemPath(full_path);
	response.request_valide(route);


	if (response.request.getCode())
	{
		route.path = old_path;
		if (response.request.getCode() == 301)
		{
			std::ostringstream oss;
			oss << response.request.getServer().port;
			std::string location = "http://" + response.request.getServer().host + ":" + oss.str() + route.path;
			std::string status_line = MOVED_PERMANENTLY_301;
			std::string headers = "Location: " + location + "\r\n";
			headers += "Connection: close\r\n\r\n";
			std::string response = status_line + headers;
			ssize_t sent_bytes = send(client_fd, response.c_str(), response.size(), MSG_NOSIGNAL);
			if (sent_bytes <= 0)
			{
				perror("send");
				return false;
			}
			return true;
		}
		response.handle_error_response();
		return true;
	}


	if (is_cgi(request, route) == true)
	{
		if (!handle_cgi_response(client_fd, request, route, full_path))
		{
			response.setCgiInProgress(false);
		}
		else
		{
			response.setCgiInProgress(true);
			return true;
		}
	}
	else
	{
		if (request.getHeaders().find("content-type") != request.getHeaders().end())
		{
			if (isInvalidContentType(request.getHeaders()["content-type"]))
			{
				response.request.setCode(501);
				response.handle_error_response();
				return true;
			}
		}
		for (size_t i = 0; i < request.getServer().routes.size(); i++)
		{
		}
		if (request.getMethod() == "GET")
		{
			response.handle_get(route);
			return true;
		}
		else if (request.getMethod() == "POST")
		{
			response.handle_post(route);
			return true;
		}
		else if (request.getMethod() == "DELETE")
		{
			response.handle_delete(route);
		}
	}
	return true;
}

void Response::handle_delete(RouteConf &route)
{
	(void)route;
    
    struct stat buffer;
    int status = stat(system_path.c_str(), &buffer);
    
    if (status != 0)
    {
		if (errno == ENOENT)
		{
			request.setCode(404);
			handle_error_response();
		}
		else if (errno == EACCES)
		{
			request.setCode(403);
			handle_error_response();
		}
        return;
    }

    if (S_ISREG(buffer.st_mode))
    {
        
        std::string parent_dir = system_path.substr(0, system_path.find_last_of('/'));
        if (parent_dir.empty()) parent_dir = ".";
        
        if (access(parent_dir.c_str(), W_OK) != 0)
        {
            request.setCode(403);
            handle_error_response();
            return;
        }
        
        if (unlink(system_path.c_str()) == 0)
        {
            request.setCode(204);
            
            std::string status_line = status_codes[204];
            std::string headers = "Connection: close\r\n\r\n";
            std::string response = status_line + headers;
			ssize_t sent_bytes = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
			if (sent_bytes <= 0)
			{
				perror("send");
			}
            return;
        }
        else
        {
            if (errno == EACCES || errno == EPERM)
                request.setCode(403);
            else if (errno == ENOENT)
                request.setCode(404);
            handle_error_response();
            return;
        }
    }
    else if (S_ISDIR(buffer.st_mode))
    {
        
        DIR* dir = opendir(system_path.c_str());
        if (!dir)
        {
            if (errno == ENOENT)
				request.setCode(404);
			else if (errno == EACCES || errno == EPERM)
				request.setCode(403);
            handle_error_response();
            return;
        }
        
        struct dirent* entry;
        bool is_empty = true;
        while ((entry = readdir(dir)) != NULL)
        {
            std::string name = entry->d_name;
            if (name != "." && name != "..")
            {
                is_empty = false;
                break;
            }
        }
        closedir(dir);
        
        if (!is_empty)
        {
            request.setCode(409);
            handle_error_response();
            return;
        }
    
        std::string parent_dir = system_path.substr(0, system_path.find_last_of('/'));
        if (parent_dir.empty())
			parent_dir = ".";
        
        if (access(parent_dir.c_str(), W_OK) != 0)
        {
            request.setCode(403);
            handle_error_response();
            return;
        }
        
        if (rmdir(system_path.c_str()) == 0)
        {
            request.setCode(204);
            
            std::string status_line = status_codes[204];
            std::string headers = "Connection: close\r\n\r\n";
            std::string response = status_line + headers;
			ssize_t sent_bytes = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
			if (sent_bytes <= 0)
			{
				perror("send");
			}
            return;
        }
        else
        {
            if (errno == EACCES || errno == EPERM)
                request.setCode(403);
            else if (errno == ENOTEMPTY || errno == EEXIST)
                request.setCode(409);
            else if (errno == ENOENT)
                request.setCode(404);
            else
                request.setCode(500);
                
            handle_error_response();
            return;
        }
    }
    else
    {
        request.setCode(405);
        handle_error_response();
        return;
    }
}

Response::Response(const Response &other) :
body(other.body),
headers(other.headers),
status_codes(other.status_codes),
fd(other.fd),
data_size(other.data_size),
content_types(other.content_types),
file_transfer_in_progress(false),
total_content_length(0),
headers_sent(false),
bytes_sent(0),
system_path(other.system_path),
cgi_in_progress(other.cgi_in_progress)
{
}

Response& Response::operator=(const Response &other)
{
    if (this != &other)
    {
        body = other.body;
        headers = other.headers;
        status_codes = other.status_codes;
        fd = other.fd;
        content_types = other.content_types;
		if (file_stream.is_open())
		{
			file_stream.close();
		}
		file_transfer_in_progress = other.file_transfer_in_progress;
        total_content_length = other.total_content_length;
        bytes_sent = other.bytes_sent;
        headers_sent = other.headers_sent;
        system_path = other.system_path;
    }
    return *this;
}

void Response::setActiveResponse(int fd)
{
	active_responses[fd] = *this;
}

void Response::removeActiveResponse(int fd)
{
	std::map<int, Response>::iterator it = active_responses.find(fd);
	if (it != active_responses.end())
	{
		active_responses.erase(it);
	}
}

Response& Response::getActiveResponse(int fd)
{
	std::map<int, Response>::iterator it = active_responses.find(fd);
	if (it != active_responses.end())
	{
		return it->second;
	}
	else
	{
		static Response empty_response;
		return empty_response;
	}
}


void Response::sendResponse(std::string to_read)
{
	if (!file_transfer_in_progress)
    {
        file_stream.open(to_read.c_str(), std::ios::binary);
        if (!file_stream.is_open())
        {
			if (errno == ENOENT)
			{
				request.setCode(404);
			}
			else if (errno == EACCES)
			{
				request.setCode(403);
			}
			else
			{
				request.setCode(500);
			}
            handle_error_response();
            return;
        }

        file_stream.seekg(0, std::ios::end);
        total_content_length = file_stream.tellg();
        file_stream.seekg(0);

        file_transfer_in_progress = true;
        bytes_sent = 0;
        headers_sent = false;
        
        setActiveResponse(fd);
    }

    if (!headers_sent)
    {
        std::string status_line = status_codes[request.getCode()];
        
        std::string content_type;
        size_t index = to_read.find_last_of('.');
        if (index != std::string::npos)
        {
            std::string extension = to_read.substr(index + 1);
            if (content_types.find(extension) != content_types.end())
                content_type = content_types[extension];
            else
                content_type = "application/octet-stream";
        }

        std::string headers = "Content-Type: " + content_type + "\r\n";
		std::ostringstream oss;
		oss << total_content_length;
		headers += "Content-Length: " + oss.str() + "\r\n";
        headers += "Connection: close\r\n\r\n";

        std::string response = status_line + headers;

        ssize_t header_bytes_sent = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
        if (header_bytes_sent < 0)
        {
            return;
        }
		else if (header_bytes_sent == 0)
		{
			perror("send headers - no bytes sent");
			file_stream.close();
			file_transfer_in_progress = false;
			removeActiveResponse(fd);
			return;
		}
        headers_sent = true;
    }

    char buffer[8192];
    
    while (bytes_sent < total_content_length)
    {
        std::streamsize remaining_file_bytes = total_content_length - bytes_sent;
        std::streamsize to_read_size = std::min((std::streamsize)sizeof(buffer), remaining_file_bytes);
        
		
		if (!file_stream.is_open())
		{
			file_stream.open(to_read.c_str(), std::ios::binary);
			if (!file_stream.is_open())
			{
				request.setCode(500);
				handle_error_response();
				return;
			}
			file_stream.seekg(bytes_sent);
		}

        file_stream.read(buffer, to_read_size);
        std::streamsize bytes_read = file_stream.gcount();
        if (bytes_read <= 0)
        {
            if (file_stream.eof())
            {
                break;
            }
            else if (file_stream.fail())
            {
                break;
            }
            else
            {
                break;
            }
        }

        char* ptr = buffer;
        std::streamsize remaining = bytes_read;

        while (remaining > 0)
        {
            ssize_t sent = send(fd, ptr, remaining, MSG_NOSIGNAL);
            if (sent < 0)
            {
				file_stream.seekg(file_stream.tellg() - remaining);
                return;
            }
			else if (sent == 0)
			{
				perror("send file content - no bytes sent");
				file_stream.close();
				file_transfer_in_progress = false;
				removeActiveResponse(fd);
				return;
			}
            ptr += sent;
            remaining -= sent;
            bytes_sent += sent;
        }
    }
    file_stream.close();
    file_transfer_in_progress = false;

    removeActiveResponse(fd);
}

bool Response::isFileTransferInProgress() const {
	return file_transfer_in_progress;
}

void Response::resumeFileTransfer(const std::string& file_path) {
	if (file_transfer_in_progress) {
		sendResponse(file_path);
	}
}

std::string Response::getSystemPath() {
	return system_path;
}

void Response::list_directory(RouteConf &route)
{
	(void)route;
	DIR* dir = opendir(system_path.c_str());
	struct dirent* entry;

	std::vector<std::string> entries;
	while ((entry = readdir(dir)) != NULL)
	{
		std::string name = entry->d_name;
		if (name != "." && name != "..")
			entries.push_back(name);
	}
	closedir(dir);

	std::sort(entries.begin(), entries.end());
	for (std::vector<std::string>::iterator it = entries.begin(); it != entries.end(); ++it)
	{
	}
	std::string body = "<html><body><h1>Directory Listing</h1><ul>";
	std::string base_path = request.getPath();
	if (!base_path.empty() && base_path[base_path.length() - 1] != '/')
		base_path += '/';
	for (std::vector<std::string>::iterator it = entries.begin(); it != entries.end(); ++it)
	{
		body += "<li><a href=\"" + base_path + *it + "\">" + *it + "</a></li>";
	}
	body += "</ul></body></html>";
	std::string status_line = status_codes[200];
	std::string headers = "Content-Type: text/html\r\n";
	std::ostringstream oss;
	oss << body.size();
	headers += "Content-Length: " + oss.str() + "\r\n";
	headers += "Connection: close\r\n\r\n";
	std::string response = status_line + headers + body;
	ssize_t sent_bytes = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
	if (sent_bytes <= 0)
	{
		perror("send");
	}

}

void Response::handle_get(RouteConf &route)
{
	struct stat buffer;
	int status;

	status = stat(system_path.c_str(), &buffer);

	if (!status)
	{
		if (S_ISDIR(buffer.st_mode))
		{
			if (access(system_path.c_str(), R_OK | X_OK) != 0)
			{
				request.setCode(403);
				handle_error_response();
				return;
			}
			if (!request.getPath().empty() && request.getPath()[request.getPath().length() - 1] != '/')
			{
				request.setCode(301);
				std::string status_line = status_codes[301];
				std::ostringstream oss;
				oss << request.getServer().port;
				std::string location = "http://" + request.getServer().host + ":" + oss.str() + request.getPath() + "/";
				std::string headers = "Location: " + location + "\r\n";
				headers += "Connection: close\r\n\r\n";
				std::string response = status_line + headers;
				ssize_t sent_bytes = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
				if (sent_bytes <= 0)
				{
					perror("send");
				}
				return;
			}

			if (route.path.empty())
			{
				if (request.getServer().indexe_files.empty())
				{
					request.setCode(403);
					handle_error_response();
					return;
				}
				else
				{
					for (size_t i = 0; i < request.getServer().indexe_files.size(); i++)
					{
						std::string index_file_path = request.getServer().root + request.getServer().indexe_files[i];
						if (stat(index_file_path.c_str(), &buffer) == 0)
						{
							request.setCode(200);
							sendResponse(index_file_path);
							return;
						}
					}
					request.setCode(404);
					handle_error_response();
				}
			}
			else if (!route.index_files.empty())
			{
				for (size_t i = 0; i < route.index_files.size(); i++)
				{
					std::string index_file_path = system_path + route.index_files[i];
					if (stat(index_file_path.c_str(), &buffer) == 0)
					{
						request.setCode(200);
						sendResponse(index_file_path);
						return;
					}
				}
				request.setCode(404);
				handle_error_response();
			}
			else
			{
				if (route.autoindex)
				{
					request.setCode(200);
					list_directory(route);
					return;
				}
				else
				{
					request.setCode(403);
					handle_error_response();
				}
			}
		}
		else if (S_ISREG(buffer.st_mode))
		{
			request.setCode(200);
			sendResponse(system_path);
			return;
		}
		else
		{
			request.setCode(404);
			handle_error_response();
			return;
		}
	}
	else
	{
		request.setCode(404);
		handle_error_response();
		return;
	}
}

void Response::handle_error_response()
{
	std::string body;

	if (!request.getFilename().empty())
            unlink(request.getFilename().c_str());
    std::string status_line = status_codes[request.getCode()];
	std::string headers = "Content-Type: text/html\r\n";
	if (request.getServer().error_page.find(request.getCode()) != request.getServer().error_page.end())
	{
		std::string custom_page = request.getServer().error_page.at(request.getCode());
		if (custom_page[0] != '/')
			custom_page = "/" + custom_page;
		custom_page = request.getServer().root + custom_page;
		if (access(custom_page.c_str(), R_OK) == 0)
		{
			std::ifstream file(custom_page.c_str());
			if (file.is_open())
			{	
				std::stringstream buffer;
				buffer << file.rdbuf();
				body = buffer.str();
				file.close();
			}
		}
	}
	if (body.empty())
	{
			body = "<html><body>Something Goes Wrong recheck your request and don't be silly"
					+ std::string("<h1>") + status_codes[request.getCode()] + "</h1></body></html>";
	}
	std::ostringstream oss;
	oss << body.size();
	headers += "Content-Length: " + oss.str() + "\r\n";
	headers += "Connection: close\r\n\r\n";
	std::string response = status_line + headers + body;
	ssize_t sent_bytes = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
	if (sent_bytes <= 0)
	{
		perror("send");
	}
}



bool createDirectories(const std::string& path)
{
    if (path.empty()) return true;
    
    struct stat st;
    if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
        return true;
    
    size_t pos = path.find_last_of('/');
    if (pos != std::string::npos)
    {
        std::string parent = path.substr(0, pos);
        if (!createDirectories(parent))
        {
            return false;
        }
    }
    if (mkdir(path.c_str(), 0755) != 0)
    {
        if (errno != EEXIST)
               return false;
    }
    
    return true;
}

bool copyFile(const std::string& src, const std::string& dst)
{
	if (rename(src.c_str(), dst.c_str()) == 0)
		return true;

	std::ifstream source(src.c_str(), std::ios::binary);
	if (!source)
	{
		return false;
	}

	std::ofstream dest(dst.c_str(), std::ios::binary);
	if (!dest)
	{
		return false;
	}

	const size_t buffer_size = 8 * 1024 * 1024;
	std::vector<char> buffer(buffer_size);

	while (source)
	{
		source.read(buffer.data(), buffer.size());
		std::streamsize bytes_read = source.gcount();
		if (bytes_read <= 0)
		{
			break;
		}
		dest.write(buffer.data(), bytes_read);
		if (dest.fail())
		{
			source.close();
			dest.close();
			unlink(dst.c_str());
			return false;
		}
		if (!dest)
		{
			return false;
		}
	}

	if (source.bad() || dest.bad())
	{
		return false;
	}
	return true;
}


bool prePost(Request &request, RouteConf &route)
{
	
	if (!route.upload_enable)
	{
		request.setCode(403);
		return false;
	}
	if (route.upload_dir.empty())
	{
		request.setCode(500);
		return false;
	}
	if (access(route.upload_dir.c_str(), W_OK) != 0)
	{
		request.setCode(403);
		return false;
	}
	return true;
}






void Response::handle_post(RouteConf &route)
{
    
    if (!prePost(request, route))
    {
        handle_error_response();
        return;
    }
    
    bool has_file = request.isFileOpen();
    std::string body;
	if (!has_file && request.getBody().empty())
	{
		request.setCode(200);
		handle_success_response(route);
		return;
	}
	
	std::string filename;
	std::string filepath;
	if (has_file)
	{
		filename = request.getFilename();
        std::string temp_filename = request.getFilename();
        data_size = request.total_body_size_get();
	}
    else
    {
        body = request.getBody();
        data_size = body.length();
    }
    
    std::string relative_path;
    std::string request_path = request.getPath();
    
    
    size_t last_slash = request_path.find_last_of('/');
    if (last_slash != std::string::npos)
    {
        std::string potential_subpath = request_path;
        
        std::vector<std::string> path_parts;
        std::string temp_path = request_path;
        
        size_t start = 0;
        size_t end = 0;
        while ((end = temp_path.find('/', start)) != std::string::npos)
        {
            if (end > start)
            {
                path_parts.push_back(temp_path.substr(start, end - start));
            }
            start = end + 1;
        }
        if (start < temp_path.length())
        {
            path_parts.push_back(temp_path.substr(start));
        }
        
        if (path_parts.size() > 1)
        {
            for (size_t i = 1; i < path_parts.size(); ++i)
            {
                if (i > 1) relative_path += "/";
                relative_path += path_parts[i];
            }
        }
    }
    
    if (!relative_path.empty())
    {
        size_t last_slash_pos = relative_path.find_last_of('/');
        std::string potential_filename;
        std::string dir_part;
        
        if (last_slash_pos != std::string::npos)
        {
            potential_filename = relative_path.substr(last_slash_pos + 1);
            dir_part = relative_path.substr(0, last_slash_pos);
        }
        else
            potential_filename = relative_path;
        if (potential_filename.find('.') != std::string::npos)
        {
            filename = potential_filename;

            std::string full_dir_path = route.upload_dir;
			if (!full_dir_path.empty() && full_dir_path[full_dir_path.length() - 1] != '/')
                full_dir_path += "/";
            
            if (!dir_part.empty())
            {
                full_dir_path += dir_part;
                if (!createDirectories(full_dir_path))
                {
                    request.setCode(500);
                    handle_error_response();
                    return;
                }
                filepath = full_dir_path + "/" + filename;
            }
            else
                filepath = full_dir_path + filename;
        }
        else
        {
            std::string full_dir_path = route.upload_dir;
			if (!full_dir_path.empty() && full_dir_path[full_dir_path.length() - 1] != '/')
                full_dir_path += "/";
            full_dir_path += relative_path;
            
            
            if (!createDirectories(full_dir_path))
            {
                request.setCode(500);
                handle_error_response();
                return;
            }
            time_t now = time(0);
            std::ostringstream oss;
            oss << "upload_" << now << ".txt";
            filename = oss.str();
            
            filepath = full_dir_path + "/" + filename;
        }
    }
    else
    {
        time_t now = time(0);
        std::ostringstream oss;
        oss << "upload_" << now << ".txt";
        filename = oss.str();
        
        filepath = route.upload_dir;
		if (!filepath.empty() && filepath[filepath.length() - 1] != '/')
            filepath += "/";
        filepath += filename;
    }
    
    if (has_file)
    {
        std::string temp_filename = request.getFilename();
        
        if (!copyFile(temp_filename, filepath))
        {
            request.setCode(500);
            handle_error_response();
            return;
        }
        unlink(temp_filename.c_str());
    }
    else
    {
        std::ofstream outfile(filepath.c_str(), std::ios::binary);
        if (!outfile)
        {
            request.setCode(500);
            handle_error_response();
            return;
        }
        
        outfile.write(body.c_str(), body.length());
		if (!outfile)
		{
			request.setCode(500);
			handle_error_response();
			return;
		}
        outfile.close();
        
        if (outfile.fail())
        {
            request.setCode(500);
            handle_error_response();
            return;
        }
    }
    request.setCode(201); 
    handle_success_response(route);
}










void Response::handle_success_response(RouteConf &route)
{
	(void)route;
	std::string status_line = status_codes[request.getCode()];
	if (request.getCode() == 200)
	{
		std::string body = "<!DOCTYPE html>\n<html><head><title>Success</title></head>\n"
			"<body>\n<h2>Request Handled Successfully!</h2>\n"
			"<p><strong>Path:</strong> " + request.getPath() + "</p>\n"
			"<div style=\"margin: 20px 0;\">\n"
			"<a href=\"/\" style=\"background-color: #008CBA; color: white; padding: 10px 20px; text-decoration: none; border-radius: 4px; display: inline-block;\">Go Back</a>\n"
			"</div>\n"
			"</body></html>";
		std::string headers = "Content-Type: text/html\r\n";	
	}
	else
	{
		std::ostringstream size_stream;
		size_stream << data_size;
		std::string body = "<!DOCTYPE html>\n<html><head><title>Upload Success</title></head>\n"
			"<body>\n<h2>File Uploaded Successfully!</h2>\n"
			"<p><strong>Filename:</strong> " + filename + "</p>\n"
			"<p><strong>Size:</strong> " + size_stream.str() + " bytes</p>\n"
			"<p><strong>Location:</strong> " + filepath + "</p>\n"
			"<div style=\"margin: 20px 0;\">\n"
			"<a href=\"/\" style=\"background-color: #008CBA; color: white; padding: 10px 20px; text-decoration: none; border-radius: 4px; display: inline-block;\">Go Back</a>\n"
			"</div>\n"
			"</body></html>";

		std::ostringstream oss;
		oss << body.size();
		std::string headers = "Content-Type: text/html\r\nContent-Length: " + oss.str() + "\r\n";
	}
    std::string response = status_line + headers + "\r\n" + body;
	ssize_t sent_bytes = send(fd, response.c_str(), response.size(), MSG_NOSIGNAL);
	if (sent_bytes <= 0)
	{
		perror("send");
	}
}

void Response::setSystemPath(std::string path)
{
	system_path = path;
}

bool Response::getFileTransferInProgress() const {
	return file_transfer_in_progress;
}
bool Response::getCgiInProgress() const {
	return cgi_in_progress;
};
bool Response::isCgiInProgress() const {
	return cgi_in_progress;
}
