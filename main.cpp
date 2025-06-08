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
    // (void)ac;
    // (void)env;

    // std::vector<ServerConf> conf;
    
    // std::ifstream   ifs(av[1]);
    // if (!ifs.is_open()) {
    //     std::cerr << "Erreur: impossible d'ouvrir le fichier " << av[1] << "\n";
    //     return 1;
    // }
    // try
    // {
    //     std::string line;
    //     while (getline(ifs, line))
    //     {
    //         if (line.find("server:") != std::string::npos)
    //             break;  
    //     }
    //     while (!ifs.eof()) {
    //         ServerConf server_conf(ifs);
    //         conf.push_back(server_conf);
    //         std::cout << "-----------------------------" << std::endl;
    //     }
    // }
    // catch(std::exception &e){
    //     std::cerr << e.what() << std::endl;
    //     return (1);
    // }
    // ifs.close();
    // int socket_fd = ::open(av[1],O_NONBLOCK , O_RDONLY );
    // if(socket_fd < 0)
    //     return(false);

    // Client  client(socket_fd);

    // while (client.connectionAlive())
    // {
    //     client.parseRequest();
    //     client.respondRequest();
    // }
    // Request test;

    // if(!test.testRequest(av[1]))
    //     return(1);



    // COMMAND PARSER TEST
    (void)env;
    CommandParser parser;
    if (!parser.parse(ac, av)) {
        return 1;
    }
    Logger::init(parser.getLogLevel(), parser.getLogFile(), parser.isQuiet());

    Logger::log(LOG_TRACE) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_DEBUG) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_INFO) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_INFO) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_INFO) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_WARN) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_ERROR) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_UNKNOWN) << "Loaded config: " << parser.getConfigPath();
    Logger::log(LOG_LEVEL_COUNT) << "Loaded config: " << parser.getConfigPath();
    Logger::log(static_cast<LogLevel>(7)) << "Loaded config: " << parser.getConfigPath();
    Logger::log(static_cast<LogLevel>(-1)) << "Loaded config: " << parser.getConfigPath();
    // std::cout << static_cast<LogLevel>(-1) << std::endl;
    Logger::log(LOG_FATAL) << "Loaded config: " << parser.getConfigPath();

    Logger::shutdown();
    return (0);
}


