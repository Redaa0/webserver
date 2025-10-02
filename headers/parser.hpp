#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <cstdlib>
#include <algorithm>

#include "structs.hpp"

class Parser
{
private:
	std::vector<std::string> lines;
	long unsigned int tracker;
	std::map<std::string, bool> duplicate_flags;

public:
	Parser();
	Parser(char *filename);
	Configstruct parseConfigFile();
	std::vector<std::string> split_line(std::string &line);
	ServerConf parseServerBlock();
	RouteConf parseRouteBlock(std::vector<std::string> &tokens);
	void initializeDuplicateFlags(bool state);
	void validateMandatoryDirectives(ServerConf &server);
	void validateCgiLocation(const RouteConf& route);
};

#endif
