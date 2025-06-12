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
# include "Request.hpp"
# include "ServerConf.hpp"
# include <vector>

class Response
{
    public:
        Response(Request& request, int& error_code, const std::vector<ServerConf>& confs);
        ~Response();
        bool respond(int socket_fd,bool &connection_alive);
        
    private:
        Response(const Response &other);
        Response& operator=(const Response & rhs);
        
        void    routing_(int socket_fd);
        Request&  request_;

        int& error_code_;
        int server_index_;
        const std::vector<ServerConf>& confs_;
        const ServerConf::Location*   location_;
        
};

#endif