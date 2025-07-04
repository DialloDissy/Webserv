#include "Response.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <sstream>
#include <algorithm>
#include <vector>
#include "Logger.hpp"
#include "utils.hpp"

const char*         Response::GET_ = "GET";
const char*         Response::POST_ = "POST";
const char*         Response::DELETE_ = "DELETE";

Response::Response(Request& request, int& error_code, const ServerConf::List& confs):
    error_code_(error_code),
    request_(request),
    method_(request_.getMethod()),
    path_("/home/sidiallo/Desktop/Webserv/body.txt"), //test
    server_index_(0),
    confs_(confs),
    location_(0),
    response_status_(404) //test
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

static std::string getCurrentHttpDate()
{
    char buf[100];
    std::time_t t = std::time(0);
    std::tm *gmt = std::gmtime(&t);
    std::strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", gmt);
    return std::string(buf);
}





static bool changeConnectionType(unsigned int response_status_)
{
    std::map<int, bool> connectionCloseStatusCodes;
    
    connectionCloseStatusCodes[400] = true; // Bad Request
    connectionCloseStatusCodes[408] = true; // Request Timeout
    connectionCloseStatusCodes[411] = true; // Length Required
    connectionCloseStatusCodes[413] = true; // Payload Too Large
    connectionCloseStatusCodes[414] = true; // URI Too Long
    connectionCloseStatusCodes[415] = true; // Unsupported Media type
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


    // std::cout<<message_body_<<std::endl;

    // std::map<std::string, std::string>::iterator it;    
    // for (it = header_fields_.begin(); it != header_fields_.end(); ++it) {
    //     Logger::log(LOG_DEBUG) << it->first << ": " << it->second;
// }
    
}

// std::string  Response::getReasonPhrase(int response_status_)
// {
    
    
//     const size_t HTTP_STATUS_COUNT = sizeof(Client::HTTP_STATUS_CODES_) / sizeof(Client::HTTP_STATUS_CODES_[0]);
//     for (size_t i = 0; i < HTTP_STATUS_COUNT; ++i)
//     {
//         if (Client::HTTP_STATUS_CODES_[i].code == response_status_)
//             return std::string(Client::HTTP_STATUS_CODES_[i].reason);
//     }
//     return "Unknown Status";
// }

std::string Response::generateStatusLine(int code)
{
    std::ostringstream oss;
    oss << "HTTP/1.1 " << code << " " << ServerConf::getStatusReason(code) << "\r\n";
    return oss.str();
}

std::string Response::generateErrorPage_()
{
    std::ostringstream oss;
    oss << "<html>\n"
        << "<head><title>" << response_status_ << " " << ServerConf::getStatusReason(response_status_) << "</title></head>\n"
        << "<body>\n"
        << "<h1>" << response_status_ << " " << ServerConf::getStatusReason(response_status_) << "</h1>\n"
        << "<p>The server encountered an error.</p>\n"
        << "</body>\n"
        << "</html>";
    return oss.str();
}



void Response::responseGeneration_()
{
    

    response_ += generateStatusLine(response_status_);
    header_fields_["Date"] = getCurrentHttpDate();
    header_fields_["Server"] = "Webserv";
    std::map<std::string, std::string>::iterator it;    
    for (it = header_fields_.begin(); it != header_fields_.end(); ++it) {
            response_+= it->first;
            response_+= ": ";
            response_ += it->second;
            response_ += "\r\n";
        }
    response_ += "\r\n";
    if(response_status_ >= 400 && response_status_ <=599)
        message_body_ = generateErrorPage_();
    response_ += message_body_;
    std::cout<<response_<<std::endl;


}



bool  Response::respond(int socket_fd,bool &connection_alive)
{
    (void)socket_fd;
    connection_alive = false;

    routing_(socket_fd);
    // applyMethod_();
    fillHeaderField_();
    responseGeneration_();


    return false;
}

void    Response::parseAbsoluteFormURI_(const std::string& request_target) {
    size_t start_hier = request_target.find("://") + 3;
    size_t end_hier;
    {
        size_t htag_pos = request_target.find('#', start_hier);
        size_t question_mark_pos = request_target.find('?', start_hier);
        end_hier = (htag_pos < question_mark_pos) ? htag_pos : question_mark_pos;
    }
    std::string hier_part = request_target.substr(start_hier, end_hier - start_hier);
    std::string authority;
    {
        size_t end_auth = hier_part.find('/');
        authority = hier_part.substr(0, end_auth);
        path_abs_empty_ = (end_auth < hier_part.size() ? hier_part.substr(end_auth) : "");
        size_t end_host = authority.find(':');
        host_ = authority.substr(0, end_host);
    }
    if (end_hier < request_target.size()) {
        size_t start_query = end_hier;
        size_t end_query = request_target.find('#');
        query_ = request_target.substr(start_query, end_query - start_query);
    }
}

void    Response::parseOriginFormURI_(const std::string& request_target) {
    size_t htag_pos = request_target.find('#');
    size_t question_mark_pos = request_target.find('?');
    size_t end_path = (htag_pos < question_mark_pos) ? htag_pos : question_mark_pos;
    path_abs_empty_ = request_target.substr(0, end_path);
    if (end_path < request_target.size()) {
        size_t start_query = end_path;
        size_t end_query = request_target.find('#');
        query_ = request_target.substr(start_query, end_query - start_query);
    }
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

    // - If the `request-target` is in **absolute-form**, parse it & IGNORE the `Host` field *(the host field is necessarily non-empty after request parsing)*
    if (request_.getRequestUri().find("://") != std::string::npos) {
        parseAbsoluteFormURI_(request_.getRequestUri());
    }
    else {
        // - Parse `Host` field value up to an eventual `":"`, ignoring whatever is after *(the host field is necessarily non-empty after request parsing)*
        std::istringstream iss(request_.getHeaderField("Host"));
        iss >> std::ws;
        getline(iss, host_, ':');
        if (host_.empty()) {
            error_code_ = 400;
            Logger::log(LOG_WARN) << "Error " << error_code_ << ": empty Host";
            return ;
        }
        parseOriginFormURI_(request_.getRequestUri());
    }
    Logger::log(LOG_DEBUG) << "host parsed: " << host_;
    Logger::log(LOG_DEBUG) << "path-abs_empty: " << path_abs_empty_;
    Logger::log(LOG_DEBUG) << "query: " << query_;

    lowerStr(host_);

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
            if (wholeWordMatch(server_names, host_)) {
                server_index_ = i;
                break;
            }
        }
    }

    // - Load the selected server block
    std::cout << "server index: " << server_index_ << std::endl;


// - Search for the `location` pointed by the `request-target`
//     - If there is a match, proceed with the according processing (GET/ POST/DELETE, with CGI maybe) and location configuration

    std::string normalized_path_abs_empty = getNormalizedURL(path_abs_empty_);

    ServerConf::LocationMap::const_iterator it_start = confs_[server_index_].getLocations().begin();
    location_ = &it_start->second;
    size_t prev_size = 0;
    for(ServerConf::LocationMap::const_iterator it = it_start; it != confs_[server_index_].getLocations().end(); ++it)
    {
        std::string normalized_route = getNormalizedURL(it->first);
        if (normalized_path_abs_empty.compare(0, normalized_route.size(), normalized_route) == 0) {
            if (prev_size < normalized_route.size()){
                prev_size = normalized_route.size();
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

void    Response::redirection() {
    static const std::string    http_scheme = "http://";
    std::istringstream          iss(location_->at(ServerConf::KEY_RETURN));
    unsigned int                status_code;
    std::string                 redir_url; 

    iss >> status_code >> redir_url;
    response_status_ = status_code;

    if (redir_url.compare(0, http_scheme.size(), http_scheme) != 0) {
        std::ostringstream  oss;
        oss << http_scheme << host_;
        if (port_ != 80) {
            oss << ":" << port_;
        }
        redir_url = concatenateURL(oss.str(), redir_url);
    }

    location_field_ = redir_url;

    // TODO - replace the corresponding part in resourceRetrieval_()
    if (type == DIR_TYPE_) {
        status_code_ = 301;
        std::ostringstream  oss;
        oss << "http://" << host_;
        if (port_ != 80) {
            oss << ":" << port_;
        }
        location_header_ = concatenateURL(oss.str(), target_path_)  + "/";
        Logger::log(LOG_WARN) << "Status " << status_code_ << ": " << target_path_ << " moved permantly. New location: " << location_header_;
        return ;
    }
}

// NOTE - Be cautious of .. in the request_tart + don't forget to normalize the URL
void    Response::applyMethod_()
{
    // std::string index_loc = getNormalizedURL("////a///b////c/..");
    if (error_code_) {
        return ;
    }
    //  - Check for `allowed_methods` field
    //      - if the method doesn’t match one of the allowed method → setup (prepare Allow field, etc.) response `405` Not Allowed
    //      - if `allowed_methods` doesn’t exist, assume POST & DELETE is not allowed → setup `405`
    if (location_->count(ServerConf::KEY_ALLOWED_METHODS)) {
        std::string allowed_methods = location_->at(ServerConf::KEY_ALLOWED_METHODS);
        Logger::log(LOG_TRACE) << "allowed methods: " << allowed_methods;
        if (allowed_methods.find(method_) == std::string::npos) {
            response_status_ = 405;
            Logger::log(LOG_WARN) << "Error " << response_status_ << ": method '" << method_ << "' not allowed";
            return ;
        }
    }
    else if (method_ != GET_) {
        response_status_ = 405;
        Logger::log(LOG_WARN) << "Error " << response_status_ << ": method '" << method_ << "' not allowed";
        return ;
    }

    // TODO - make a call to a redirection algo (maybe method dependant)
    // - Check for `return` field
    //     - if it exist → perform the redirection
    if (location_->count(ServerConf::KEY_RETURN)) {
        redirection();
        return ;
    }
    // - Check for `root` field
    //     - if no root field → we get the default `root` (defined at the root of the server block)
    //     - else we can use root dir
    std::string root = (location_->count(ServerConf::KEY_ROOT)) ? location_->at(ServerConf::KEY_ROOT) : confs_[server_index_].getRoot();
    
    // - Build the *target_path* rom `request-target` & `root`
    // path_abs_empty_ = "/main.cpp";
    std::string  normalized_path = getNormalizedURL(path_abs_empty_);
    std::string target_path = concatenateURL(root, normalized_path);
    Logger::log(LOG_DEBUG) << "target path: " << target_path;

    // - Check the *target_path*
    //     - if file or directory doesn’t exist →  setup `404` response
    if (::access(target_path.c_str(), F_OK) != 0) {
        response_status_ = 404;
        Logger::log(LOG_WARN) << "Error " << response_status_ << ": '" << target_path << "' not found";
        return ;
    }
    // - run the appropriate method
    //     - if `method`  == GET → apply **get handler**
    //     - if `method`  == POST → apply **post handler**
    //     - if `method`  == DELETE → apply **delete handler**
    if (method_ == GET_) {
        handleGet();
    } else if (method_ == POST_) {
        handlePost();
    } else if (method_ == DELETE_) {
        handleDelete();
    }

}

void    Response::handleGet() {

}

void    Response::handlePost() {

}

void    Response::handleDelete() {

}

