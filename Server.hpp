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
  
        static const size_t TIMEOUT;

    private:

        Server(const Server &other);
        Server& operator=(const Server & rhs);
       
        const ServerConf::List  &confs_;
        int                     epollfd_;
        std::set<int>           web_sockets_;
        ClientManager           clients_;
        
        static const size_t     EPOLL_MAX_EVENT_;

        bool    init_();
        void    setupSignalHandlers_();

       
};

#endif