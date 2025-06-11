/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/03 14:16:42 by sidiallo          #+#    #+#             */
/*   Updated: 2025/06/03 18:42:18 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CLIENT_HPP
# define CLIENT_HPP
# include <iostream>
# include "Request.hpp"
# include "Response.hpp"
class Client
{
    public:
        Client();
        ~Client();
        bool connectionAlive() const;
        Client(int socket_fd);
       void parseRequest(); 
       void respondRequest();

  
    private:
        Client(const Client &other);
        Client& operator=(const Client & rhs);
       Request client_request_;
       Response client_response_;
       int error_code_;
       bool is_parsing_request_;
       int  socket_fd_;
       bool connection_alive_;
       
       typedef struct {
        int status;
        const std::string reason;
       } HttpStatus;
       static const  HttpStatus    HTTP_STATUS_CODES_[];
       
       std::string    getStatusReason_(int status) const;
       
};

#endif