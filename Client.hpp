/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/03 14:16:42 by sidiallo          #+#    #+#             */
/*   Updated: 2025/06/23 21:34:27 by sidiallo         ###   ########.fr       */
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

class Client
{
    public:
        // Client(const ServerConf::List& confs);
        Client(int socket_fd, const ServerConf::List& confs);
        Client(const Client &other);
        ~Client();
        
        bool connectionAlive() const;
        void parseRequest(struct epoll_event ev); 
        void respondRequest(struct epoll_event ev, int epoll_fd);

        // const time_t&  getLastActivity() const { return last_activity_; }

  
    private:
        Client& operator=(const Client & rhs);

        HttpStatusCode  status_code_;
        int             socket_fd_;
        bool            connection_alive_;
        time_t          last_activity_;
        Request         client_request_;
        Response        client_response_;
        
    
       
};

#endif