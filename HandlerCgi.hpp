/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 14:54:18 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/08 16:16:44 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HANDLERCGI_HPP
# define HANDLERCGI_HPP

# include <iostream>
# include <map>
#include "Request.hpp"
#include "ServerConf.hpp"
#include "Response.hpp"
class HandlerCgi
{
    public:
        HandlerCgi(Request &request,std::string &path_cgi,Response &response),;
        ~HandlerCgi();
        void executeCgi();
        void initEnvCgi();
        void handleCgi();
        struct CgiData
        {
            std::string method_;           // Méthode HTTP (GET, POST, etc.)
            std::string host_;             // Hôte (ex: www.example.com)
            std::string ip_address_;       // Adresse IP du client
            std::string port_;                     // Port (ex: 80, 443)
            std::string path_;             // Chemin de la requête (ex: /index.html)
            std::string query_;            // Paramètres de requête (ex: ?id=10)
            Request &client_request_;   // Requête brute du client (header + body)
            std::string script_path_;      // Chemin du script si applicable
            std::string extra_path_;       // Chemin supplémentaire
            std::string root_;             // Répertoire racine (root directory)
        };
        

    private:
        HandlerCgi(const HandlerCgi& copy);
        HandlerCgi&  operator=(const HandlerCgi& rhs);
        
        std::map <std::string,std::string> env_cgi_;
        Request &request_;
        std::string &path_cgi_;
        Response &response_;
        std::string stdout_cgi_;

};


#endif