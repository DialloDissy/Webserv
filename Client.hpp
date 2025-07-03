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
# include "ServerConf.hpp"
# include "defs.hpp"

class Client
{
    public:
        Client(const ServerConf::List& confs);
        Client(int socket_fd, const ServerConf::List& confs);
        ~Client();
        
        bool connectionAlive() const;
        void parseRequest(); 
        void respondRequest();
        // static std::string    getStatusReason_(int status); // do function get

  
    private:
        HttpStatusCode status_code_;
        bool is_parsing_request_;
        int  socket_fd_;
        bool connection_alive_;
        Request client_request_;
        Response client_response_;

        Client(const Client &other);
        Client& operator=(const Client & rhs);
       
       typedef struct {
        int status;
        const std::string reason;
       } HttpStatus;
       static const  HttpStatus    HTTP_STATUS_CODES_[];
       
       
};

#endif