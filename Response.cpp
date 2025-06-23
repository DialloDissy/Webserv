#include "Response.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <sstream>
#include <algorithm>
#include <vector>


Response::Response(Request& request, int& error_code, const ServerConf::List& confs):
    request_(request),
    error_code_(error_code),
    server_index_(0),
    confs_(confs),
    location_(0),
    response_status_(200), //test
    path_("/home/sidiallo/Desktop/Webserv/body.txt") //test
{ 
}

Response::~Response(){};
// Response::Response(const Response &other)
// {
//     *this = other;
// }

// Response &Response::operator=(const Response &rhs)
// {
//     if(this != &rhs)
//     {

//     }
//     return(*this);
// }


std::string read_file(const std::string& nom) {
    std::ifstream file(nom.c_str(), std::ios::binary);
    if (!file) return "";

    file.seekg(0, std::ios::end);
    std::streamsize taille = file.tellg();
    file.seekg(0, std::ios::beg);

    std::string contenu;
    contenu.resize(taille);

    // Lire les octets directement dans la string
    file.read(&contenu[0], taille);

    return (contenu);
}

std::string Response::getMimeType_(std::string &path)
{
   static std::map<std::string, std::string> mimeTypes;
    mimeTypes[".html"] = "text/html";
    mimeTypes[".htm"]  = "text/html";
    mimeTypes[".css"]  = "text/css";
    mimeTypes[".js"]   = "application/javascript";
    mimeTypes[".json"] = "application/json";
    mimeTypes[".jpg"]  = "image/jpeg";
    mimeTypes[".jpeg"] = "image/jpeg";
    mimeTypes[".png"]  = "image/png";
    mimeTypes[".gif"]  = "image/gif";
    mimeTypes[".txt"]  = "text/plain";
    mimeTypes[".pdf"]  = "application/pdf";


    size_t dot_pos = path.rfind(".");
    std::string ext = path.substr(dot_pos); 
    std::map<std::string, std::string>::const_iterator it = mimeTypes.find(ext);
    if (it != mimeTypes.end())
        return it->second;
    return "application/octet-stream";
}

std::string Response::getAllowedMethod_()
{
    std::string value;
    value = confs_[server_index_].getAllowedMethode();
    if(location_)
    {
        if(location_->count("allowed_methods") > 0)
            value = location_->at("allowed_methods");
    }
    if(value.empty())
        return("GET");
    return(value);

}

// static std::string getCurrentHttpDate()
// {
//     char buf[100];
//     std::time_t t = std::time(0);
//     std::tm *gmt = std::gmtime(&t);
//     std::strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", gmt);
//     return std::string(buf);
// }


static bool changeConnectionType(unsigned int response_status_)
{
    std::map<int, bool> connectionCloseStatusCodes;

    connectionCloseStatusCodes[400] = true; // Bad Request
    connectionCloseStatusCodes[408] = true; // Request Timeout
    connectionCloseStatusCodes[411] = true; // Length Required
    connectionCloseStatusCodes[413] = true; // Payload Too Large
    connectionCloseStatusCodes[414] = true; // URI Too Long
    connectionCloseStatusCodes[500] = true; // Internal Server Error
    connectionCloseStatusCodes[501] = true; // Not Implemented
    connectionCloseStatusCodes[502] = true; // Bad Gateway
    connectionCloseStatusCodes[503] = true; // Service Unavailable
    connectionCloseStatusCodes[504] = true; // Gateway Timeout
    connectionCloseStatusCodes[505] = true; // HTTP Version Not Supported

    if (connectionCloseStatusCodes.count(response_status_) > 0)
        return(true);
    return(false);
}


void Response::fillHeaderField_()
{
    std::string 
    message_body_ = read_file(path_);
    std::ostringstream oss;
    oss << message_body_.size();
    header_fields_["Content-Length"] = oss.str();
    header_fields_["Content-Type"] = getMimeType_(path_);
    if(response_status_ == 405)
        header_fields_["Allow"] = getAllowedMethod_();
    if(changeConnectionType(response_status_))
         header_fields_["Connection"] = "close";
    else 
         header_fields_["Connection"] = "keep-alive";



    std::map<std::string, std::string>::iterator it;    
    for (it = header_fields_.begin(); it != header_fields_.end(); ++it) {
    std::cout << it->first << ": " << it->second << std::endl;
}
    
}

bool  Response::respond(int socket_fd,bool &connection_alive)
{
    (void)socket_fd;
    connection_alive = false;

    routing_(socket_fd);
    fillHeaderField_();


    return false;
}

void    Response::routing_(int socket_fd)
{
    // TODO - Implemenent extraction of ip adress and port on socket
    //     - Extract IP address & port from socket
    // struct sockaddr_in addr;
    // socklen_t addr_len = sizeof(addr);
    // if (getsockname(socket_fd, (struct sockaddr*)&addr, &addr_len) == -1) {
    //     std::cerr << "getsockname failed" << std::endl;
    //     // handle error
    //     return;
    // }
    // char ip_str[INET_ADDRSTRLEN];
    // inet_ntop(AF_INET, &(addr.sin_addr), ip_str, INET_ADDRSTRLEN);
    // int port = ntohs(addr.sin_port);

    // std::cout << "IP: " << ip_str << ", Port: " << port << std::endl;
    int port = 80;
    char    ip_str[INET6_ADDRSTRLEN] = "127.0.0.1";
    (void)socket_fd;

    // TODO - Implement absolute form parsing
    // - If the `request-target` is in **absolute-form**, parse it & IGNORE the `Host` field *(the host field is necessarily non-empty after request parsing)*

    // - Parse `Host` field value up to an eventual `":"`, ignoring whatever is after *(the host field is necessarily non-empty after request parsing)*
    std::istringstream iss(request_.getHeaderField("Host"));
    iss >> std::ws;
    std::string host;
    getline(iss, host, ':');
    std::cout << "host parsed: " << host << std::endl;
    if (host.empty()) {
        std::cerr << "Error: empty Host" << std::endl;
        error_code_ = 400;
        return ;
    }

    // - Search within the `std::vector` of `ServerConf`  for the matching server bloc(s) (par rapport address ip & port extrait precedement)
    std::vector<int> server_blocks_indexes;
    for (size_t i = 0; i < confs_.size(); ++i)
    {
        std::vector<unsigned int> list_ports = confs_[i].getPortByIPAdress(ip_str);
        if (std::find(list_ports.begin(), list_ports.end(), port) != list_ports.end()) {
            server_blocks_indexes.push_back(i);
        }
    }

    std::cout << "Server blocs indexes: ";
    for (size_t i = 0; i < server_blocks_indexes.size(); ++i) {
        std::cout << server_blocks_indexes[i] << ", ";
    }
    std::cout << std::endl;

    //     - If there is a unique match: apply the **`server_name` resolution algorithm** to get the server block
    
    //     - if there is multiple matches: same as before
//     - if no match: respond with status `5xx` (Server internal error)
    if (!server_blocks_indexes.empty()) {
        server_index_ = server_blocks_indexes[0];
    
          for (size_t i = 0; i < server_blocks_indexes.size(); ++i) {
            std::string server_names = confs_[server_blocks_indexes[i]].getServerNames();
            if (wholeWordMatch(server_names, host)) {
                server_index_ = i;
                break;
            }
        }
    }

    // - Load the selected server block
    std::cout << "server index: " << server_index_ << std::endl;


// - Search for the `location` pointed by the `request-target`
//     - If there is a match, proceed with the according processing (GET/ POST/DELETE, with CGI maybe) and location configuration

    size_t prev_size = 0;
    for(ServerConf::LocationMap::const_iterator it = confs_[server_index_].getLocations().begin(); it != confs_[server_index_].getLocations().end(); ++it)
    {
        if (request_.getRequestUri().compare(0, it->first.size(), it->first) == 0) {
            if (prev_size < it->first.size()){
                prev_size = it->first.size();
                location_ = &it->second;
            }
        }
    }

    if (!location_) {
        std::cerr << "Error: internal error" << std::endl;
        error_code_ = 500;
        return ;
    }

    if (location_) {
        std::cout << "Selected location:" << std::endl;
        for (std::map<std::string, std::string>::const_iterator it = location_->begin(); it != location_->end(); ++it) {
            std::cout << it->first << ": " << it->second << std::endl;
        }
    }
    
}