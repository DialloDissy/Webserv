#ifndef CLIENT_MANAGER_HPP
# define CLIENT_MANAGER_HPP

# include "Client.hpp"
# include "ServerConf.hpp"
# include <map>


class ClientManager
{
    public:
        ClientManager(const ServerConf::List& confs);
        ~ClientManager();

        void    add(int socket_fd);
        void    remove(int socket_fd);
        void    clear();
        Client* at(int socket_fd);
        void    closeOnTimeout();
        
    private:
        typedef std::map<int, Client*> ClientMap;

        ClientManager();
        ClientManager(const ClientManager&other);
        Client& operator=(const Client & rhs);

        const ServerConf::List& confs_;
        ClientMap               clients_list_;
       
};

#endif