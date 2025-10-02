#include "../headers/server.hpp"
#include "../headers/request.hpp"
#include "../headers/response.hpp"
#include "../headers/active_responses.hpp"
#include "../headers/cgi.hpp"

std::map<int, Response> active_responses;

Server::Server(Configstruct &_config)
: config(_config)
{
	for (size_t i = 0; i < config.servers.size(); i++)
	{
		config.servers[i].server_fd = -1;
		config.servers[i].addr_len = sizeof(config.servers[i].addr);
	}
	setup_server();
}

void Server::bind_socket(int i)
{
	servers[i].addr.sin_family = AF_INET; 
	if ((servers[i].addr.sin_addr.s_addr = inet_addr(config.servers[i].host.c_str())) == (in_addr_t)(-1))
	{
		perror("inet_addr");
		exit(EXIT_FAILURE);
	}
	servers[i].addr.sin_port = htons(config.servers[i].port);
	if (bind(servers[i].server_fd, (struct sockaddr *)&servers[i].addr, sizeof(servers[i].addr)) < 0)
	{
		perror("bind");
		exit(EXIT_FAILURE);
	}
}

void Server::create_socket(int i)
{
	if ((servers[i].server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)	
	{
		perror("socket");
		exit(EXIT_FAILURE);
	}
	int opt = 1;
	if (setsockopt(servers[i].server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
	{
		perror("setsockopt");
		exit(EXIT_FAILURE);
	}
	if (fcntl(servers[i].server_fd, F_SETFL, O_NONBLOCK) < 0)
	{
		perror("fcntl");
		exit(EXIT_FAILURE);
	}
}

void Server::listen_socket(int i)
{
	if (listen(servers[i].server_fd, 128) < 0)
	{
		perror("listen");
		exit(EXIT_FAILURE);
	}
	pollfd ss;
	ss.fd = servers[i].server_fd;
	ss.events = POLLIN;
	ss.revents = 0;
	fds.push_back(ss);
}

void Server::removeClient(int client_fd)
{
    cleanup_cgi_for_client(client_fd);
    clients.erase(client_fd);
    active_responses.erase(client_fd);
    client_connect_times.erase(client_fd);
    for (std::vector<struct pollfd>::iterator it = fds.begin(); it != fds.end(); ++it)
    {
        if (it->fd == client_fd)
        {
            fds.erase(it);
            break;
        }
    }
    close(client_fd);
}

void Server::checkCgiHandlers()
{  
    std::vector<int> finished_clients = check_cgi_processes();
    for (size_t i = 0; i < finished_clients.size(); ++i)
    {
        int client_fd = finished_clients[i];
        removeClient(client_fd);
    }
}

void Server::checkClientTimeouts()
{
    time_t now = time(NULL);
    std::vector<int> clients_to_remove;
    for (std::map<int, Request>::iterator it = clients.begin(); it != clients.end(); ++it)
    {
        int elapsed = now - it->second.getLastActive();
        switch (it->second.getClientPhase())
        {
            case WAITING_FOR_REQUEST:
                if (elapsed > 15)
                {
                    Response response(it->first, it->second);
                    response.request.setCode(408);
                    response.handle_error_response();
                    clients_to_remove.push_back(it->first);
                }
                break;
            case RECEIVING_HEADERS:
                if (elapsed > 15)
                {
                    Response response(it->first, it->second);
                    response.request.setCode(408);
                    response.handle_error_response();
                    clients_to_remove.push_back(it->first);
                }
                break;
            case RECEIVING_BODY:
                if (elapsed > 60)
                {
                    Response response(it->first, it->second);
                    response.request.setCode(408);
                    response.handle_error_response();
                    clients_to_remove.push_back(it->first);
                }
                break;
            case SENDING_RESPONSE:
                if (elapsed > 120)
                {  
                    clients_to_remove.push_back(it->first);
                }
                break;
            default:
                break;
        }
    }
    for (std::vector<int>::iterator it = clients_to_remove.begin(); it != clients_to_remove.end(); ++it)
    {
        removeClient(*it);
    }
}

bool Server::parse_request(int client_fd, std::string buffer)
{
    clients[client_fd].setRequest(buffer);

    if (clients[client_fd].getRequestState() != ERROR || clients[client_fd].getRequestState() != COMPLETED)
             clients[client_fd].parseRequest();
    if (clients[client_fd].getRequestState() == ERROR || clients[client_fd].getRequestState() == COMPLETED)
    {
        return true;
    }
    return false;

}

void Server::consolidateServers()
{
    for (size_t i = 0; i < servers.size(); i++)
    {
        std::ostringstream oss;
        oss << config.servers[i].port;
        std::string host_port = config.servers[i].host + ":" + oss.str();
        host_port_to_servers[host_port].push_back(i);
    }
}

void Server::setup_server()
{
    servers = config.servers;
    consolidateServers(); 
    std::set<std::string> created_sockets;
    for (size_t i = 0; i < servers.size(); i++)
    {
        std::ostringstream oss;
        oss << config.servers[i].port;
        std::string host_port = config.servers[i].host + ":" + oss.str();
        if (created_sockets.find(host_port) == created_sockets.end())
        {
            create_socket(i);
            bind_socket(i);
            listen_socket(i);
            int server_fd = servers[i].server_fd;
            fd_to_server_indices[server_fd] = host_port_to_servers[host_port];
            created_sockets.insert(host_port);
            std::cout << "\033[34mServer listening on " << config.servers[i].host 
                      << ":" << config.servers[i].port << "\033[0m" << std::endl;
        }
        else
        {
            for (size_t j = 0; j < i; j++)
            {
                if (servers[j].host == config.servers[i].host && 
                    servers[j].port == servers[i].port)
                {
                    servers[i].server_fd = servers[j].server_fd;
                    break;
                }
            }
        }
    }
    int timeout = 1000;
    while (1)
    {
        int poll_count = poll(fds.data(), fds.size(), timeout);
        if (poll_count < 0)
        {
            perror("poll");
            break;
        }
        if (poll_count == 0)
        {
            checkClientTimeouts();
            checkCgiHandlers();
            continue;
        }

        for (size_t i = 0; i < fds.size(); ++i)
        {
            if (fds[i].revents & POLLIN)
            {
                handlePollin(i);
            }
            if (fds[i].revents & POLLOUT)
            {
                handlePollout(i);
            }
            if (fds[i].revents & (POLLHUP | POLLERR | POLLNVAL))
            {
                handleDisconnection(i);
                --i;
            }
        }
    }
}

void Server::handlePollin(size_t index)
{
    bool is_listener = false;
    for (size_t j = 0; j < servers.size(); ++j)
    {
        if (fds[index].fd == servers[j].server_fd)
        {
            acceptNewConnection(j, fds[index].fd);
            is_listener = true;
            break;
        }
    }
    if (!is_listener)
    {
        handleClientData(index);
    }
}

void Server::acceptNewConnection(size_t server_index, int server_fd)
{
    (void)server_index;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);

    if (client_fd < 0)
    {
        if (errno != EAGAIN && errno != EWOULDBLOCK)
            perror("accept");
        return;
    }

    if (fcntl(client_fd, F_SETFL, O_NONBLOCK) < 0)
    {
        perror("fcntl client_fd");
        close(client_fd);
        return;
    }
    std::vector<int>& possible_servers = fd_to_server_indices[server_fd];
    int default_server_idx = possible_servers[0];
    server_conf = servers[default_server_idx];
    Request request(server_conf);
    clients.insert(std::pair<int, Request>(client_fd, request));
    struct pollfd client_pfd;
    client_pfd.fd = client_fd;
    client_pfd.events = POLLIN;
    client_pfd.revents = 0;
    fds.push_back(client_pfd);
    clients[client_fd].setLastActive(time(NULL));
    clients[client_fd].setClientPhase(WAITING_FOR_REQUEST);
}

void Server::handleClientData(size_t index)
{
    client_fd = fds[index].fd;
    if (clients.count(client_fd) && clients[client_fd].getClientPhase() == CGI_PROCESSING)
    {
        return;
    }
    int client_fd = fds[index].fd;
    char buffer[8192];
    int bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (bytes_read < 0)
    {
        return;
    }
    else if (bytes_read == 0)
    {
        removeClient(client_fd);
        return;
    }
    clients[client_fd].setLastActive(time(NULL));
    std::string data(buffer, bytes_read);
    bool request_complete = parse_request(client_fd, data);
    state parser_state = clients[client_fd].getRequestState();
    if (parser_state == BODY)
        clients[client_fd].setClientPhase(RECEIVING_BODY);
    else if (parser_state == HEADERS || parser_state == REQUEST_LINE)
        clients[client_fd].setClientPhase(RECEIVING_HEADERS);
    if (clients[client_fd].getRequestState() >= BODY && !clients[client_fd].isServerSelected())
    {
        clients[client_fd].setServerSelected(true);
        std::string host_header = clients[client_fd].getHeaders()["host"];
        if (!host_header.empty())
        {
            int server_socket_fd = clients[client_fd].getServer().server_fd;
            std::vector<int>& possible_servers = fd_to_server_indices[server_socket_fd];
            std::string hostname;
            int port = -1;
            size_t colon_pos = host_header.find(':');
            if (colon_pos != std::string::npos)
            {
                hostname = host_header.substr(0, colon_pos);
                std::istringstream iss(host_header.substr(colon_pos + 1));
                iss >> port;
            }
            else
            {
                hostname = host_header;
            }
            int best_server_idx = -1;
            int best_match_score = -1;
            for (size_t i = 0; i < possible_servers.size(); i++)
            {
                int server_idx = possible_servers[i];
                ServerConf& server = servers[server_idx];
                int score = 0;
                for (size_t j = 0; j < server.server_names.size(); j++)
                {
                    if (server.server_names[j] == hostname)
                    {
                        score = 100;
                        break;
                    }
                    else if (!server.server_names[j].empty() && server.server_names[j][0] == '*' && 
                            hostname.length() > server.server_names[j].length() - 1)
                    {
                        std::string wildcard_suffix = server.server_names[j].substr(1);
                        if (hostname.substr(hostname.length() - wildcard_suffix.length()) == wildcard_suffix)
                        {
                            score = 50;
                        }
                    }
                }
                if (score == 0 && server_idx == possible_servers[0])
                {
                    score = 15;
                }
                if (port != -1 && server.port == port)
                {
                    score += 5;
                }
                if (score > best_match_score)
                {
                    best_match_score = score;
                    best_server_idx = server_idx;
                }
            }
            if (best_server_idx != -1 && best_match_score >= 15)
            {
                ServerConf new_server_conf = servers[best_server_idx];
                clients[client_fd].setServer(new_server_conf);
            }
        }
        else
        {
            Response response(client_fd, clients[client_fd]);
            response.request.setCode(400);
            response.handle_error_response();
            handleRequestError(client_fd);
            return;
        }
    }
    if (request_complete)
    {
        handleCompletedRequest(index);
    }
}

void Server::handleCompletedRequest(size_t i)
{
    int client_fd = fds[i].fd;
    Response response(client_fd, clients[client_fd]);
    craft_response(client_fd, clients[client_fd], response);
    
    if (response.isCgiInProgress())
    {
        clients[client_fd].setClientPhase(CGI_PROCESSING);
    }
    else if (response.isFileTransferInProgress())
    {
        fds[i].events |= POLLOUT;
        active_responses[client_fd] = response;
        clients[client_fd].setClientPhase(SENDING_RESPONSE);    
    }
    else
    {
        removeClient(client_fd);
    }
}

void Server::handlePollout(size_t index)
{
    int client_fd = fds[index].fd;
    if (active_responses.find(client_fd) == active_responses.end())
    {
        fds[index].events &= ~POLLOUT;
        removeClient(client_fd);
        return;
    }
    
    Response &response = active_responses[client_fd];
    
    if (!response.isFileTransferInProgress())
    {
        active_responses.erase(client_fd);
        fds[index].events &= ~POLLOUT;
        removeClient(client_fd);
        return;
    }
    response.resumeFileTransfer(response.getSystemPath());
    clients[client_fd].setLastActive(time(NULL));
}

void Server::handleDisconnection(size_t i)
{
    int client_fd = fds[i].fd;
    removeClient(client_fd);
}

void Server::handleRequestError(int client_fd)
{
    removeClient(client_fd);
}
