#include "Server.hpp"



Server::Server(const ServerConf::List& confs):confs_(confs)
{
    if (!init_())
        throw::std::runtime_error("Fatal internal error");

}



static int initSocket()
{
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (listen_sock == -1)
    {
        Logger::log(LOG_ERROR) << "Error socket";
        return -1;
    }

    
    const int enable = 1;
    if (setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
    {
        Logger::log(LOG_ERROR) << "setsockopt(SO_REUSEADDR) failed";
        return -1;
    }
    return (listen_sock);
}

int Server::assingNametoSocket_(int listen_sock, std::string addrip, unsigned int  port){


    struct sockaddr_in server;
    bzero(&server, sizeof(sockaddr)); // Clear structure
    server.sin_family = AF_INET;
    
    
    if (inet_pton(AF_INET, addrip.c_str(), &server.sin_addr) <= 0) {
        Logger::log(LOG_ERROR) <<  "Invalid address or address not supported";
        return -1;
    }
    server.sin_port = htons(port);
;

    if (bind(listen_sock, (struct sockaddr *)&server, sizeof(server)) == -1)
    {
        Logger::log(LOG_ERROR) << "Error bind";
        perror("bind");
        return -1;
    }
    return 0;
}





Server::~Server(){};

bool    Server::init_()
{
    // epoll configuration
    epollfd_ = epoll_create(1); // The argument must be greater than 0 for portability
    if (epollfd_ == -1) {
        perror("epoll_create");
        return false;
    }

    ServerConf::ListenMap   ip_host_pair_added;

    for (size_t i = 0; i < confs_.size(); ++i ) {
        
        const ServerConf::ListenMap&    listen_map = confs_[i].getListenMap();
        
        for (ServerConf::ListenMap::const_iterator it = listen_map.begin() ; it != listen_map.end(); ++it ) {

            std::string ip_addr = it->first;
            unsigned int    port = it->second;


            if (ServerConf::listenPairExists(ip_host_pair_added, ip_addr, port))
                continue;


            int listen_socket = initSocket();
            if (listen_socket < 0)
                return false;

                
                // Set the socket into non-blocking mode
            setNonBlocking(listen_socket);
            
            Logger::log(LOG_DEBUG) << "ip: " << ip_addr << ", port: " << port;
            // Assigning a name to a socket
            if (assingNametoSocket_(listen_socket, ip_addr, port) != 0)
            return false;
            
            // Start listening
            if (listen(listen_socket, 128) == -1) {
                std::cout << "Error listen" << std::endl;
                return false;
            }
            
            Logger::log(LOG_DEBUG) << "ip: " << ip_addr << ", port: " << port;

            struct epoll_event ev;
            ev.events = EPOLLIN;
            ev.data.fd = listen_socket;
            if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, listen_socket, &ev) == -1) {
                perror("epoll_ctl: listen_sock");
                return false;
            }
            
            web_sockets_.insert(listen_socket); //changer listen socket en websocket
            ip_host_pair_added.insert(std::make_pair (ip_addr, port));

        }
    }
    return true;
}

void    Server::run()
{
    
    struct epoll_event events[EPOLL_MAX_EVENT_];

    Logger::log(LOG_INFO) << "Webserv is running...";
    while (true)
    {
        // Polling events for 1 ms
        int nfds = epoll_wait(epollfd_, events, EPOLL_MAX_EVENT_, 1);
        if (nfds == -1) {
            perror("epoll_wait");
            continue ;
        }
        // Closing timeout connection
        // for (std::map<int, Client>::iterator it = clients_.begin(); it != clients_.end(); )
        // {
        //     if (std::difftime(std::time(0), it->second.getLastActivity()) > SERVER_TIMEOUT_)
        //     {
        //         close(it->first);
        //         std::cout << "mini_webserv: A connection timeout." << std::endl;
        //         clients_.erase(it++); // Erase and advance
        //     }
        //     else
        //     {
        //         ++it; // Advance if not erased
        //     }
        // }

        // Handle all new events
        for (int n = 0; n < nfds; ++n) {
            int event_fd = events[n].data.fd;
            if (web_sockets_.count(event_fd)) {
                // Accept a new connection
                int client_sock = accept(event_fd, (struct sockaddr *)0, (socklen_t *)0);
                if (client_sock == -1) {
                    perror("accept");
                    continue;
                }
                setNonBlocking(client_sock);
                struct epoll_event ev;
                ev.events = EPOLLIN | EPOLLET;
                ev.data.fd = client_sock;
                if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, client_sock, &ev) == -1) {
                    perror("epoll_ctl: msgsock");
                    continue;
                }
                clients_.insert(std::make_pair(client_sock, Client(client_sock, confs_)));
                std::cout << "New connection" << std::endl;


            }
            else {
                // Display map of clients from clients_
                if (clients_.empty()) {
                    
                }
                std::cout << "Current clients:" << std::endl;
                for (std::map<int, Client>::const_iterator it = clients_.begin(); it != clients_.end(); ++it) {
                    std::cout << "Client FD: " << it->first << std::endl;
                }


                // Handle the request (persistant connection)
                clients_.at(event_fd).parseRequest(events[n]);
                
                clients_.at(event_fd).respondRequest(events[n], epollfd_);
                if (!clients_.at(event_fd).connectionAlive()) {
                    // Close the connection
                    // close(event_fd);
                    clients_.erase(event_fd);
                }
            }
        }
    }

}