#ifndef CONFIG_FILE_HPP
#define CONFIG_FILE_HPP

#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstdlib>
#include <poll.h>
#include <sys/stat.h>

struct RouteConf
{
	std::string path;
	std::string root;
	std::vector<std::string> index_files;
	std::vector<std::string> allowed_methods;
	bool autoindex;
	std::vector<std::string> cgi_path;
	std::vector<std::string> cgi_extension;
	bool upload_enable;
	std::string upload_dir;
	std::pair<int, std::string> redirection;
};

struct ServerConf
{
	std::string host;
	int port;
	std::vector<std::string> server_names;
	std::map<int, std::string> error_page;
	size_t max_body_size;
	std::vector<std::string> indexe_files;
	std::string root;
	std::vector<RouteConf> routes;

	int server_fd;
	struct sockaddr_in addr;
	socklen_t addr_len;
	int new_socket;
};

struct Configstruct
{
    std::vector<ServerConf> servers;
};

#endif