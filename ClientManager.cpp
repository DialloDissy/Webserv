#include "ClientManager.hpp"
#include "Server.hpp"
#include "Logger.hpp"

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
    close(socket_fd);
    delete clients_list_.at(socket_fd);
    clients_list_.erase(socket_fd);
    Logger::log(LOG_DEBUG) << "Connection on socket " << socket_fd  << " closed.";
}

Client* ClientManager::at(int socket_fd) {
    return clients_list_.at(socket_fd);
}

void    ClientManager::closeOnTimeout() {
    for (ClientMap::iterator it = clients_list_.begin(); it != clients_list_.end(); )
    {
        if (std::difftime(std::time(0), it->second->getLastActivity()) > Server::TIMEOUT)
        {
            Logger::log(LOG_INFO) << it->first << " connection timeout.";
            remove((it++)->first);
        }
        else
        {
            ++it; // Advance if not erased
        }
    }
}