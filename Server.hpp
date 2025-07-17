#ifndef SERVER_HPP
# define SERVER_HPP
# include <iostream>
# include "Request.hpp"
# include "Response.hpp"
# include <vector>
# include "ServerConf.hpp"
# include "defs.hpp"
# include "Logger.hpp"
# include "utils.hpp"

# include <sys/types.h>
# include <sys/socket.h>
#include <netinet/in.h>
#include <sys/epoll.h>

class Server
{
    public:
        Server(const ServerConf::List& confs);
        ~Server();

        void    run();
  
    private:

        Server(const Server &other);
        Server& operator=(const Server & rhs);
       
        std::vector<int> web_sockets_;
        int epollfd_;
        const ServerConf::List &confs_;
        
        void    init_();
        int assing_name_to_socket_(int listen_sock);
       
};

#endif