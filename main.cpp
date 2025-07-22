#include <iostream>
#include <ServerConf.hpp>
#include <exception>
#include <sstream>
#include <stdlib.h>
#include <string>
#include "Client.hpp"
#include "CommandParser.hpp"
#include "Logger.hpp"
#include "Server.hpp"


static bool loadConfig(CommandParser &parser, ServerConf::List &confs){

    std::ifstream   ifs(parser.getConfigPath().c_str());
    if (!ifs.is_open()) {
        std::cerr << "Webserv: impossible d'ouvrir le fichier " << parser.getConfigPath() << "\n";
        return false;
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
            Logger::log(LOG_TRACE) << "-----------------------------";
        }
    }
    catch(std::exception &e){
        std::cerr << "Webserv: " << e.what() << std::endl;
        return (false);
    }
    ifs.close();
    return(true);
}

int main(int ac, char **av)
{
    CommandParser parser;
    if (!parser.parse(ac, av)) {
        return 1;
    }

    Logger::init(parser.getLogLevel(), parser.getLogFile(), parser.isQuiet());
    
    ServerConf::List confs;
    if(!loadConfig(parser,confs)) {
        Logger::shutdown();
        return(1);
    }

    try  {
        Server  webserv(confs);
        webserv.run();
    } catch(const std::exception& e) {
        std::cerr << "Webserv: " << e.what() << std::endl;
        Logger::shutdown();
        return 1;
    }
    
    Logger::shutdown();
    return (0);
}


