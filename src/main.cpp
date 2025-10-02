#include "../headers/parser.hpp"
#include "../headers/server.hpp"
#include "../headers/request.hpp"

int main(int ac, char **av)
{
	if (ac < 1 || ac > 2)
	{
		std::cerr << "Usage: " << av[0] << " <config_file>" << std::endl;
		return 1;
	}
	if (ac == 1)
	{
		av[1] = (char *)"config/file.conf";
	}

	try
	{
		Parser parser(av[1]);
		Configstruct config = parser.parseConfigFile();
		Server server(config);
		return 0;
	}
	catch (std::string & e)	
	{
		std::cerr << e << std::endl;
		return 1;
	}
	catch (const std::runtime_error& e)
	{
		std::cerr << e.what() << std::endl;
		return 1;
	}
}