#include "Server.hpp"



Server::Server(const ServerConf::List& confs):confs_(confs)
{   
    init_();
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

int Server::assing_name_to_socket_(int listen_sock)
{





    struct sockaddr_in server;


    bzero(&server, sizeof(sockaddr)); // Clear structure
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(listen_sock, (struct sockaddr *)&server, sizeof(server)) == -1)
    {
        std::cout << "Error bind" << std::endl;
        perror("bind");
        return -1;
    }
    return 0;
}








Server::~Server(){};

void    Server::init_()
{
    //    int socket_fd = ::open(av[2],O_NONBLOCK , O_RDONLY );
    //     if(socket_fd < 0)
    //         return(false);
    // Initialize socket
    ServerConf::ListenMap   ip_host_pair_added;

    for (size_t i = 0; i < confs_.size(); ++i ) {
        
        const ServerConf::ListenMap&    listen_map = confs_[i].getListenMap();
        
        for (ServerConf::ListenMap::const_iterator it = listen_map.begin() ; it != listen_map.end(); ++it ) {

            std::string ip_addr = it->first;
            unsigned int    port = it->second;

            int listen_socket = initSocket()
            if (listen_socket < 0)
                return 1;
            // Set the socket into non-blocking mode
            setNonBlocking(listen_socket);
            // Assigning a name to a socket
            struct sockaddr_in server;
            if (assingNametoSocket_(listen_socket, ip_addr, port) != 0)
            return 2;
            // Start listening
            if (listen(listen_sock, 5) == -1) {
                std::cout << "Error listen" << std::endl;
                return 3;
            }
            web_sockets_.push_back(listen_socket); //changer listen socket en websocket
            if (display_socket_port(server, listen_sock) != 0)
                return 4;
        
            // epoll configuration
            int epollfd = epoll_create(1); // The argument must be greater than 0 for portability
            if (epollfd == -1) {
                perror("epoll_create");
                return 5;
            }
            struct epoll_event ev, events[MAX_EVENTS];
            ev.events = EPOLLIN;
            ev.data.fd = listen_sock;
            if (epoll_ctl(epollfd, EPOLL_CTL_ADD, listen_sock, &ev) == -1) {
                perror("epoll_ctl: listen_sock");
                return 6;
            }
        }
    }
    // T
}

void    Server::run()
{
 

    Client  client(socket_fd, confs);

    while (client.connectionAlive())
    {
        client.parseRequest();
        client.respondRequest();
    }
}