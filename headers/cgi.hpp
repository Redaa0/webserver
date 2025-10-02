#ifndef CGI_H
#define CGI_H

#include <string>
#include <map>
#include <sys/poll.h>
#include <signal.h>
#include <algorithm>
#include <sys/wait.h>
#include "request.hpp"
#include "response.hpp"

class CgiHandler
{
private:
    void setup_env();
    std::map<std::string, std::string> env;
    Request request_;
    RouteConf route_;
    bool launch_script();
    pid_t pid;
    std::string handler_path;
    std::string script_path;
    std::string output_;
    int in_pipe[2];
    int out_pipe[2];
    bool done;
    time_t start_time;
    time_t last_activity_time;

public:
    CgiHandler();
    CgiHandler(const Request& request, const RouteConf& route);
    CgiHandler(const Request& request, const RouteConf& route, const std::string& full_path);
    CgiHandler &operator=(const CgiHandler&);
    ~CgiHandler();
    bool execute();
    bool handle_io();
    const std::string& get_output() const;
    bool is_done();
    void close_pipes();
    void setup_child_process();
    char** map_to_arr();
    bool send_data();
    bool read_output();
    void clean_env_array(char** envp); 
    bool getDone() const;
    pid_t get_pid() const;
    time_t get_start_time() const;
    time_t get_last_activity_time() const;
    void update_activity_time();
    Request &get_request();
};

std::map<std::string, std::string> parse_cookies(const std::string& cookie_header);
bool handle_cgi_response(int client_fd, Request& request, const RouteConf& route, std::string full_path);
void cleanup_cgi_for_client(int client_fd);
std::vector<int> check_cgi_processes();

#endif