#ifndef SERVER_HPP
# define SERVER_HPP

# include "ClientManager.hpp"
# include "Client.hpp"
# include "ServerConf.hpp"

# include <iostream>
# include <vector>
# include <map>
# include <set>
# include "defs.hpp"
# include "Logger.hpp"
# include "utils.hpp"

# include <sys/types.h>
# include <sys/socket.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <arpa/inet.h>
#include <exception>

class Server
{
    public:
        Server(const ServerConf::List& confs);
        ~Server();

        void    run();
  
    private:

        Server(const Server &other);
        Server& operator=(const Server & rhs);
       
        std::set<int> web_sockets_;
        int epollfd_;
        const ServerConf::List &confs_;
        ClientManager   clients_;
        
        bool    init_();
        int assingNametoSocket_(int listen_sock, std::string addrip, unsigned int  port);

        static const size_t EPOLL_MAX_EVENT_ = 100;
        static const size_t SERVER_TIMEOUT_ = 20;
       
};

#endif