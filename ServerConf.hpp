/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConf.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/04/16 16:54:06 by sidiallo          #+#    #+#             */
/*   Updated: 2025/05/05 15:41:38 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVERCONF_HPP
# define SERVERCONF_HPP
# include <iostream>
# include <map>
# include <vector>
# include <stdlib.h>
# include <string>
# include <sstream>
# include <fstream>
# include <exception>
# include <sstream>
# include <string>
# include <cstdlib>
# include <cctype>
# include <sstream>
# include <stdlib.h>
# include <limits.h>

class ServerConf
{
    public:
        ServerConf();
        ~ServerConf();
        ServerConf(const ServerConf &other);
        ServerConf& operator=(const ServerConf & rhs);
        ServerConf(std::ifstream& ifs);
    

        class ParsingConfException: public std::exception {
            public:
                virtual const char*	what() const throw();
            };
        
    private:
        std::map<std::string,unsigned int> listen_; // TODO: attention overflow int
        // TODO: peut-etre gerer la limite port TCP dans le parsing
        bool    parse_status_;
        std::string autoindex_;
        std::string server_name_;
        int         client_max_body_size_;
        std::string allowed_methods_;
        std::string root_;
        std::string index;
        std::map<unsigned int, std::string> error_pages_;
        std::map<std::string, std::map<std::string,std::string> > location_;
        
        
        bool parseConf_(std::ifstream& ifs);
        void handleServerName_(std::string line);
        void handleListen_(std::string line);
        bool  intType(const std::string &port);
        void clientBodySize(std::string line);
        std::string handleIndex_(std::string line);        
        std::string handleRoot(std::string line);        
        std::string handleMethods_(std::string line);
        void handleErrorPage_(std::string line);
            
    
    
};


#endif