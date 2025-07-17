#include <iostream>
#include <ServerConf.hpp>
#include <exception>
#include <sstream>
#include <stdlib.h>
#include <string>
#include "Client.hpp"
#include "CommandParser.hpp"
#include "Logger.hpp"


int main(int ac, char **av, char **env)
{
    // COMMAND PARSER TEST
    (void)env;
    CommandParser parser;
    if (!parser.parse(ac, av)) {
        return 1;
    }
    Logger::init(parser.getLogLevel(), parser.getLogFile(), parser.isQuiet());

    ServerConf::List confs;
    
    std::ifstream   ifs(parser.getConfigPath().c_str());
    if (!ifs.is_open()) {
        std::cerr << "Erreur: impossible d'ouvrir le fichier " << parser.getConfigPath() << "\n";
        return 1;
    }
    try
    {
        std::string line;
        while (getline(ifs, line))
        {
            if (line.find("server:") != std::string::npos)
                break;  
        }
        while (!ifs.eof()) {
            ServerConf server_conf(ifs);
            confs.push_back(server_conf);
            std::cout << "-----------------------------" << std::endl;
        }
    }
    catch(std::exception &e){
        std::cerr << e.what() << std::endl;
        return (1);
    }
    ifs.close();
    int socket_fd = ::open(av[2],O_NONBLOCK , O_RDONLY );
    if(socket_fd < 0)
        return(false);

    Client  client(socket_fd, confs);

    while (client.connectionAlive())
    {
        client.parseRequest();
        client.respondRequest();
    }

    Logger::shutdown();
    return (0);
}


