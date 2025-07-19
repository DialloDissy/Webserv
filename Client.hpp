/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sbandaog <sbandaog@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/03 14:16:42 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/19 05:00:50 by sbandaog         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CLIENT_HPP
# define CLIENT_HPP
# include <iostream>
# include "Request.hpp"
# include "Response.hpp"
# include <vector>
# include <ctime>
# include "ServerConf.hpp"
# include "defs.hpp"
# include <sys/epoll.h>
# include "ClientState.hpp"

class Client
{
    public:
        Client(int socket_fd, const ServerConf::List& confs);
        ~Client();
        
        bool connectionAlive() const;
        void parseRequest(struct epoll_event ev); 
        void respondRequest(struct epoll_event ev, int epoll_fd);

        void    handleRequest(struct epoll_event ev, int epoll_fd );

        const time_t&  getLastActivity() const { return state_.last_activity; }

  
    private:
        Client();
        Client(const Client &other);
        Client& operator=(const Client & rhs);

        ClientState       state_;
        Request     request_;
        Response    response_;
       
};

#endif