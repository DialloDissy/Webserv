#include <iostream>
#include <ServerConf.hpp>
#include <exception>
#include <sstream>
#include <stdlib.h>
#include <string>
#include "Request.hpp"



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

    Request test;

    if(!test.testRequest(av[1]))
        return(1);











    return (0);
}


