/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sbandaog <sbandaog@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/03 14:16:42 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/21 07:49:57 by sbandaog         ###   ########.fr       */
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
        void parseRequest(uint32_t event_mask); 
        void respondRequest(uint32_t event_mask, int epoll_fd);

        void    handleRequest(uint32_t event_mask, int epoll_fd);

        const time_t&  getStartTime() const { return start_time_; }

  
    private:
        Client();
        Client(const Client &other);
        Client& operator=(const Client & rhs);

        ClientState state_;
        time_t      start_time_;
        Request     request_;
        Response    response_;
       
};

#endif