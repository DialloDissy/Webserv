#include <iostream>
#include <ServerConf.hpp>
#include <exception>





int main(int ac, char **av, char **env)
{
    (void) env;
    (void) ac;
    std::vector<ServerConf> conf;
    
    std::ifstream   ifs(av[1]);
    if (!ifs.is_open()) {
        std::cerr << "Erreur: impossible d'ouvrir le fichier " << av[1] << "\n";
        return 1;
    }
    try
    {
        std::string line;
        while (getline(ifs, line))
        {
            if (line.find("server:") != std::string::npos)
                break;
            std::cout<< "un tour " <<std::endl;
        }
        while (!ifs.eof()) {
            ServerConf server_conf(ifs);
            conf.push_back(server_conf);
        }
    }
    catch(std::exception &e){
        std::cerr << e.what() << std::endl;
        return (1);
    }
    ifs.close();
    return (0);
}

