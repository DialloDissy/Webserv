#include "ClientManager.hpp"
#include "Server.hpp"
#include "Logger.hpp"

ClientManager::ClientManager(const ServerConf::List& confs): confs_(confs)
{   
}

ClientManager::~ClientManager()
{
    for (ClientMap::iterator it = clients_list_.begin(); it != clients_list_.end(); ++it) {
        delete it->second;
        close(it->first);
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

void    ClientManager::clear() {
    Logger::log(LOG_TRACE) << "clearing client list...";
    for (ClientMap::iterator it = clients_list_.begin(); it != clients_list_.end(); ) {
        Logger::log(LOG_TRACE) << "removing client socket #" << it->first;
        this->remove((it++)->first);
    }
}

Client* ClientManager::at(int socket_fd) {
    return clients_list_.at(socket_fd);
}

void    ClientManager::closeOnTimeout() {
    for (ClientMap::iterator it = clients_list_.begin(); it != clients_list_.end(); )
    {
        if (std::difftime(std::time(0), it->second->getStartTime()) > Server::TIMEOUT)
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