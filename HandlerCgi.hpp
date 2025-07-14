/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 14:54:18 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/09 17:26:23 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HANDLERCGI_HPP
# define HANDLERCGI_HPP

# include <iostream>
# include <map>
#include "Request.hpp"
# include "defs.hpp"
#include <unistd.h>
#include <sys/wait.h>

class HandlerCgi
{
    public:
        struct CgiData
        {
            std::string method;           // Méthode HTTP (GET, POST, etc.)
            std::string host;             // Hôte (ex: www.example.com)
            std::string ip_address;       // Adresse IP du client
            int port;                     // Port (ex: 80, 443)
            std::string path;             // Chemin de la requête (ex: /index.html)
            std::string query;            // Paramètres de requête (ex: ?id=10)
            std::string script_path;      // Chemin du script si applicable
            std::string extra_path;       // Chemin supplémentaire
            std::string root;             // Répertoire racine (root directory)
            std::string cgi_bin;
        };
        
        HandlerCgi(Request &request, CgiData &data, HttpStatusCode& status_code);
        ~HandlerCgi();
        void handleCgi();
        
        
    private:
        HandlerCgi(const HandlerCgi& copy);
        HandlerCgi&  operator=(const HandlerCgi& rhs);
        
        Request &request_;
        CgiData &cgi_data_;
        HttpStatusCode& status_code_;
        
        std::map <std::string,std::string> env_cgi_;
        std::string stdout_cgi_;
        std::string script_filename_;
        void parseStdoutCgi_();
        void initEnvCgi_();
        void executeCgi_();
};

#endif