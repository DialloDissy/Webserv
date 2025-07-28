#include "Response.hpp"
#include "Client.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <sstream>
#include <algorithm>
#include <vector>
#include "Logger.hpp"
#include "utils.hpp"
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <time.h>
#include <iomanip>
#include <sys/epoll.h>

const char*         Response::GET_ = "GET";
const char*         Response::POST_ = "POST";
const char*         Response::DELETE_ = "DELETE";

const char*         Response::OWS_ = " \t";
const char*         Response::CRLF_ = "\r\n";

const time_t        Response::TIMEOUT_SECONDS_ = 10;

const size_t        Response::BUFFER_SIZE_ = 8192; // 8KB

// Static MIME table
const Response::MimeType Response::MIMES_TYPES_[] = {
    { "txt",  "text/plain" },
    { "html", "text/html" },
    { "htm",  "text/html" },
    { "css",  "text/css" },
    { "csv",  "text/csv" },
    { "js",   "application/javascript" },

    { "json", "application/json" },
    { "xml",  "application/xml" },
    { "xhtml","application/xhtml+xml" },
    { "pdf",  "application/pdf" },
    { "zip",  "application/zip" },
    { "gz",   "application/gzip" },
    { "tar",  "application/x-tar" },
    { "bin",  "application/octet-stream" },
    { "exe",  "application/octet-stream" },
    { "dat",  "application/octet-stream" },
    { "",     "application/octet-stream" },
    { "wasm", "application/wasm" },

    { "form", "application/x-www-form-urlencoded" },

    { "png",  "image/png" },
    { "jpg",  "image/jpeg" },
    { "jpeg", "image/jpeg" },
    { "gif",  "image/gif" },
    { "bmp",  "image/bmp" },
    { "webp", "image/webp" },
    { "svg",  "image/svg+xml" },

    { "mp3",  "audio/mpeg" },
    { "ogg",  "audio/ogg" },
    { "wav",  "audio/wav" },

    { "mp4",  "video/mp4" },
    { "webm", "video/webm" },
    { "mov",  "video/quicktime" },
    { "avi",  "video/x-msvideo" },

    { 0, 0 } // Sentinel value
};


Response::Response(ClientState& client_state, const Request& request, const ServerConf::List& confs):
    client_state_(client_state),
    status_code_(client_state_.status_code),
    request_(request),
    port_(0),
    server_index_(0),
    confs_(confs),
    location_(0),
    request_resource_type_intent_(REGULAR_FILE_TYPE_),
    is_cgi(false),
    currently_registered_for_epollout_(false)
{ 
}

Response::~Response(){}


static void normalizeFieldName(std::string& name)
{
    bool upper_next = true;
    for (size_t i = 0; i < name.size(); ++i) {
        if (upper_next && std::isalpha(name[i])) {
            name[i] = std::toupper(name[i]);
            upper_next = false;
        } else {
            name[i] = std::tolower(name[i]);
            upper_next = !std::isalpha(name[i]);
        }
    }
}

bool    Response::addHeaderField(std::string field_name, const std::string& value){
    normalizeFieldName(field_name);
    if (header_fields_.count(field_name)) {
        return false;
    }
    header_fields_[field_name] = value;
    return(true);
}


static bool    isErrorStatus(unsigned int code)
{
    return (code >= 400 && code <= 599);
}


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

    file.close();

    return (contenu);
}

// Returns the file size in bytes, or -1 if the file does not exist or is inaccessible.
ssize_t getFileSizeInBytes(const std::string& filename)
{
    struct stat stat_buf;
    int rc = stat(filename.c_str(), &stat_buf);
    return rc == 0 ? stat_buf.st_size : -1;
}

bool    readFile(const std::string& path, std::string& content) {
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file) return false;

    size_t size = getFileSizeInBytes(path);
    content.resize(size);
    file.read(&content[0], size);

    file.close();

    return (true);
}

std::string Response::getMimeType_(std::string &path)
{
   static std::map<std::string, std::string> mimeTypes;
    mimeTypes[".html"] = "text/html";
    mimeTypes[".htm"]  = "text/html";
    mimeTypes[".css"]  = "text/css";
    mimeTypes[".js"]   = "application/javascript";
    mimeTypes[".json"] = "application/json";
    mimeTypes[".ico"]  = "image/ico";
    mimeTypes[".jpg"]  = "image/jpeg";
    mimeTypes[".jpeg"] = "image/jpeg";
    mimeTypes[".png"]  = "image/png";
    mimeTypes[".gif"]  = "image/gif";
    mimeTypes[".txt"]  = "text/plain";
    mimeTypes[".pdf"]  = "application/pdf";


    size_t dot_pos = path.rfind(".");
    if (dot_pos == std::string::npos) {
        return "application/octet-stream";
    }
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
        if(location_->hasDirective("allowed_methods") > 0)
            value = location_->allowed_methods;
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




bool Response::isKnownExtension_(const std::string& ext) {
    for (int i = 0; MIMES_TYPES_[i].extension != 0; ++i) {
        if (ext == MIMES_TYPES_[i].extension)
            return true;
    }
    return false;
}

bool    Response::isKnownMimeType_(const std::string& mime_type) {
    for (int i = 0; MIMES_TYPES_[i].mime != 0; ++i) {
        if (mime_type == MIMES_TYPES_[i].mime)
            return true;
    }
    return false;
}

const char* Response::getMimeType2_(const std::string& ext) {
    for (int i = 0; MIMES_TYPES_[i].extension != 0; ++i) {
        if (ext == MIMES_TYPES_[i].extension)
            return MIMES_TYPES_[i].mime;
    }
    return "application/octet-stream"; // Fallback default
}

const char* Response::getMimeExtension_(const std::string& mime_type) {
    for (int i = 0; MIMES_TYPES_[i].extension != 0; ++i) {
        if (mime_type == MIMES_TYPES_[i].mime)
            return MIMES_TYPES_[i].extension;
    }
    return "";
}

bool Response::isAllowedPostExtension_(const std::string& ext) {
    static const char* UNSAFE_EXTENSIONS[] = {"js", "exe", "sh", "bat", "php", "pl", "py", "cgi", "jar", 0};
    // First, make sure the extension is known at all
    if (!isKnownExtension_(ext))
        return false;

    // Then reject if it's part of the unsafe list
    for (int i = 0; UNSAFE_EXTENSIONS[i] != 0; ++i) {
        if (ext == UNSAFE_EXTENSIONS[i])
            return false;
    }
    return true;
}


static bool changeConnectionType(unsigned int status_code)
{
    std::map<int, bool> connectionCloseStatusCodes;
    
    connectionCloseStatusCodes[400] = true; // Bad Request
    connectionCloseStatusCodes[408] = true; // Request Timeout
    connectionCloseStatusCodes[411] = true; // Length Required
    connectionCloseStatusCodes[413] = true; // Payload Too Large
    connectionCloseStatusCodes[414] = true; // URI Too Long
    connectionCloseStatusCodes[415] = true; // Unsupported Media type
    connectionCloseStatusCodes[431] = true; // Request Header Fields Too Large
    connectionCloseStatusCodes[500] = true; // Internal Server Error
    connectionCloseStatusCodes[501] = true; // Not Implemented
    connectionCloseStatusCodes[502] = true; // Bad Gateway
    connectionCloseStatusCodes[503] = true; // Service Unavailable
    connectionCloseStatusCodes[504] = true; // Gateway Timeout
    connectionCloseStatusCodes[505] = true; // HTTP Version Not Supported

    if (connectionCloseStatusCodes.count(status_code) > 0)
        return(true);
    return(false);
}
void    Response::setMessageBody(std::string &message)
{
    message_body_ += message;
}


void Response::fillHeaderField_()
{
    Logger::log(LOG_TRACE) << "Response::fillHeaderield_() called";
    if (!isErrorStatus(status_code_) && request_.getParseStatus() != Request::DONE_) {
        return ;
    }
    Logger::log(LOG_TRACE) << "Response::fillHeaderield_(): filling header...";
    // std::string 
    // message_body_ = read_file(path_);
    std::ostringstream oss;
    oss << message_body_.size();
    header_fields_["Content-Length"] = oss.str();
    // TODO - /!\ content-type might not exist (POST & DELETE)
    Logger::log(LOG_TRACE) << "target_path_: " << target_path_; 
    if(!is_cgi && !header_fields_.count("Content-Type"))
        header_fields_["Content-Type"] = getMimeType_(target_path_);
    if(status_code_ == 405)
        header_fields_["Allow"] = getAllowedMethod_();
    std::string connection;
    if(!client_state_.connection_alive || changeConnectionType(status_code_)) {
        Logger::log(LOG_TRACE) << "change to connection close";
        client_state_.connection_alive = false;
        header_fields_["Connection"] = "close";
    }
    else if (request_.getHeaderField("connection", connection)) {
        std::istringstream iss(connection);
        std::string value;
        header_fields_["Connection"] = "keep-alive";
        while (getline(iss, value, ',')) {
            trim(value, OWS_);
            if (caseInsensitiveEquality(value, "close")) {
                header_fields_["Connection"] = "close";
                client_state_.connection_alive = false;
                break;
            }
        }
    }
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
    if(is_cgi && !cgi_msg_status.empty()){
    oss << "HTTP/1.1 " << code << " " << cgi_msg_status << CRLF_;
    }
    else{
        oss << "HTTP/1.1 " << code << " " << ServerConf::getStatusReason(code) << CRLF_;
    }
    return oss.str();
}

std::string Response::generateErrorPage_()
{
    Logger::log(LOG_TRACE) << "generating error page...";
    if (confs_[server_index_].getErrorPagesMap().count(status_code_)) {
        std::string path = confs_[server_index_].getErrorPagesMap().at(status_code_);
        path = concatenateURL(confs_[server_index_].getRoot(), path);
        std::string content;
        if (::access(path.c_str(), F_OK | R_OK) == 0 && readFile(path, content)) {
            return content;
        }
    }
    std::ostringstream oss;
    oss << "<html>\n"
        << "<head><title>" << status_code_ << " " << ServerConf::getStatusReason(status_code_) << "</title></head>\n"
        << "<body>\n"
        << "<h1>" << status_code_ << " " << ServerConf::getStatusReason(status_code_) << "</h1>\n"
        << "<p>The server encountered an error.</p>\n"
        << "</body>\n"
        << "</html>";
    return oss.str();
}



void Response::responseGeneration_()
{
    Logger::log(LOG_TRACE) << "Response::responseGeneration_() called";
    if (!isErrorStatus(status_code_) && request_.getParseStatus() != Request::DONE_) {
        return ;
    }
    Logger::log(LOG_TRACE) << "Response::responseGeneration_() : generating...";
    if (is_cgi) {
        header_fields_.erase("Status");
    }
    response_ += generateStatusLine(status_code_);
    header_fields_["Date"] = getCurrentHttpDate();
    header_fields_["Server"] = "Webserv";
    if(isErrorStatus(status_code_)) {
        message_body_ = generateErrorPage_();
        std::ostringstream oss;
        oss << message_body_.size();
        header_fields_["Content-Length"] = oss.str();
        header_fields_["Content-Type"] = "text/html";
    }
    std::map<std::string, std::string>::iterator it;    
    for (it = header_fields_.begin(); it != header_fields_.end(); ++it) {
            response_+= it->first;
            response_+= ": ";
            response_ += it->second;
            response_ += CRLF_;
        }
    for (size_t i = 0; i < cookies_.size(); ++i) {
        response_ += "Set-Cookie: " + cookies_[i] + CRLF_;
    }
    response_ += CRLF_;
    response_ += message_body_;
    // std::cout<<response_<<std::endl;
    

}

void    Response::reset_() {
    // Reset all fields that should be cleared between responses
    // Request Data
    method_.clear();
    host_.clear();
    path_.clear();
    query_.clear();

    // Server Conf Data
    server_index_ = 0;
    location_ = 0;
    location_route_.clear();
    target_path_.clear();

    // Response Data
    header_fields_.clear();
    message_body_.clear();
    request_resource_type_intent_ = REGULAR_FILE_TYPE_;
    location_header_.clear();
    response_.clear();
    is_cgi = false;
    cgi_msg_status.clear();
    location_field_.clear();
    cookies_.clear();

    // Do not reset status_code_ here, as it is managed by the response flow
}

void    Response::updateResponseQueue_()
{
    Logger::log(LOG_TRACE) << "Response::updateResponseQueue_() called";
    if (!isErrorStatus(status_code_) && request_.getParseStatus() != Request::DONE_) {
        return ;
    }
    Logger::log(LOG_TRACE) << "Response::updateResponseQueue_() : updating...";
    Logger::log(LOG_TRACE) << "response: " << response_;
    responses_.push(response_);
    reset_();
}

void    Response::sendResponse_(uint32_t event_mask, int epoll_fd) {
    Logger::log(LOG_TRACE) << "Response::sendResponse_() : sending response...";

    if (responses_.empty()) {
        Logger::log(LOG_TRACE) << "Response::sendResponse_() : skiped";
        return ;
    }
    if (currently_registered_for_epollout_ && !(event_mask & EPOLLOUT)) {
        Logger::log(LOG_TRACE) << "Response::sendResponse_() : expected data to write but nothing. skipping.";
        return ;
    }
    std::string& buffer = responses_.front();
    size_t size = std::min(buffer.size(), BUFFER_SIZE_);
    ssize_t bytes_written = ::write(client_state_.socket_fd, buffer.c_str(), size);
    if (bytes_written > 0) {
        Logger::log(LOG_TRACE) << "bytes_written: " << bytes_written;
        buffer.erase(0, bytes_written);

        status_code_ = 0;
        if (buffer.empty()) {
            Logger::log(LOG_TRACE) << "Buffer consumed completely.";
            responses_.pop();
        }

        if (!buffer.empty() || responses_.size() > 1) {
            if (!epollModifyEvent(epoll_fd, client_state_.socket_fd, EPOLLIN | EPOLLOUT)) {
                Logger::log(LOG_ERROR) << "Failed to modify epoll events, closing connection fd=" << client_state_.socket_fd;
                client_state_.connection_alive = false;
                return ;
            }
            currently_registered_for_epollout_ = true;
        }
        else if (responses_.empty())
        {
            if (!epollModifyEvent(epoll_fd, client_state_.socket_fd, EPOLLIN)) {
                Logger::log(LOG_ERROR) << "Failed to modify epoll events, closing connection fd=" << client_state_.socket_fd;
                client_state_.connection_alive = false;
                return ;
            }
            currently_registered_for_epollout_ = false;
        }
    }
    else if (bytes_written == 0) {
        Logger::log(LOG_WARN) << "Connection closed by peer. Closing...";
        client_state_.connection_alive = false;
        return ;
    }
    else {
        Logger::log(LOG_WARN) << "Failed to write into the socket. Retrying.";
        currently_registered_for_epollout_ = true;
        return ;
    }
}

bool  Response::respond(uint32_t event_mask, int epoll_fd)
{
    Logger::log(LOG_TRACE) << "Response::respond() called";

    time_t start_time = time(NULL);
    do {
        rerouting_ = false;
        if (std::difftime(std::time(0), start_time) > TIMEOUT_SECONDS_) {
            status_code_ = 504; // Gateway Timeout
            Logger::log(LOG_ERROR) << "rerouting timeout (infinite redir?) after " << TIMEOUT_SECONDS_ << " seconds";
            break;
         }
        routing_();
        applyMethod_();
    } while (rerouting_);
    Logger::log(LOG_DEBUG) << "Status: " << status_code_; 
    fillHeaderField_();
    responseGeneration_();
    updateResponseQueue_();
    sendResponse_(event_mask, epoll_fd);
    Logger::log(LOG_TRACE) << "connection alive: " << client_state_.connection_alive;
    return false;
}

void    Response::routing_()
{
    Logger::log(LOG_TRACE) << "Response::routing() called";
    Logger::log(LOG_TRACE) << "status code: " << status_code_;
    Logger::log(LOG_TRACE) << "parse status: " << request_.getParseStatus();
    Logger::log(LOG_TRACE) << (request_.getHeaderFieldMap().empty() ? "header field empty" : "header field non empty");


    if (isErrorStatus(status_code_)) {
        return ;
    }
    if (request_.getParseStatus() <= Request::HEADER_FIELDS_) {
        return ;
    }
    Logger::log(LOG_TRACE) << "routing...";
   
    struct sockaddr_in addr;
    if (ip_address_.empty()) {

        socklen_t addr_len = sizeof(addr);
        if (getsockname(client_state_.socket_fd, (struct sockaddr*)&addr, &addr_len) == -1) {
            std::cerr << "getsockname failed" << std::endl;
            status_code_ = 500;
            return;
        }
        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(addr.sin_addr), ip_str, INET_ADDRSTRLEN);
        ip_address_ = ip_str;
    }
    if (!port_) {
        port_ = ntohs(addr.sin_port);
    }    

    method_ = request_.getMethod();
    host_ = request_.getHost();
    if (containsNonASCIIChar(host_)) {
        status_code_ = 500;
        Logger::log(LOG_WARN) << "Error " << status_code_ << ": Host contains non-ASCII characters";
        return ;
    }
    if (path_.empty()) {
        path_ = request_.getPath();
    }
    if (query_.empty()) {
        query_ = request_.getQuery();
    }
    Logger::log(LOG_TRACE) << "host from request_: " << request_.getHost();
    Logger::log(LOG_DEBUG) << "host parsed: " << host_;
    Logger::log(LOG_DEBUG) << "path: " << path_;
    Logger::log(LOG_DEBUG) << "query: " << query_;

    lowerStr(host_);

    // - Search within the `std::vector` of `ServerConf`  for the matching server bloc(s) (par rapport address ip & port extrait precedement)
    std::vector<int> server_blocks_indexes;
    for (size_t i = 0; i < confs_.size(); ++i)
    {
        std::vector<unsigned int> list_ports = confs_[i].getPortByIPAdress(ip_address_);
        if (std::find(list_ports.begin(), list_ports.end(), port_) != list_ports.end()) {
            server_blocks_indexes.push_back(i);
        }
    }

     Logger::log(LOG_TRACE) << "Server blocs indexes: ";
    for (size_t i = 0; i < server_blocks_indexes.size(); ++i) {
         Logger::log(LOG_TRACE) << server_blocks_indexes[i] << ", ";
    }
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
     Logger::log(LOG_TRACE) << "server index: " << server_index_;


// - Search for the `location` pointed by the `request-target`
//     - If there is a match, proceed with the according processing (GET/ POST/DELETE, with CGI maybe) and location configuration

    ServerConf::LocationMap::const_iterator it_start = confs_[server_index_].getLocations().begin();
    location_ = &it_start->second;
    location_route_ = it_start->first;
    size_t prev_size = 0;
    for(ServerConf::LocationMap::const_iterator it = it_start; it != confs_[server_index_].getLocations().end(); ++it)
    {
        std::string route = it->first;
        if (path_.compare(0, route.size(), route) == 0) {
            if (prev_size < route.size()){
                prev_size = route.size();
                location_ = &it->second;
                location_route_ = it->first;
            }
        }
    }

    if (!location_) {
        std::cerr << "Error: internal error" << std::endl;
        status_code_ = 500;
        return ;
    }

    if (location_) {
         Logger::log(LOG_TRACE) << "Selected location:";
        Logger::log(LOG_TRACE) << "  route: " << location_route_;
        // Display all Location directives except cgi
        Logger::log(LOG_TRACE) << "  Location config:";
        Logger::log(LOG_TRACE) << "    root: " << location_->root;
        Logger::log(LOG_TRACE) << "    index: " << location_->index;
        Logger::log(LOG_TRACE) << "    autoindex: " << location_->autoindex;
        Logger::log(LOG_TRACE) << "    allowed_methods: " << location_->allowed_methods;
        Logger::log(LOG_TRACE) << "    redir: " << location_->redir;
        Logger::log(LOG_TRACE) << "    upload: " << location_->upload;

        // Display cgi map
         Logger::log(LOG_TRACE) << "    cgi config:" ;
        for (std::map<std::string, std::string>::const_iterator it = location_->cgi.begin(); it != location_->cgi.end(); ++it) {
            Logger::log(LOG_TRACE) << "      " << it->first << ": " << it->second;
        }
    }
    
}
bool Response::hasCgiExtension_(std::string &extra_path,std::string &script_path,std::string &root, std::string& cgi_bin)
{
    std::string ext;
    size_t  pos;
    size_t end;
    
    // path_ = /uploads/php/index.py/app/index.php
    
    // path = root + /uploads + /php + /index.php
    pos = path_.rfind('.');
    while(pos++ != std::string::npos)
    {
        end = path_.find('/', pos);
        ext = path_.substr(pos,end - pos);
        if (location_->cgi.count(ext)) 
        {
            script_path =  path_.substr(0,end);
            std::string path = concatenateURL(root, script_path);
            if (::access(path.c_str(), F_OK) == 0 && getResourceType_(path) == REGULAR_FILE_TYPE_) {
                extra_path = end < path.size() ? path_.substr(end) : "";
                cgi_bin = location_->cgi.at(ext);
                return(true);
            }
        }
        end = path_.rfind('/',pos);
        pos = path_.rfind('.',end);
        
    }

    return(false);
}
void   Response::initDataCgi_(HandlerCgi::CgiData &cgi_data, std::string& script_path, std::string& extra_path, std::string &root, std::string& cgi_bin)
{
    cgi_data.method = method_;
    cgi_data.host = host_;
    cgi_data.ip_address = ip_address_;
    cgi_data.path = path_;
    cgi_data.root = root;
    cgi_data.script_path = script_path;
    cgi_data.extra_path =  extra_path;
    cgi_data.query =  query_;
    cgi_data.port = port_;
    cgi_data.cgi_bin = cgi_bin;
}


void    Response::redirection() {
    static const std::string    http_scheme = "http://";
    std::istringstream          iss(location_->redir);
    unsigned int                status_code;
    std::string                 redir_url; 

    iss >> status_code >> redir_url;
    status_code_ = status_code;

    if (redir_url.compare(0, http_scheme.size(), http_scheme) != 0) {
        std::ostringstream  oss;
        oss << http_scheme << host_;
        if (port_ != 80) {
            oss << ":" << port_;
        }
        redir_url = concatenateURL(oss.str(), redir_url);
    }

    location_field_ = redir_url;
    header_fields_["Location"] = location_field_;
   
}

// NOTE - Be cautious of .. in the request_tart + don't forget to normalize the URL
void    Response::applyMethod_()
{
    // std::string index_loc = normalizeURL("////a///b////c/..");
    Logger::log(LOG_TRACE) << "applyMethod(): status code : " << status_code_;
    if (isErrorStatus(status_code_)) {
        return ;
    }
    if (request_.getParseStatus() != Request::DONE_) {
        return ;
    }
    Logger::log(LOG_TRACE) << "applyMethod(): applying method...";
    //  - Check for `allowed_methods` field
    //      - if the method doesn’t match one of the allowed method → setup (prepare Allow field, etc.) response `405` Not Allowed
    //      - if `allowed_methods` doesn’t exist, assume POST & DELETE is not allowed → setup `405`
    if (location_->hasDirective(ServerConf::KEY_ALLOWED_METHODS)) {
        std::string allowed_methods = location_->allowed_methods;
        Logger::log(LOG_TRACE) << "allowed methods: " << allowed_methods;
        if (allowed_methods.find(method_) == std::string::npos) {
            status_code_ = 405;
            Logger::log(LOG_WARN) << "Error " << status_code_ << ": method '" << method_ << "' not allowed";
            return ;
        }
    }
    else if (method_ != GET_) {
        status_code_ = 405;
        Logger::log(LOG_WARN) << "Error " << status_code_ << ": method '" << method_ << "' not allowed";
        return ;
    }

    // - Check for `return` field
    // TODO - make a call to a redirection algo (maybe method dependant)
    //     - if it exist → perform the redirection
    if (!location_->redir.empty()) {
        redirection();
        return ;
    }
    // - Check for `root` field
    //     - if no root field → we get the default `root` (defined at the root of the server block)
    //     - else we can use root dir
    std::string root = (location_->hasDirective(ServerConf::KEY_ROOT)) ? location_->root : confs_[server_index_].getRoot();
    
    // - Build the *target_path* rom `request-target` & `root`
    // path_abs_empty_ = "/main.cpp";
    target_path_ = concatenateURL(root, path_);
    if (target_path_[target_path_.size() - 1] == '/') {
        request_resource_type_intent_ = DIR_TYPE_;
    }
    Logger::log(LOG_DEBUG) << "target path: " << target_path_;

    std::string extra_path, script_path, cgi_bin;

    if (hasCgiExtension_(extra_path,script_path,root, cgi_bin)) {
        HandlerCgi::CgiData cgi_data;
        initDataCgi_(cgi_data,script_path,extra_path,root, cgi_bin);
        HandlerCgi  cgi(request_, *this, cgi_data, status_code_);
        is_cgi = true;
        Logger::log(LOG_TRACE) << "CGI ready to execute";
        cgi.handleCgi();
        if (cgi.isLocalRedir()) {
            std::string local_redir_location = header_fields_["Location"];
            std::istringstream  iss(local_redir_location);
            getline(iss, path_, '?');
            getline(iss, query_);
            header_fields_.erase("Location");
            rerouting_ = true;
        }
        // processCGIResponse_(cgi);
        Logger::log(LOG_TRACE) << "script path: " << script_path;
        Logger::log(LOG_TRACE) << "extra path: " << extra_path;


        return ;
}

    // - run the appropriate method
    //     - if `method`  == GET → apply **get handler**
    //     - if `method`  == POST → apply **post handler**
    //     - if `method`  == DELETE → apply **delete handler**
    if (method_ == GET_) {
        Logger::log(LOG_TRACE) << "GET method applied";
        handleGet();
        if (status_code_ >= 400 && status_code_ <= 599) {
            Logger::log(LOG_WARN) << "Error " << status_code_;
        }
        Logger::log(LOG_TRACE) << message_body_;
    } else if (method_ == POST_) {
        handlePost();
        Logger::log(LOG_TRACE) << "response location: " << location_header_;
    } else if (method_ == DELETE_) {
        handleDelete();
    }

}

std::string getCreationDate(const std::string& filename) {
    struct stat t_stat;
    if (stat(filename.c_str(), &t_stat) != 0) {
        return ""; // or handle error as needed
    }
    struct tm timeinfo;
    if (localtime_r(&t_stat.st_ctime, &timeinfo) == NULL) {
        return "";
    }
    char buf[64];
    if (strftime(buf, sizeof(buf), "%d-%b-%Y %H:%M", &timeinfo) == 0) {
        return "";
    }
    return std::string(buf);
}

// Response::ResourceType Response::getResourceType_(const std::string &path) const
// {
//     struct stat path_stat;
//     stat(path.c_str(), &path_stat);
//     if (S_ISREG(path_stat.st_mode))
//         return REGULAR_FILE_TYPE_;
//     else if (S_ISDIR(path_stat.st_mode))
//         return DIR_TYPE_;
//     return OTHER_TYPE_;
// }

void    Response::resourceRetrieval_() {
    Logger::log(LOG_TRACE) << "Ressource retrieval...";
    if (::access(target_path_.c_str(), F_OK) != 0) {
        status_code_ = 404;
        Logger::log(LOG_WARN) << "Error " << status_code_ << ": '" << target_path_ << "' not found";
        return ;
    }
    ResourceType type = getResourceType_(target_path_);
    if (type == OTHER_TYPE_) {
        status_code_ = 403;
        Logger::log(LOG_WARN) << "Access to a forbidden type fo file denied";
        return ;
    }
    if (type == DIR_TYPE_) {
        status_code_ = 301;
        std::ostringstream  oss;
        oss << "http://" << host_;
        if (port_ != 80) {
            oss << ":" << port_;
        }
        location_header_ = concatenateURL(oss.str(), path_)  + "/";
        header_fields_["Location"] = location_header_;
        Logger::log(LOG_WARN) << "Status " << status_code_ << ": " << target_path_ << " moved permantly. New location: " << location_header_;
        return ;
    }
    if (::access(target_path_.c_str(), R_OK) != 0) {
        status_code_ = 403;
        Logger::log(LOG_WARN) << "Error 403: forbidden access to " << target_path_;
        return ;
    }

    std::ifstream resource(target_path_.c_str(), std::ios::binary);
    if (resource.fail()) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "GET: failed to open resource '" << target_path_ << "'"; 
        return ;
    }
    ssize_t  file_size = getFileSizeInBytes(target_path_);
    Logger::log(LOG_TRACE) << "GET: file size: " << file_size;
    if (file_size < 0) {
        Logger::log(LOG_ERROR) << "GET: failed to retrieve file size of '" << target_path_ << "'"; 
        status_code_ = 500;
        resource.close();
        return ;
    }
    std::vector<char> buffer(file_size);
    if (!resource.read(&buffer[0], file_size)) {
        Logger::log(LOG_ERROR) << "GET: error during read of '" << target_path_ << "'"; 
        status_code_ = 500;
        resource.close();
        return ;
    }
    resource.close();
    message_body_.assign(buffer.begin(), buffer.end());
    status_code_ = 200;
}

void    Response::getDirectoryListing_() {
    static const size_t FILENAME_COLUMN_SIZE = 50;
    static const size_t DATE_COLUMN_SIZE = 20;
    static const size_t SIZE_COLUMN_SIZE = 20;

    if (::access(target_path_.c_str(), F_OK) != 0) {
        status_code_ = 404;
        Logger::log(LOG_WARN) << "Error " << status_code_ << ": '" << target_path_ << "' not found";
        return ;
    }
    if (getResourceType_(target_path_) == OTHER_TYPE_) {
        Logger::log(LOG_WARN) << "Access to a forbidden type fo file denied";
        status_code_ = 403;
        return ;
    }
    if (::access(target_path_.c_str(), R_OK | X_OK) != 0) {
        Logger::log(LOG_WARN) << "Access to a forbidden location denied";
        status_code_ = 403;
        return ;
    }
    std::ostringstream  oss;
    
    oss << "<html>\n"
        << "<head><title>Index of " << target_path_ << "</title></head>\n"
        << "<body>\n"
        << "<h1>Index of " << target_path_ << "</h1><hr><pre><a href=\"../\">../</a>\n";
    
    DIR *dir;
    struct dirent *ent;
    if ((dir = opendir (target_path_.c_str())) != NULL) {
        /* print all the files and directories within directory */
        while ((ent = readdir (dir)) != NULL) {
            std::string filename = ent->d_name;
            filename += (ent->d_type == DT_DIR ? "/" : "");
            if (filename[0] == '.') {
                continue;
            }
            std::string filepath = concatenateURL(target_path_, filename);
            ssize_t    file_size = getFileSizeInBytes(filepath);
            std::string creation_date = getCreationDate(filepath);

            oss << "<a href=\"" << filename << "\">" << filename << "</a>";
            int padding = FILENAME_COLUMN_SIZE - filename.length();
            if (padding > 0) {
                oss << std::string(padding, ' ');
            }
            oss    << (creation_date.empty() ? "???" : creation_date);
            padding = DATE_COLUMN_SIZE - creation_date.length();
            if (padding > 0) {
                oss << std::string(padding, ' ');
            }
            oss << std::setw(SIZE_COLUMN_SIZE);
            if (file_size < 0) {
                oss << "-";   
            } else {
                oss << file_size;
            }
            oss << "\n";
        }
        closedir (dir);
    } else {
        /* could not open directory */
        status_code_ = 500;
        return ;
    }
    oss << "</pre><hr></body>\n"
        << "</html>";
    status_code_ = 200;
    message_body_ = oss.str();
    header_fields_["Content-Type"] = "text/html";
}

void    Response::handleGet() {
    Logger::log(LOG_TRACE) << "handle GET() called ";
    if (0) { // cgi check
        // cgi execution
        return ;
    }
    if (request_resource_type_intent_ == REGULAR_FILE_TYPE_) {
        resourceRetrieval_();
        return ;
    }
    if (location_->hasDirective(ServerConf::KEY_AUTOINDEX) && location_->autoindex == "on") {
        getDirectoryListing_();
        return ;
    }
    if (location_->hasDirective(ServerConf::KEY_INDEX)) {
        Logger::log(LOG_TRACE) << "index in location handling...";
        request_resource_type_intent_ = REGULAR_FILE_TYPE_;
        std::string  index = location_->index;
        target_path_ = concatenateURL(target_path_, index);
        Logger::log(LOG_TRACE) << "new target path: " << target_path_;
        resourceRetrieval_();
        return ;
    }
    status_code_ = 403;
    Logger::log(LOG_WARN) << "Access to a forbidden location denied";
}

bool    Response::parseContentType_(HeaderValueMap&  content_type, const std::string& raw_value) {
    std::istringstream  iss(raw_value);
    Logger::log(LOG_TRACE) << "raw_value: " << raw_value;

    iss >> std::ws;
    std::string token;
    getline(iss, token, '/');
    if (iss.eof()) {
        Logger::log(LOG_WARN) << "No '/' char for type / subtype";
        return false;
    }
    if (!isTCharString(token)) {
        Logger::log(LOG_WARN) << "Non token char inside 'type'";
        return false;
    }
    content_type["type"] = token;

    getline(iss, token, ';');
    token = gettrim(token, OWS_);
    if (!isTCharString(token)) {
        Logger::log(LOG_WARN) << "Non token char inside 'subtype'";
        return false;
    }
    content_type["subtype"] = token;

    return (parseHeaderValueParameters_(content_type, iss));
}

bool    Response::parseContentDisposition_(HeaderValueMap&  content_disposition, const std::string& raw_value) {
    std::istringstream  iss(raw_value);
    Logger::log(LOG_TRACE) << "raw_value: " << raw_value;

    iss >> std::ws;
    std::string token;
    getline(iss, token, ';');
    token = gettrim(token, OWS_);
    if (!isTCharString(token)) {
        Logger::log(LOG_WARN) << "Non token char inside 'disposition-type'";
        return false;
    }
    content_disposition["disposition-type"] = token;
    return (parseHeaderValueParameters_(content_disposition, iss, PARSE_LENIENT_));
}

bool    Response::parseHeaderValueParameters_(HeaderValueMap&  header_value, std::istringstream& raw_value_iss, ParseStrictness parse_strictness) {
    std::string token;
    if (raw_value_iss.eof()) {
        return true;
    }
    while (getline(raw_value_iss, token, ';'))
    {
        std::istringstream  parameter_iss(token);

        parameter_iss >> std::ws;
        std::string param_key, param_value;
        getline(parameter_iss, param_key, '=');
        if (parameter_iss.eof()) {
            Logger::log(LOG_WARN) << "No '=' char for param_key / param_value";
            return false;
        }
        if (parse_strictness == PARSE_LENIENT_) {
            param_key = gettrim(param_key, OWS_);
        }
        if (!isTCharString(param_key)) {
            Logger::log(LOG_WARN) << "Non token char inside 'param_key'";
            return false;
        }
        if (header_value.count(param_key)) {
            Logger::log(LOG_WARN) << "Duplicates 'param_key' not allowed";
            return false;
        }
        getline(parameter_iss, param_value);
        if (parse_strictness == PARSE_STRICT_ && param_value.find_first_not_of(OWS_) != 0) {
            Logger::log(LOG_WARN) << "Invalid 'param_valid': leading spaces or empty";
            return false;
        }
        param_value = gettrim(param_value, OWS_);
        if (param_value[0] == '\"') {
            if (!evaluateQuotedString(param_value)) {
                Logger::log(LOG_WARN) << "Invalid quoted string";
                return false;
            }
        }
        else if (!isTCharString(param_value)) {
            Logger::log(LOG_WARN) << "Non token char inside 'param_value'";
            return false;
        }
        header_value[param_key] = param_value;
    }
    if (token.empty()) {
        Logger::log(LOG_WARN) << "empty parameter";
        return false;
    }
    return true;
}

void    Response::singleFilePostRoutine_(const std::string& message_body, HeaderValueMap& content_type) {
    const std::string mime_type = content_type["type"] + "/" + content_type["subtype"];

    if (!isKnownMimeType_(mime_type)) {
        status_code_ = 415;
        Logger::log(LOG_WARN) << "Unknown MIME type for upload: " << mime_type;
        return;
    }
    std::string filename;
    if (request_resource_type_intent_ == REGULAR_FILE_TYPE_) {
        size_t  start = location_route_.size();
        filename = path_.substr(start);
    }
    else {
        filename = "upload_";
        filename += generateTimestampFilename();
    }
    std::string extension;
    if (request_resource_type_intent_ == REGULAR_FILE_TYPE_){
        size_t start = filename.rfind('.');
        if (start != std::string::npos) {
            extension = filename.substr(start + 1);
        }
    }
    else {
        extension = getMimeExtension_(mime_type);
        filename += "." + extension;
    }
    Logger::log(LOG_TRACE) << "extension: " << extension;
    if (!isAllowedPostExtension_(extension)) {
        status_code_ = 415;
        Logger::log(LOG_WARN) << "file extension is not allowed for upload";
        return ;
    }
    if (getMimeType2_(extension) != mime_type) {
        status_code_ = 400;
        Logger::log(LOG_WARN) << "file extension doesn't match content-type";
        return ;
    }

    if (saveFile_(filename, message_body)) {
        status_code_ = 204;
    }
}

bool    Response::saveFile_(const std::string& filename, const std::string& content)
{
    const std::string& upload_folder = location_->upload;
    std::string filepath = concatenateURL(upload_folder, filename);

    // Ensure file does not already exist
    if (::access(filepath.c_str(), F_OK) == 0) {
        status_code_ = 403;
        Logger::log(LOG_WARN) << "POST: file '" << filepath << "' already exists, refusing to overwrite";
        return false;
    }
    std::ofstream file_to_post(filepath.c_str(), std::ios::binary | std::ios::out | std::ios::trunc);
    if (file_to_post.fail()) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "POST: failed to create resource '" << filepath << "'";
        file_to_post.close();
        return false;
    }

    const std::string& file_content = content;
    size_t file_size = file_content.size();

    if (!file_to_post.write(file_content.data(), file_size)) {
        Logger::log(LOG_ERROR) << "POST: error during write of '" << filepath << "'";
        status_code_ = 500;
        file_to_post.close();
        return false;
    }
    file_to_post.close();
    return true;
}

void Response::cancelFilesPost_(const std::vector<std::string>& saved_files) {
    const std::string& upload_folder = location_->upload;

    for (size_t i = 0; i < saved_files.size(); ++i) {
        std::string filename = saved_files[i];
        std::string filepath = concatenateURL(upload_folder, filename);
        Logger::log(LOG_TRACE) << "to remove: " << filepath;
        deleteFile_(filepath);
    }
}

bool Response::parseHeaderFieldsMultipartFormData(const std::string& line, HeaderValueMap& content_disposition, HeaderValueMap& content_type) {
    if (isForbiddenHeaderFieldChar(line)) {
        return false;
    }
    std::istringstream   iss(line);
    std::string  token;
    getline(iss, token, ':');
    if (iss.eof()) {
        return false;
    }
    if (!isTCharString(token)) {
        return false;
    }
    if (token == "Content-Disposition") {
        if (content_disposition.count("Content-Disposition")) {
            Logger::log(LOG_WARN) << "Content-Disposition duplicates";
            return false;
        }
        getline(iss, token);
        return (parseContentDisposition_(content_disposition, token));
    }
    if (token == "Content-Type") {
        if (content_type.count("Content-Type")) {
            Logger::log(LOG_WARN) << "Content-Type duplicates";
            return false;
        }
        getline(iss, token);
        return (parseContentType_(content_type, token));
    }
    return true;
}
 
void    Response::multipartFormDataRoutine_(const std::string& message_body, HeaderValueMap& content_type) {
//     - parse `boundary` form `Content-type`
// - for each file, from the `message_body`
//     - retrieve the filename from `Content-Disposition`
//     - strip bad char like "/": "/" -> "_"
//     - retrieve its content up to the `boundary`  into a file_content string
//     - apply the **post file algorithm** by transmitting file_content string and filename
// - set up response `201` if everything was fine, or other fitting status :
//     - `200`
    
//     *if anything serious happens*
    
//     - `4XX`  if the request is malformed (e.g., missing boundary, bad headers).
//     - `5XX Internal Server Error` if writing fails on server side.
    if (!content_type.count("boundary")) {
        status_code_ = 400;
        Logger::log(LOG_WARN) << "No boundary for multipart/form-data type";
        return ;
    }
    const std::string  boundary = "--" + content_type["boundary"];
    std::map<std::string, std::string>  files_to_post;
    size_t start = 0;
    while (start < message_body.size()) {
        size_t end = message_body.find(CRLF_, start);
        std::string line = message_body.substr(start, end - start);
        if (end == std::string::npos) {
            status_code_ = 400;
            Logger::log(LOG_WARN) << "Bad part-body for multipart/form-data type";
            return ;
        }
        Logger::log(LOG_TRACE) << "line    : '" << line << "'";
        Logger::log(LOG_TRACE) << "boundary: '" << boundary << "'";
        if (line == boundary + "--") {
            break;
        }
        if (line != boundary) {
            status_code_ = 400;
            Logger::log(LOG_WARN) << "Bad first boundary for multipart/form-data type";
            return ;
        }
        HeaderValueMap  content_disposition, content_type;
        while (true) {
            start = end + 2;
            end = message_body.find(CRLF_, start);
            Logger::log(LOG_TRACE) << "start: " << start;
            Logger::log(LOG_TRACE) << "end: " << end;
            line = message_body.substr(start, end - start);
            Logger::log(LOG_TRACE) << "line part: '" << line << "'";
            if (line.empty()) {
                start = end + 2;
                break;
            }
            if (!parseHeaderFieldsMultipartFormData(line, content_disposition, content_type)) {
                status_code_ = 400;
                Logger::log(LOG_WARN) << "Bad header field for multipart/form-data type";
                return ;
            }
        }
        if (content_disposition.empty()) {
            status_code_ = 400;
            Logger::log(LOG_WARN) << "No Content-Disposition field for multipart/form-data type";
            return ;
        }
        if (content_disposition["disposition-type"] != "form-data") {
            status_code_ = 400;
            Logger::log(LOG_WARN) << "Bad disposition type for multipart/form-data type";
            return ;
        }
        if (!content_disposition.count("name")) {
            status_code_ = 400;
            Logger::log(LOG_WARN) << "No name field in Content-Disposition field for multipart/form-data type";
            return ;
        }
        if (!content_disposition.count("filename")) {
            status_code_ = 400;
            Logger::log(LOG_WARN) << "No filename field in Content-Disposition field for multipart/form-data type";
            return ;
        }
        std::string filename = content_disposition["filename"]; 
        if (filename == "." || filename == "..") {
            status_code_ = 403;
            Logger::log(LOG_WARN) << "attempt to write protected file '" << filename << "'";
            return ;
        }
        std::replace(filename.begin(), filename.end(), '/', '_');
        if (filename == "." || filename == "..") {
            status_code_ = 403;
            Logger::log(LOG_WARN) << "attempt to write protected file '" << filename << "'";
            return ;
        }
        std::string extension;
        {
            size_t  start_ext = filename.rfind('.');
            if (start_ext != std::string::npos) {
                extension = filename.substr(start_ext + 1);
            }
        }
        Logger::log(LOG_TRACE) << "extension: " << extension;
        if (!isAllowedPostExtension_(extension)) {
            status_code_ = 415;
            Logger::log(LOG_WARN) << "file extension is not allowed for upload";
            return ;
        }
        if (!content_type.empty()) {
            if (content_type.count("boundary")) {
                status_code_ = 415;
                Logger::log(LOG_WARN) << "No support for nested boundary part for multipart/form-data type";
                return ;
            }
            std::string mime_type;
            mime_type = content_type["type"] + "/" + content_type["subtype"];
            if (getMimeType2_(extension) != mime_type) {
                status_code_ = 400;
                Logger::log(LOG_WARN) << "file extension doesn't match content-type";
                return ;
            }
        }
        Logger::log(LOG_TRACE) << "start: " << start;
        Logger::log(LOG_TRACE) << "end: " << end;
        end = message_body.find(boundary, start);
        Logger::log(LOG_TRACE) << "end: " << end;
        if (end == std::string::npos) {
            status_code_ = 400;
            Logger::log(LOG_WARN) << "Bad boundary for multipart/form-data type";
            return ;
        }
        std::string content = message_body.substr(start, end - start);
        Logger::log(LOG_TRACE) << "content: " << content;
        files_to_post[filename] = content;
        start = end;
    }
    if (files_to_post.empty()) {
        status_code_ = 400;
        Logger::log(LOG_WARN) << "empty message body for multipart/fomr-data type";
        return ;
    }
    std::vector<std::string>    saved_files;
    for (std::map<std::string, std::string>::iterator it = files_to_post.begin(); it != files_to_post.end(); ++it) {
        const std::string& filepath = it->first;
        const std::string& content = it->second;
        Logger::log(LOG_TRACE) << "file to save: " << filepath;
        if (!saveFile_(filepath, content)) {
            cancelFilesPost_(saved_files);
            return ;
        }
        saved_files.push_back(filepath);
    }
    status_code_ = 204;
}

void    Response::handlePost() {
// - Check *target_path*
//     - if it is a file & CGI is applicable → apply **cgi execution algorithm**
//     - if it is a just a regular file → ~~setup `4XX` response~~ **Find a way to gracefully handle request like that**
    
//     *target_path is now necessarily a directory*
    
// - Check for `upload` directive
//     - if it doesn’t exist → setup  `403` or `4XX` response
// - Check `Content-type`
//     - if it is `multipart/form-data` → apply **multipart form-data post algorithm**
//     - if it is `text/plain` → generate a generic file name with the date as id and apply **post file algorithm** with message_body & filename as arguments
//     - if it is `application/x-www-form-urlencoded` → setup `202` Accepted response
    Logger::log(LOG_TRACE) << "handle POST() called ";

    if (!location_->hasDirective(ServerConf::KEY_UPLOAD)) {
        status_code_ = 403;
        Logger::log(LOG_WARN) << "[Error 403] Attempt to upload in a forbidden location";
        return ;
    }
    std::string content_type_raw_value;
    if (!request_.getHeaderField(Request::CONTENT_TYPE_FIELDNAME, content_type_raw_value)) {
        status_code_ = 400;
        Logger::log(LOG_WARN) << "No Content-type header field.";
        return ;
    }
    HeaderValueMap content_type;
    if (!parseContentType_(content_type, content_type_raw_value)) {
        status_code_ = 400;
        Logger::log(LOG_WARN) << "Malformed content type.";
        return ;
    }
    for (std::map<std::string, std::string>::const_iterator it = content_type.begin(); it != content_type.end(); ++it) {
        Logger::log(LOG_TRACE) << "'" << it->first << "'" << ": '" << it->second << "'";
    }
    const std::string&   message_body = request_.getMessageBody();
    if (!content_type.empty()) {
        if (content_type["type"] == "multipart" && content_type["subtype"] == "form-data") {
            multipartFormDataRoutine_(message_body, content_type);
            return ;
        }
        else if (content_type["type"] == "application" && content_type["subtype"] == "x-www-form-urlencoded") {
            status_code_ = 415;
            Logger::log(LOG_WARN) << "application/x-www-form-urlencoded type not handled";
            return ;
        }
        else {
            singleFilePostRoutine_(message_body, content_type);
            return ;
        }
    }
    singleFilePostRoutine_(message_body, content_type);
}

bool    Response::deleteFile_(const std::string& filepath) {
    return (std::remove(filepath.c_str()) == 0);
}

void    Response::handleDelete() {
// - Check *target_path*
//     - if it is a directory →  set up `403` response (or `501`)

// *target_path is now necessarily a directory*

// - if target_path is not within `upload_locations` → set up `403` response
// - apply **deletion routine**

// **deletion routine:**

// - check `request_target`
//     - if non-writable → set up response `403`
// - rm the file
// - setup response `204`  if everything was fine, else setup response `5XX`
    if (request_resource_type_intent_ == DIR_TYPE_) {
        status_code_ = 403;
        Logger::log(LOG_WARN) << "DELETE: Attempt to delete a directory is forbidden";
        return ;
    }
    
    if (!confs_[0].isWithinUploadLocations(target_path_)) {
        status_code_ = 403;
        Logger::log(LOG_WARN) << "DELETE: Target path is not within an upload location: " << target_path_;
        return ;
    }
    if (::access(target_path_.c_str(), F_OK) != 0) {
        status_code_ = 404;
        Logger::log(LOG_WARN) << "DELETE: File not found: " << target_path_;
        return ;
    }
    if (::access(target_path_.c_str(), W_OK) != 0) {
        status_code_ = 403;
        Logger::log(LOG_WARN) << "DELETE: No write permission for file: " << target_path_;
        return ;
    }
    if (!deleteFile_(target_path_)) {
        status_code_ = 500;
        Logger::log(LOG_ERROR) << "Failed to remove file: " << target_path_;
        return ;
    }
    status_code_ = 204;
}

