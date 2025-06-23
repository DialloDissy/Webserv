/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Response.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/03 14:16:42 by sidiallo          #+#    #+#             */
/*   Updated: 2025/06/03 15:14:21 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef RESPONSE_HPP
# define RESPONSE_HPP

# include <iostream>
# include <ctime>
# include "Request.hpp"
# include "ServerConf.hpp"

class Response
{
    public:
        Response(Request& request, int& error_code, const ServerConf::List& confs);
        ~Response();

        bool respond(int socket_fd,bool &connection_alive);
        
    private:
        Response(const Response &other);
        Response& operator=(const Response & rhs);
        
        void    routing_(int socket_fd);
        void    fillHeaderField_();

        Request&                    request_;
        int&                        error_code_;
        int                         server_index_;
        const ServerConf::List&             confs_;
        const ServerConf::Location*         location_;
        unsigned int                        response_status_;
        std::map<std::string,std::string>   header_fields_;
        std::string                         message_body_;
        std::string                         method_;
        std::string                         path_abs_empty_;
        std::string                         path_;

        std::string getMimeType_(std::string &path);
        std::string getAllowedMethod_();


        
};

#endif