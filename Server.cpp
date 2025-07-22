#include "Server.hpp"
#include <csignal>

volatile sig_atomic_t   g_shutdown_requested;

const size_t Server::TIMEOUT = 120; //seconds
const size_t Server::EPOLL_MAX_EVENT_ = 100;

Server::Server(const ServerConf::List& confs):
    confs_(confs),
    epollfd_(-1),
    clients_(confs)
{
    if (!init_())
        throw::std::runtime_error("Fatal error during server initialization");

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

static int assingNametoSocket(int listen_sock, std::string addrip, unsigned int  port){


    struct sockaddr_in server;
    bzero(&server, sizeof(sockaddr)); // Clear structure
    server.sin_family = AF_INET;
    
    if (inet_pton(AF_INET, addrip.c_str(), &server.sin_addr) <= 0) {
        Logger::log(LOG_ERROR) <<  "Invalid address or address not supported";
        return -1;
    }
    server.sin_port = htons(port);

    if (bind(listen_sock, (struct sockaddr *)&server, sizeof(server)) == -1)
    {
        Logger::log(LOG_ERROR) << "bind: " << strerror(errno);
        return -1;
    }
    return 0;
}

static void    signalHandler(int sig) {
    (void)sig;
    g_shutdown_requested = 1;
}

void    Server::setupSignalHandlers_() {
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    signal(SIGPIPE, SIG_IGN);
}

Server::~Server(){
    for (std::set<int>::iterator it = web_sockets_.begin(); it != web_sockets_.end(); ++it) {
        close(*it);
    }
    if (epollfd_ != -1) {
        close(epollfd_);
    }
    Logger::log(LOG_INFO) << "Server resources cleaned up";
}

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
            if (assingNametoSocket(listen_socket, ip_addr, port) != 0)
                return false;
            
            // Start listening
            if (listen(listen_socket, 128) == -1) {
                std::cout << "Error listen" << std::endl;
                return false;
            }
            
            Logger::log(LOG_DEBUG) << "ip: " << ip_addr << ", port: " << port;

            if (!epollAddEvent(epollfd_, listen_socket, EPOLLIN)) {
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
    setupSignalHandlers_();

    while (!g_shutdown_requested)
    {
        clients_.closeOnTimeout();

        // Polling events for 100 ms
        int nfds = epoll_wait(epollfd_, events, EPOLL_MAX_EVENT_, 100);
        if (nfds == -1) {
            Logger::log(LOG_WARN) << "epoll_wait: " << strerror(errno);
            continue ;
        }

        // Handle all new events
        for (int n = 0; n < nfds && !g_shutdown_requested; ++n) {
            int event_fd = events[n].data.fd;
            if (web_sockets_.count(event_fd)) {
                // Accept a new connection
                int client_sock = accept(event_fd, (struct sockaddr *)0, (socklen_t *)0);
                if (client_sock == -1) {
                    perror("accept");
                    continue;
                }
                setNonBlocking(client_sock);
                if (!epollAddEvent(epollfd_, client_sock, EPOLLIN)) {
                    continue;
                }
                
                try{
                    Logger::log(LOG_DEBUG) << "New connection on socket " << client_sock;
                    clients_.add(client_sock);
                }
                catch (std::bad_alloc &e)
                {
                    Logger::log(LOG_WARN) << "Bad alloc";
                    clients_.clear();
                    break;
                }       


            }
            else {
                uint32_t event_mask = events[n].events;
                // Handle the request (persistant connection)
                // clients_.at(event_fd)->parseRequest(events[n]);
                // clients_.at(event_fd)->respondRequest(events[n], epollfd_);
                try{
                    clients_.at(event_fd)->handleRequest(event_mask, epollfd_);
                     Logger::log(LOG_TRACE)  << "New connection";
                }
                catch (std::bad_alloc &e)
                {
                    clients_.clear();
                    break;
                }       

                if (!clients_.at(event_fd)->connectionAlive()) {
                    clients_.remove(event_fd);
                }
            }
        }
    }
    Logger::log(LOG_INFO) << "Shutdown signal received, cleaning up...";

}