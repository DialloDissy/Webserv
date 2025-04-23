#include <iostream>
#include <ServerConf.hpp>
#include <exception>





int main()
{
    std::ifstream   ifs("myconf.conf");
    std::vector<ServerConf> conf;
    try
    {
        // std::string line;
        // while (getline(ifs, line))
        // {
        //     if (line.find("server:") != std::string::npos)
        //         break;
        // }
        while (!ifs.eof()) {
            ServerConf server_conf(ifs);
            conf.push_back(server_conf);
        }
    }
    catch(std::exception &e){
        std::cerr << e.what() << std::endl;
        return (1);
    }
    std::cout << "Hello world!" << std::endl;
    return (0);
}

