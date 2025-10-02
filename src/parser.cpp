#include "../headers/parser.hpp"

void Parser::validateMandatoryDirectives(ServerConf &server)
{
	if (duplicate_flags["host"] == false)
		throw std::string("Error: Missing mandatory directive: host");
	if (duplicate_flags["port"] == false)
		throw std::string("Error: Missing mandatory directive: port");
	if (duplicate_flags["client_max_body_size"] == false)
		server.max_body_size = 1024 * 1024;
}

void Parser::initializeDuplicateFlags(bool state)
{
	if (state)
	{
		duplicate_flags["host"] = false;
		duplicate_flags["port"] = false;
		duplicate_flags["server_names"] = false;
		duplicate_flags["error_page"] = false;
		duplicate_flags["client_max_body_size"] = false;
		duplicate_flags["server_index"] = false;
		duplicate_flags["server_root"] = false;
	}
	duplicate_flags["location_index"] = false;
	duplicate_flags["location_root"] = false;
	duplicate_flags["path"] = false;
	duplicate_flags["allowed_methods"] = false;
	duplicate_flags["autoindex"] = false;
	duplicate_flags["cgi_path"] = false;
	duplicate_flags["cgi_extension"] = false;
	duplicate_flags["upload_enable"] = false;
	duplicate_flags["upload_dir"] = false;
	duplicate_flags["redirection_code"] = false;
}

Parser::Parser(char *file)
{
	std::string filename = file;
	std::ifstream config_file(filename.c_str());
	if (!config_file.is_open())
		throw std::string("Error: Could not open config file");
	
	std::string line;
	while (std::getline(config_file, line))
	{
		size_t pos = line.find_first_not_of(" \t");
		if (pos != std::string::npos)
			line = line.substr(pos);
		if (line.empty() || line[0] == '#')
			continue;
		lines.push_back(line);
		lines.push_back("\n");
	}
}

std::vector<std::string> Parser::split_line(std::string &line)
{
	std::vector<std::string> tokens;
	std::istringstream iss(line);
	std::string token;

	while (iss >> token)
	{
		size_t semicolon_pos = token.find(';');
		if (semicolon_pos != std::string::npos)
		{
			if (semicolon_pos != token.size() - 1)
				throw std::string("Error: Unexpected characters after ';' in directive");
			token.erase(semicolon_pos);
			if (!token.empty())
				tokens.push_back(token);
			std::string extra;
			if (iss >> extra)
				throw std::string("Error: Unexpected token after ';' in directive");
			break;
		}
		tokens.push_back(token);
	}
	return tokens;
}

void Parser::validateCgiLocation(const RouteConf& route)
{
    if (route.index_files.empty() || route.cgi_extension.empty())
        return;

    std::vector<std::string> allowedCgiExts;
    allowedCgiExts.push_back(".py");
    allowedCgiExts.push_back(".php");

    for (size_t i = 0; i < route.index_files.size(); ++i)
    {
        const std::string& index_file = route.index_files[i];
        size_t dot_pos = index_file.find_last_of('.');
        
        if (dot_pos == std::string::npos)
            throw std::string("Error: Index file '" + index_file + "' in CGI location must have an extension");
        
        std::string extension = index_file.substr(dot_pos);
        bool validExtension = false;
        
        for (size_t j = 0; j < allowedCgiExts.size(); ++j)
        {
            if (extension == allowedCgiExts[j])
            {
                validExtension = true;
                break;
            }
        }

        if (!validExtension)
        {
            throw std::string("Error: Index file '" + index_file + "' in CGI location '" + route.path + "' must have .py or .php extension only");
        }
    }
    
    for (size_t i = 0; i < route.cgi_extension.size(); ++i)
    {
        bool validCgiExt = false;
        for (size_t j = 0; j < allowedCgiExts.size(); ++j)
        {
            if (route.cgi_extension[i] == allowedCgiExts[j])
            {
                validCgiExt = true;
                break;
            }
        }
        
        if (!validCgiExt)
        {
            throw std::string("Error: CGI extension '" + route.cgi_extension[i] + "' in location '" + route.path + "' is not allowed. Only .py and .php are supported");
        }
    }

	if (route.cgi_path.size() != route.cgi_extension.size())
	{
		throw std::string("Error: Mismatch between number of CGI paths and extensions in location '" + route.path + "'");
	}
}

RouteConf Parser::parseRouteBlock(std::vector<std::string> &tokens)
{
	RouteConf route;
	route.autoindex = false;
	bool isCgiLocation = false;
	if (tokens.size() != 3)
		throw std::string("Error: Invalid location directive");
	route.path = tokens[1];
	if (tokens[2] != "{")
		throw std::string("Error: Invalid location directive");
	tracker++;
	while (tracker < lines.size())
	{
		std::string& current_line = lines[tracker];
		std::vector<std::string> tokens = split_line(current_line);
		if (tokens.empty())
		{
			tracker++;
			continue;
		}
		if (tokens[0] == "}")
        {
			if (tokens.size() != 1)
				throw std::string("Error: Invalid location directive");
            if (isCgiLocation)
                validateCgiLocation(route);
			return route;
        }
		if (tokens[0] == "root")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid root directive");
			route.root = tokens[1];
			if (duplicate_flags["location_root"])
				throw std::string("Error: Duplicate root directive");
			duplicate_flags["location_root"] = true;
		}
		else if (tokens[0] == "index")
		{
			if (tokens.size() < 2)
				throw std::string("Error: Invalid index directive");
			for (size_t i = 1; i < tokens.size(); i++)
				route.index_files.push_back(tokens[i]);
			if (duplicate_flags["location_index"])
				throw std::string("Error: Duplicate index directive");
			duplicate_flags["location_index"] = true;
		}
		else if (tokens[0] == "allow_methods")
		{
			if (tokens.size() < 2)
			throw std::string("Error: Invalid allow_methods directive");
			std::vector<std::string> valid_methods;
			valid_methods.push_back("GET");
			valid_methods.push_back("POST");
			valid_methods.push_back("DELETE");
			for (size_t i = 1; i < tokens.size(); i++)
			{
				if (std::find(valid_methods.begin(), valid_methods.end(), tokens[i]) == valid_methods.end())
				throw std::string("Error: Invalid allow_methods directive");
			}
			for (size_t i = 1; i < tokens.size(); i++)
			route.allowed_methods.push_back(tokens[i]);
			if (duplicate_flags["allowed_methods"])
				throw std::string("Error: Duplicate allow_methods directive");
			duplicate_flags["allowed_methods"] = true;
		}
		else if (tokens[0] == "autoindex")
		{
			if (tokens.size() < 2)
				throw std::string("Error: Invalid autoindex directive");
			if (tokens[1] != "on" && tokens[1] != "off")
			throw std::string("Error: Invalid autoindex directive");
			route.autoindex = (tokens[1] == "on");
			if (duplicate_flags["autoindex"])
				throw std::string("Error: Duplicate autoindex directive");
			duplicate_flags["autoindex"] = true;
		}
		else if (tokens[0] == "cgi_path")
		{
			if (tokens.size() < 2)
				throw std::string("Error: Invalid cgi_path directive");
			for (size_t i = 1; i < tokens.size(); i++)
				route.cgi_path.push_back(tokens[i]);
			if (duplicate_flags["cgi_path"])
				throw std::string("Error: Duplicate cgi_path directive");
			duplicate_flags["cgi_path"] = true;
			isCgiLocation = true;
		}
		else if (tokens[0] == "cgi_ext")
		{
			if (tokens.size() < 2)
				throw std::string("Error: Invalid cgi_extension directive");
			for (size_t i = 1; i < tokens.size(); i++)
				route.cgi_extension.push_back(tokens[i]);
			if (duplicate_flags["cgi_extension"])
				throw std::string("Error: Duplicate cgi_extension directive");
			duplicate_flags["cgi_extension"] = true;
			isCgiLocation = true;
		}
		else if (tokens[0] == "upload_enable")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid upload_enable directive");
			if (tokens[1] != "on" && tokens[1] != "off")
				throw std::string("Error: Invalid upload_enable directive");
			route.upload_enable = (tokens[1] == "on");
			if (duplicate_flags["upload_enable"])
				throw std::string("Error: Duplicate upload_enable directive");
			duplicate_flags["upload_enable"] = true;
		}
		else if (tokens[0] == "upload_dir")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid upload_dir directive");
			route.upload_dir = tokens[1];
			if (duplicate_flags["upload_dir"])
				throw std::string("Error: Duplicate upload_dir directive");
			duplicate_flags["upload_dir"] = true;
		}
		else if (tokens[0] == "return")
		{
			if (tokens.size() != 3)
				throw std::string("Error: Invalid return directive");
			std::istringstream iss(tokens[1]);
			int redirection_code;
			char extra;
			if (!(iss >> redirection_code) || (iss >> extra))
				throw std::string("Error: Invalid redirection code");
			if (redirection_code < 300 || redirection_code > 399)
				throw std::string("Error: Invalid redirection code");
			route.redirection.first = redirection_code;
			if (duplicate_flags["redirection_code"])
				throw std::string("Error: Duplicate redirection_code directive");
			duplicate_flags["redirection_code"] = true;
			route.redirection.second = tokens[2];
		}
		else
			throw std::string("Error: Invalid directive in location block");
		tracker++;
	}
	throw std::runtime_error("Error: Unterminated location block, reached end of file while expecting '}'.");
}

ServerConf Parser::parseServerBlock()
{
	ServerConf server;

	while (tracker < lines.size())
	{
		std::string& current_line = lines[tracker];
		std::vector<std::string> tokens = split_line(current_line);
		if (tokens.empty())
		{
			tracker++;
			continue;
		}
		if (tokens[0] == "server" && tokens[1] == "{")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid server block");
			tracker++;
			continue;
		}
		if (tokens[0] == "listen")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid listen directive");
			std::istringstream iss(tokens[1]);
			int port;
			char extra;
			if (!(iss >> port) || (iss >> extra))
				throw std::string("Error: Invalid port number");
			if (port < 0 || port > 65535)
				throw std::string("Error: Port number out of range");
			server.port = port;
			if (duplicate_flags["port"])
				throw std::string("Error: Duplicate port directive");
			duplicate_flags["port"] = true;
		}
		else if (tokens[0] == "host")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid host directive");
			std::string str = tokens[1];
			if (str.find_first_not_of("0123456789.") != std::string::npos)
				throw std::string("Error: Invalid host address");
			size_t dot_count = 0;
			for (size_t i = 0; i < str.size(); i++)
			{
				if (str[i] == '.')
					dot_count++;
			}
			if (dot_count != 3)
				throw std::string("Error: Invalid host address");
			std::istringstream iss(str);
			std::string token;
			while (std::getline(iss, token, '.'))
			{
				std::istringstream numStream(token);
				int num;
				if (!(numStream >> num))
					throw std::string("Error: Invalid host address");
				if (num < 0 || num > 255)
					throw std::string("Error: Invalid host address");
			}
			if (iss.peek() != EOF)
				throw std::string("Error: Invalid host address");
			server.host = tokens[1];
			if (duplicate_flags["host"])
				throw std::string("Error: Duplicate host directive");
			duplicate_flags["host"] = true;
		}
		else if (tokens[0] == "server_name")
		{
			if (tokens.size() < 2)
				throw std::string("Error: Invalid server_name directive");
			for (size_t i = 1; i < tokens.size(); i++)
				server.server_names.push_back(tokens[i]);
			if (duplicate_flags["server_names"])
				throw std::string("Error: Duplicate server_name directive");
			duplicate_flags["server_names"] = true;
		}
		else if (tokens[0] == "error_page")
		{
			if (tokens.size() != 3)
				throw std::string("Error: Invalid error_page directive");
			std::istringstream iss(tokens[1]);
			int error_code;
			char extra;
			if (!(iss >> error_code) || (iss >> extra))
				throw std::string("Error: Invalid error code");
			if (error_code < 400 || error_code > 599)
				throw std::string("Error: Invalid error code");
			server.error_page[error_code] = tokens[2];
		}
		else if (tokens[0] == "client_max_body_size")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid client_max_body_size directive");
			std::istringstream iss(tokens[1]);
			size_t max_body_size;
			char extra;
			if (!(iss >> max_body_size) || (iss >> extra))
				throw std::string("Error: Invalid max body size");
			if (max_body_size <= __SIZE_MAX__)
				server.max_body_size = max_body_size;
			else
				throw std::string("Error: Max body size out of range");
			if (duplicate_flags["client_max_body_size"])
				throw std::string("Error: Duplicate client_max_body_size directive");
			duplicate_flags["client_max_body_size"] = true;
		}
		else if (tokens[0] == "index")
		{
			if (tokens.size() < 2)
				throw std::string("Error: Invalid index directive");
			for (size_t i = 1; i < tokens.size(); i++)
				server.indexe_files.push_back(tokens[i]);
			if (duplicate_flags["server_index"])
				throw std::string("Error: Duplicate index directive");
			duplicate_flags["server_index"] = true;
		}
		else if (tokens[0] == "root")
		{
			if (tokens.size() != 2)
				throw std::string("Error: Invalid root directive");
			server.root = tokens[1];
			if (duplicate_flags["server_root"])
				throw std::string("Error: Duplicate root directive");
			duplicate_flags["server_root"] = true;
		}
		else if (tokens[0] == "}")
		{
			if (tokens.size() != 1)
				throw std::string("Error: Invalid server block");
			return server;
		}
		else if (tokens[0] == "location")
		{
			RouteConf route = parseRouteBlock(tokens);
			server.routes.push_back(route);
			initializeDuplicateFlags(false);
		}
		else
		    throw std::string("Error: Invalid directive in server block");
		tracker++;
	}
	throw std::runtime_error("Error: Unterminated server block, reached end of file while expecting '}'.");
}

Configstruct Parser::parseConfigFile()
{
	Configstruct config;
	tracker = 0;

	while (tracker < lines.size())
	{
		std::string& current_line = lines[tracker];
		std::vector<std::string> tokens = split_line(current_line);
		if (tokens.empty())
		{
			tracker++;
			continue;
		}
		if (tokens[0] == "server")
		{
			ServerConf server = parseServerBlock();
			validateMandatoryDirectives(server);
			config.servers.push_back(server);
		}
		else
        {
			std::ostringstream oss;
			oss << (tracker + 1);
			throw std::runtime_error("Error on line " + oss.str() + ": Unexpected token '" + tokens[0] + "' found outside of a server block.");        }
		initializeDuplicateFlags(true);
		tracker++;
	}
	return config;
}