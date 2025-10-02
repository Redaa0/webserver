#ifndef SERVER_HPP
#define SERVER_HPP

#include "structs.hpp"
#include "request.hpp"
#include "response.hpp"
#include <set>

class Server
{
private:
    std::map<int, time_t> client_connect_times;
    Configstruct &config;
    std::vector<ServerConf> servers;
    std::vector<struct pollfd> fds;
    int client_fd;
    std::map<int, Request> clients;
    
    std::map<std::string, std::vector<int> > host_port_to_servers;
    std::map<int, std::vector<int> > fd_to_server_indices;
    ServerConf server_conf;

public:
    Server(Configstruct &config);
    void setup_server();
    void create_socket(int i);
    void bind_socket(int i);
    void listen_socket(int i);
    bool parse_request(int client_fd, std::string buffer);
    void cleanup_client(int client_fd, int fds_index);
    void checkClientTimeouts();
    void removeClient(int client_fd);
    void handlePollin(size_t index);
    void handlePollout(size_t index);
    void acceptNewConnection(size_t index, int fd);
    void handleClientData(size_t index);
    void handleCompletedRequest(size_t index);
    void handleDisconnection(size_t i);
    void handleRequestError(int client_fd);
    void consolidateServers();
    void checkCgiHandlers();
};

#endif