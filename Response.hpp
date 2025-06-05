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
# include "ServerConf.hpp"

class Response
{
    public:
        Response(std::vector<ServerConf>& conf);
        ~Response();
  
        bool respond(int socket_fd,int &error_code,bool &connection_alive);

    private:
        Response();
        Response(const Response &other);
        Response& operator=(const Response & rhs);

        std::vector<ServerConf>& conf_;
        void routing_();
        int routing_index_;

       
};

#endif