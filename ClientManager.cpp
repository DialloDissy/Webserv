#include "ClientManager.hpp"

ClientManager::ClientManager(const ServerConf::List& confs): confs_(confs)
{   
}

ClientManager::~ClientManager()
{
    if (clients_list_.empty()) {
        return ;
    }

    for (ClientMap::iterator it = clients_list_.begin(); it != clients_list_.end(); ++it) {
        delete it->second;
    }
}


void    ClientManager::add(int socket_fd) {
    clients_list_[socket_fd] = new Client(socket_fd, confs_);
}

void    ClientManager::remove(int socket_fd) {
    delete clients_list_.at(socket_fd);
    clients_list_.erase(socket_fd);
}

Client* ClientManager::at(int socket_fd) {
    return clients_list_.at(socket_fd);
}
