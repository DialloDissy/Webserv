#include <ServerConf.hpp>
#include <sstream>
#include "utils.hpp"
#include "Logger.hpp"
#include <exception>
#include <algorithm>

const unsigned int  ServerConf::MAX_REQUEST_LINE_SIZE = 8192; // 8 KB
const unsigned int  ServerConf::MAX_HEADER_SIZE = 8192; // 8 KB
const unsigned int  ServerConf::MAX_BODY_SIZE = 8 * 1024 * 1024; // 8 MB

const char* ServerConf::KEY_INDEX                = "index";
const char* ServerConf::KEY_LISTEN               = "listen";
const char* ServerConf::KEY_SERVER_NAME          = "server_name";
const char* ServerConf::KEY_CLIENT_MAX_BODY_SIZE = "client_max_body_size";
const char* ServerConf::KEY_ALLOWED_METHODS      = "allowed_methods";
const char* ServerConf::KEY_ROOT                 = "root";
const char* ServerConf::KEY_ERROR_PAGE           = "error_page";
const char* ServerConf::KEY_AUTOINDEX            = "autoindex";
const char* ServerConf::KEY_RETURN               = "return";
const char* ServerConf::KEY_LOCATION             = "location";
const char* ServerConf::KEY_CGI                  = "cgi";
const char* ServerConf::KEY_UPLOAD               = "upload";


const ServerConf::HttpStatus ServerConf::HTTP_STATUS_CODES_[] = {
    {100, "Continue"},
    {101, "Switching Protocols"},
    {200, "OK"},
    {201, "Created"},
    {202, "Accepted"},
    {203, "Non-Authoritative Information"},
    {204, "No Content"},
    {205, "Reset Content"},
    {206, "Partial Content"},
    {300, "Multiple Choices"},
    {301, "Moved Permanently"},
    {302, "Found"},
    {303, "See Other"},
    {304, "Not Modified"},
    {305, "Use Proxy"},
    {307, "Temporary Redirect"},
    {308, "Permanent Redirect"},
    {400, "Bad Request"},
    {401, "Unauthorized"},
    {403, "Forbidden"},
    {404, "Not Found"},
    {405, "Method Not Allowed"},
    {406, "Not Acceptable"},
    {408, "Request Timeout"},
    {409, "Conflict"},
    {410, "Gone"},
    {411, "Length Required"},
    {413, "Payload Too Large"},
    {414, "URI Too Long"},
    {415, "Unsupported Media Type"},
    {417, "Expectation Failed"},
    {426, "Upgrade Required"},
    {431, "Request Header Fields Too Large"},
    {500, "Internal Server Error"},
    {501, "Not Implemented"},
    {502, "Bad Gateway"},
    {503, "Service Unavailable"},
    {504, "Gateway Timeout"},
    {505, "HTTP Version Not Supported"}
};

bool    ServerConf::listenPairExists(const ListenMap& listen_map, const std::string& ip_addr, unsigned int port) {
    std::vector<unsigned int> ports;
    std::pair<ListenMap::const_iterator, ListenMap::const_iterator> range;

    // 1st filter
    range = listen_map.equal_range(ip_addr);
    for (std::multimap<std::string, unsigned int>::const_iterator it = range.first; it != range.second; ++it) {
        ports.push_back(it->second);
    }
    if (find(ports.begin(), ports.end(), port) == ports.end()) {
        return false;
    }
    return true;
}




std::string    ServerConf::getStatusReason(int status)
{
    static const int    size = sizeof(HTTP_STATUS_CODES_) / sizeof(HTTP_STATUS_CODES_[0]);
    
    for (int i = 0; i <size; i++)
    {
        if (HTTP_STATUS_CODES_[i].status == status) {
            return HTTP_STATUS_CODES_[i].reason;
        }
    }
    return "Unknown Reason";
}


ServerConf::ServerConf(){};
ServerConf::~ServerConf(){};
ServerConf::ServerConf(const ServerConf &other)
{
    *this = other;
};

ServerConf &ServerConf::operator=(const ServerConf &rhs)
{
    if(this != &rhs)
    {
        listen_ = rhs.listen_;
        server_name_ = rhs.server_name_;
        client_max_body_size_ = rhs.client_max_body_size_;
        allowed_methods_ = rhs.allowed_methods_;
        root_ = rhs.root_;
        error_pages_ = rhs.error_pages_;
        location_ = rhs.location_;
        autoindex_ = rhs.autoindex_;
        upload_locations_ = rhs.upload_locations_;
    }
    return(*this);
}


ServerConf::ServerConf(std::ifstream& ifs): autoindex_("off"), parse_status_(true), parse_state_(0)
{
    if(!parseConf_(ifs))
        throw ServerConf::ParsingConfException();

    for (LocationMap::const_iterator it = location_.begin(); it != location_.end(); ++it) {
        Logger::log(LOG_TRACE) << "location: '" << it->first << "'" ;
        const ServerConf::Location& loc = it->second;
        if (loc.hasDirective("root"))
            Logger::log(LOG_TRACE) << "  root: '" << loc.root << "'" ;
        if (loc.hasDirective("index"))
            Logger::log(LOG_TRACE) << "  index: '" << loc.index << "'" ;
        if (loc.hasDirective("autoindex"))
            Logger::log(LOG_TRACE) << "  autoindex: '" << loc.autoindex << "'" ;
        if (loc.hasDirective("allowed_methods"))
            Logger::log(LOG_TRACE) << "  allowed_methods: '" << loc.allowed_methods << "'" ;
        if (loc.hasDirective("return"))
            Logger::log(LOG_TRACE) << "  return: '" << loc.redir << "'" ;
        if (loc.hasDirective("upload"))
            Logger::log(LOG_TRACE) << "  upload: '" << loc.upload << "'" ;
        if (loc.hasDirective("cgi")) {
            for (std::map<std::string, std::string>::const_iterator cgi_it = loc.cgi.begin(); cgi_it != loc.cgi.end(); ++cgi_it) {
                Logger::log(LOG_TRACE) << "  cgi: '" << cgi_it->first << "' -> '" << cgi_it->second << "'" ;
            }
        }
    }
    for (std::set<std::string>::const_iterator it = upload_locations_.begin(); it != upload_locations_.end(); ++it) {
        Logger::log(LOG_TRACE) << "upload location: '" << *it << "'" ;
    }
}

std::vector<unsigned int> ServerConf::getPortByIPAdress(const std::string& ip_addr) const {
    std::vector<unsigned int> ports;
    std::pair<std::multimap<std::string, unsigned int>::const_iterator,
                std::multimap<std::string, unsigned int>::const_iterator> range;

    range = listen_.equal_range(ip_addr);
    for (std::multimap<std::string, unsigned int>::const_iterator it = range.first; it != range.second; ++it) {
        ports.push_back(it->second);
    }

    return ports;
}

// const std::map<std::string, bool>& ServerConf::getValidKeys() {
//     static std::map<std::string, bool> keys;
//     if (keys.empty()) {
//         keys[KEY_INDEX]                = true;
//         keys[KEY_LISTEN]               = true;
//         keys[KEY_SERVER_NAME]          = true;
//         keys[KEY_CLIENT_MAX_BODY_SIZE] = true;
//         keys[KEY_ALLOWED_METHODS]      = true;
//         keys[KEY_ROOT]                 = true;
//         keys[KEY_ERROR_PAGE]           = true;
//         keys[KEY_AUTOINDEX]            = true;
//         keys[KEY_RETURN]               = true;
//         keys[KEY_LOCATION]             = true;
//         keys[KEY_CGI]                  = true;
//     }
//     return keys;
// }

// bool ServerConf::isValidKeyword_(const std::string& keyword) {
//     return getValidKeys().count(keyword) > 0;
// }

static bool isValidPath(const std::string& path) {
    std::istringstream iss(path);

    std::string segment;
    if (path[0] == '/') {
        getline(iss, segment, '/');
    }
    while (getline(iss, segment, '/')) {
        if (segment.empty() || segment == ".." || segment == ".") {
            Logger::log(LOG_ERROR) << "a path contains in '.', '..' segment or consecutive '/'";
            return false;
        } 
    }
    return true;
}

static bool isValidRoute(const std::string& path) {

    std::istringstream iss(path);
    static const std::string hex_digit = "0123456789ABCDEFabcdef";

    std::string segment;
    while (getline(iss, segment, '/')) {
        if (segment == ".." || segment == ".") {
            Logger::log(LOG_ERROR) << "a location contains in '.' or '..' segment";
            return false;
        }
        size_t start = segment.find('%');
        while (start < segment.length())
        {
            Logger::log(LOG_TRACE) << "start: " << start ;
            std::string pct_encoded = segment.substr(start + 1, 2);
            unsigned char   c;
            if (!extractHex(pct_encoded, c)) {
                Logger::log(LOG_ERROR) << "a location contains malformated percentage encoded";
                return false;
            }
            if (c == '.' || !isPrintableChar(c)) {
                Logger::log(LOG_ERROR) << "a location contains non-printable char or a '.' as percentage encoded";
                return false;
            }
            start = segment.find('%', start + 3);
        }
    }
    return true;
}


bool ServerConf::isValidLocationDirective_(const std::string& keyword) {
    return
        keyword == KEY_ALLOWED_METHODS ||
        keyword == KEY_RETURN ||
        keyword == KEY_ROOT ||
        keyword == KEY_AUTOINDEX ||
        keyword == KEY_INDEX ||
        keyword == KEY_CGI ||
        keyword == KEY_UPLOAD
    ;      
}

const char* ServerConf::ParsingConfException::what() const throw() {
    return "webserv: parsing conf error";
}


static bool checkSize(const long value)
{
    if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
    {
        if(value < 0 || value > INT_MAX)
         return false;
        else 
            return true;
    }
    else
    {
        return false;   
    }
}


void ServerConf::handleErrorPage_(std::string line)
{
    std::istringstream iss(line);
    std::string chunk;
    std::string sub_chunk;
    int i = 0;
    int countword = 0;
    long nbr = 0 ;
    char *end;
    while(getline(iss,chunk,':'))
    {
        i++;
        if( i > 2)
        {
            parse_status_ = false;
            break;
        }
        if(i == 2)
        {
            std::istringstream iss_chunk(chunk);
            while(iss_chunk>>sub_chunk)
            {
                countword ++;
                if(countword > 2)
                {
                    parse_status_ = false;
                    return;
                }
                if(countword == 1)
                {
                    for (int j = 0; sub_chunk[j]; j++)
                    {
                        if(!std::isdigit(sub_chunk[i]))
                        {
                            parse_status_ = false;
                            return;
                        }
                    }
                    nbr = strtol(sub_chunk.c_str(), &end, 10);
                    if(!checkSize(nbr))
                    {
                        parse_status_ = false;
                        return;
                    }
                }
                if(countword == 2)
                {
                    if (!isValidPath(sub_chunk)) {
                        parse_status_ = false;
                        Logger::log(LOG_ERROR) << "invalid error_page path";
                        return ;
                    }
                    error_pages_[nbr] = sub_chunk;
                }
            }
        }
    }
    if(i <=1)
        parse_status_= false;
}


// std::string ServerConf::handleMethods_(std::string line)
// {
//     std::istringstream iss(line);
//     std::string chunk;
//     std::string sub_chunk;
//     int i = 0;
//     int countword = 0;
//     while(getline(iss,chunk,':'))
//     {
//         i++;
//         if( i > 2)
//         {
//             parse_status_ = false;
//             break;
//         }
//         if(i == 2)
//         {
//             std::istringstream iss_chunk(chunk);
//             while(iss_chunk>>sub_chunk)
//             {
//                 countword ++;
//                 if(sub_chunk != "GET" && sub_chunk != "POST" && sub_chunk != "DELETE")
//                 {
//                     parse_status_ = false;
//                     return(NULL);
//                 }    
//                 if(countword > 3)
//                 {
//                     parse_status_ = false;
//                     return(NULL);    
//                 }
//             }
//             return(chunk);
//         }
//     }
//     if(i <=1)
//         parse_status_= false;
//     return(NULL);
// }


// std::string ServerConf::handleRoot(std::string line)
// {
//     std::istringstream iss(line);
//     std::string chunk;
//     int i = 0;
//     int countword = 0;
//     while(getline(iss,chunk,':'))
//     {
//         i++;
//         if( i > 2)
//         {
//             parse_status_ = false;
//             break;
//         }
//         if(i == 2)
//         {
//             std::istringstream iss_chunk(chunk);
//             while(iss_chunk>>chunk)
//             countword ++;
//             if(countword == 1)
//             {
//                 return(chunk);
//             }
//             else if(countword > 1)
//             {
//                 parse_status_ = false;
//                 return(NULL);    
//             }
//         }
//     }
//     if(i <=1)
//         parse_status_= false;
//     return(NULL);

// }



static bool has_exact_key(const std::string& line, const std::string& key)
{
    std::string::size_type pos = line.find(key);
    if (pos == std::string::npos)
        return false;

    // check que ce n'est pas une sous-partie d'un mot
    if (pos != 0 && !std::isspace(line[pos - 1]))
        return false;

    return true;
}


// std::string ServerConf::handleIndex_(std::string line)
// {
//     std::istringstream iss(line);
//     std::string chunk;
//     int i = 0;
//     int countword = 0;
//     while(getline(iss,chunk,':'))
//     {
//         i++;
//         if( i > 2)
//         {
//             parse_status_ = false;
//             break;
//         }
//         if(i == 2)
//         {
//             std::istringstream iss_chunk(chunk);
//             while(iss_chunk>>chunk)
//             countword ++;
//             if(countword == 1)
//             {
//                 return(chunk);
//             }
//             else if(countword > 1)
//             {
//                 parse_status_ = false;
//                 return(NULL);    
//             }
//         }
//     }
//     if(i <=1)
//         parse_status_= false;
//     return(NULL);

// }



void ServerConf::handleServerName_(std::string line)
{
    std::istringstream iss(line);
    std::string chunk;
    int i = 0;

    while(getline(iss,chunk,':'))
    {
        i++;
        if( i > 2)
        {
            parse_status_ = false;
            break;
        }
        if(i == 2)
        {
            std::istringstream iss_chunk(chunk);
            iss_chunk >> chunk;
            if (!isValidHTTPHost(chunk)) {
                parse_status_ = false;
                break;
            }
            server_name_ = getLowerStr(chunk);
            while(iss_chunk>>chunk) {
                if (!isValidHTTPHost(chunk)) {
                    parse_status_ = false;
                    break;
                }
                server_name_ += " " + getLowerStr(chunk);
            }
        }
    }
    if(i <=1)
        parse_status_= false;

}


// bool static checkIntPort(const long value)
// {
//     if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
//     {
//         if(value < 0 || value > 65535)
//          return false;
//         else 
//             return true;
//     }
//     else
//     {
//         return false;   
//     }
// }


static bool check_format_ip(std::string const id_host)
{
    int countP = 0;
    int countnbr = 0;
    int i = 0;
    if(isdigit(id_host[i]))
    {
        while(id_host[i])
        {
            if(!isdigit(id_host[i]) && id_host[i] != '.')
            return(false);
            if(id_host[i] == '.')
            {
                if(!isdigit(id_host[i - 1]) || !isdigit(id_host[i + 1]) || id_host[i + 1] == '\0' )
                return(false);
                countnbr = 0;
                countP++;
            }
            if(isdigit(id_host[i]))
            {
                countnbr ++ ;
                if(countnbr > 3)
                return(false);
            }
            i++;
        }
    }
    else
        return(false);
    if(countP != 3)
        return(false);
    return(true);
}





void ServerConf::handleListen_(std::string line)
{
    std::string  ip_host;
    std::string port;
    size_t i = 0;
    size_t j = 0;
    char    *end = 0;
    long    value;
    
    i = line.find(":");
    i++; // skip le : de server
    if(line[i] == ':') // verifier qu'il ya pas de double : d'affiler
    {
        parse_status_ = false;
        return;
    }
    while(isspace(line[i]))
    i++; // skip les spaces
    if(line[i] == '\n' || line[i]== '\0')
    {
        parse_status_ =  false;
        return;
    }
    while(line[i] != ':')
    {
        if(!line[i]) // si on est en fin de charactere on quite .
        {
            parse_status_ = false;
            return;
        }
        i++;
        j++;
    }
    ip_host = line.substr(i-j,j);
    if(check_format_ip(ip_host) == false)
    {
        parse_status_ = false;
        return;
    }
    i++; // on skip le ":"
    j = 0;
    if(line[i] == ':' || line[i] == '\n' || line[i] == '\0') // check si on est en fin de charactere
    { // verifier qu'il ya pas de double :
        parse_status_ = false;
        return; 
    }
    while(isspace(line[i]))
        i++; // check les spaces
    while(line[i] && !isspace(line[i]) )
    {
        i++;
        j++;
    }
    port = line.substr(i-j,j);
    value = strtol(port.c_str(), &end, 10);
    if(checkIntPort(value) == true && end[0] == '\0')
    {
        listen_.insert(std::make_pair(ip_host, value));
        Logger::log(LOG_DEBUG) << "ip: " << ip_host << ", " << "port: " << value;
        // listen_[ip_host] = value;
    }    
    else
    {
        parse_status_ = false;
        return;
    }
    std::map<std::string, unsigned int>::iterator it;

    for (it = listen_.begin(); it != listen_.end(); ++it) 
    {
        Logger::log(LOG_TRACE) << it->first << ": " << it->second;
    }

    
}




static bool checkIntSize(const long value)
{
    if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
    {
        if(value < 0 || value > ServerConf::MAX_BODY_SIZE)
         return false;
        else 
            return true;
    }
    else
    {
        return false;   
    }
}




void ServerConf::clientBodySize(std::string line)
{
    // std::cout<<line<<std::endl;
    std::istringstream iss(line);
    std::string chunk;
    int i = 0;
    int countword = 0;
    long nbr = 0;
    char  *end;
    
    
    while(getline(iss,chunk,':'))
    {
        i++;
        if( i > 2)
        {
            parse_status_ = false;
            break;
        }
        if(i == 2)
        {
            std::string rest;
            // std::cout<<chunk<<std::endl;
            std::istringstream iss_chunk(chunk);
            while(iss_chunk>>chunk)
                countword ++;
            if(countword == 1)
            {
                nbr = strtol(chunk.c_str(), &end, 10);
                if(!nbr)
                    parse_status_ = false;
            if(checkIntSize(nbr) == true && end[0] == '\0')
                client_max_body_size_ = nbr;
            else 
                parse_status_ = false;
            }
            else if(countword > 1)
                parse_status_ = false;    
        }
    }
    if(i <=1)
        parse_status_= false;
}


bool ServerConf::parseConf_(std::ifstream& ifs)
{

    std::string     line;
    // std::cout<<line<<std::endl;

    while(getline(ifs,line))
    {
        if (parse_state_ == PARSE_LOCATION_ONGOING_ || line.find("location:") != std::string::npos) {
            // std::cout<< line <<std::endl;
            // std::cout << "location parsing ongoing" ;
            parseLocationEntry_(line);
        }
        else if(line.find("server_name") != std::string::npos)
        {
            handleServerName_(line);
            Logger::log(LOG_TRACE) << server_name_;
        }
        else if (line.find("listen:") != std::string::npos)
         {
            handleListen_(line);
            // std::cout<< line <<std::endl;

         }

        
        else if (line.find("client_max_body_size:") != std::string::npos)
        {
            clientBodySize(line);
            Logger::log(LOG_TRACE) << client_max_body_size_;
        }
        else if (has_exact_key(line,"index"))
        {
            if(index_.empty())
            {
                index_ = handleIndex_(line);
                Logger::log(LOG_TRACE)<<index_;
            }
            /// else pour les autres index_

        }

        else if (line.find("root:") != std::string::npos)
        {
            if(root_.empty())
            {
                root_= handleRoot_(line);
                Logger::log(LOG_TRACE)<<root_;
            // else if (line.find("listen"))
            //     yyuuuu(line);
            }
        }

        else if (line.find("allowed_methods:") != std::string::npos)
        {
            //peut on modifier l autorisation des methodes dans location??
            allowed_methods_ =  handleMethods_(line);
            Logger::log(LOG_TRACE)<< allowed_methods_;

        }
        else if (line.find("error_page:") != std::string::npos)
         {
            handleErrorPage_(line);
            for (std::map<unsigned int, std::string>::iterator it = error_pages_.begin(); it != error_pages_.end(); ++it) {
                Logger::log(LOG_TRACE) << "Code: " << it->first << " - Message: " << it->second ;
            }
        }
          
        if (has_exact_key(line,"server:"))
        {
            std::string value;
            int i = 0;
            std::stringstream iss(line);
            while(iss >> value)
                i++;
            if (i > 1)
              return(parse_status_ = false, false);
            break;
        }

        if(!parse_status_)
            return(false);
    }
    if (listen_.empty() || root_.empty())
        return false;
    if (!location_.count("/")) {
        generateDefaultLocation_();
    }
    return true;
}

void    ServerConf::generateDefaultLocation_()
{
    location_["/"].setDirective(KEY_ROOT, root_);
    location_["/"].setDirective(KEY_AUTOINDEX, autoindex_);
    if (!allowed_methods_.empty()) {
        location_["/"].setDirective(KEY_ALLOWED_METHODS, allowed_methods_);
    }
    if (!index_.empty()) {
        location_["/"].setDirective(KEY_INDEX, index_);
    }
}

std::string ServerConf::startNewLocation_(std::stringstream& ss)
{
    std::string word, route;

    getline(ss, word, ':');
    if (word != KEY_LOCATION) {
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: bad format: '" << word << "'" ;
        return route;
    }
    ss >> word;
    // NOTE: For now, I don't accept { to be stick to a location like so: /blog/{
    if (word.find("{") != std::string::npos) {
        parse_state_ = PARSE_ERROR_;
        return route;
    }
    {
        size_t last = word.size() - 1;
        route = word + (word[last] != '/' ? "/" : "");
        normalizeURL(route);
    }
    if (location_.count(route)) {
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: route duplicate '" << word << "'" ;
        return route;
    }
    ss >> word >> std::ws;
    if (word != "{") {
        parse_state_ = PARSE_ERROR_;
        return route;
    }
    else if (!ss.eof()) {
        parse_state_ = PARSE_ERROR_;
        return route;
    }
    if (!isValidRoute(route)) {
        parse_state_ = PARSE_ERROR_;
        return route;
    }
    parse_state_ = PARSE_LOCATION_ONGOING_;
    return route;
}

std::string ServerConf::addLocationDirective_ (const std::string& key, const std::string& line)
{
    struct HandlerEntry {
        const char* key;
        std::string (ServerConf::*func)(const std::string&);
    };
    static const HandlerEntry handlers[] = {
        { KEY_ROOT, &ServerConf::handleRoot_ },
        { KEY_INDEX, &ServerConf::handleIndex_ },
        { KEY_AUTOINDEX, &ServerConf::handleAutoindex_ },
        { KEY_ALLOWED_METHODS, &ServerConf::handleMethods_},
        { KEY_RETURN, &ServerConf::handleReturn_},
        { KEY_UPLOAD, &ServerConf::handleUpload_},
        { KEY_CGI, &ServerConf::handleCGI_},
        { 0, 0 } // sentinel
    };
    // std::cout << "Choose location handler" ;

    for (int i = 0; handlers[i].key; ++i) {
        if (key == handlers[i].key) {
            return (this->*handlers[i].func)(line);
        }
    }
    // std::cout << "handler notf found" ;
    return "";
}

std::string ServerConf::handleRoot_(const std::string& line)
{
        std::istringstream iss(line);
        std::string chunk;
        int i = 0;
        int countword = 0;
        while(getline(iss,chunk,':'))
        {
            i++;
            if( i > 2)
            {
                parse_status_ = false;
                break;
            }
            if(i == 2)
            {
                std::istringstream iss_chunk(chunk);
                while(iss_chunk>>chunk)
                countword ++;
                if(countword == 1)
                {
                    if (!isValidPath(chunk)) {
                        Logger::log(LOG_ERROR) << "invalid root path";
                        parse_status_ = false;
                    }
                    return(chunk);
                }
                else if(countword > 1)
                {
                    parse_status_ = false;
                    return("");    
                }
            }
        }
        if(i <=1)
            parse_status_= false;
        return("");
    
}

std::string ServerConf::handleIndex_(const std::string& line)
{
    std::istringstream iss(line);
    std::string chunk;
    int i = 0;
    int countword = 0;
    while(getline(iss,chunk,':'))
    {
        i++;
        if( i > 2)
        {
            parse_status_ = false;
            break;
        }
        if(i == 2)
        {
            std::istringstream iss_chunk(chunk);
            while(iss_chunk>>chunk)
            countword ++;
            if(countword == 1)
            {
                if (!isValidPath(chunk)) {
                    Logger::log(LOG_ERROR) << "invalid index path";
                    parse_status_ = false;
                }
                return(chunk);
            }
            else if(countword > 1)
            {
                parse_status_ = false;
                return("");    
            }
        }
    }
    if(i <=1)
        parse_status_= false;
    return("");
}

std::string ServerConf::handleMethods_(const std::string& line)
{
    std::istringstream iss(line);
    std::string chunk;
    std::string sub_chunk;
    int i = 0;
    int countword = 0;
    while(getline(iss,chunk,':'))
    {
        i++;
        if( i > 2)
        {
            parse_status_ = false;
            break;
        }
        if(i == 2)
        {
            std::istringstream iss_chunk(chunk);
            while(iss_chunk>>sub_chunk)
            {
                countword ++;
                if(sub_chunk != "GET" && sub_chunk != "POST" && sub_chunk != "DELETE")
                {
                    parse_status_ = false;
                    return(NULL);
                }    
                if(countword > 3)
                {
                    parse_status_ = false;
                    return(NULL);    
                }
            }
            return(chunk);
        }
    }
    if(i <=1)
        parse_status_= false;
    return(NULL);
}

std::string ServerConf::handleAutoindex_(const std::string& value)
{
    std::stringstream ss(value);
    std::string word;


    // std::cout << "Start autoindex" ;
    getline(ss, word, ':');
    ss >> word >> std::ws;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: empty directive" ;
        return "";
    }
    if (!ss.eof()) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: autoindex: more than 2 value entries " ;
        return "";
    }
    if (word != "on" && word != "off") {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: autoindex: invalid value '" << word << "'" ;
        return "";
    }
    // std::cout << "Autoindex ok" ;
    return word;
}

std::string ServerConf::handleReturn_(const std::string& value)
{
    std::stringstream   ss(value);
    std::string         word, ret_val;
    std::string         valid_code("301 302 303 307 308");
    
    getline(ss, word, ':');
    ss >> word;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: empty directive" ;
        return "";
    }
    if (valid_code.find(word) == std::string::npos) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: return: unsuported code '" << word << "'" ;
        return "";
    }
    ret_val += word + " ";
    ss >> word >> std::ws;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: return: missing uri" ;
        return "";
    }
    if (!isValidURI(word)) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: return: invalid uri: " << word ;
        return "";
    }
    if (!ss.eof()) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: return: more than 2 value entries " ;
        return "";
    }
    ret_val += word;
    return ret_val;
}

std::string ServerConf::handleCGI_(const std::string& value)
{
    std::stringstream   ss(value);
    std::string         word, ret_val;
    
    getline(ss, word, ':');
    ss >> word;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: empty directive" ;
        return "";
    }
    if (word.find('.') == std::string::npos || word.find('.') != 0 || word.find('.', 1) != std::string::npos) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: cgi: bad extension format '" << word << "'" ;
        return "";
    }
    ret_val += word.substr(1) + " ";
    ss >> word >> std::ws;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: cgi: missing binary path" ;
        return "";
    }
    if (!isValidPath(word)) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: cgi: invalid path: " << word ;
        return "";
    }
    if (!ss.eof()) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: cgi: more than 2 value entries " ;
        return "";
    }
    ret_val += word;
    return ret_val;
}


std::string ServerConf::handleUpload_(const std::string& value)
{
    std::stringstream   ss(value);
    std::string         word;

    getline(ss, word, ':');
    ss >> word;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: upload: empty directive" ;
        return "";
    }
    if (!ss.eof()) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: upload: more than 2 value entries " ;
        return "";
    }
    if (!isValidPath(word)) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: upload: invalid file path: " << word ;
        return "";
    }
    if (!upload_locations_.count(word)) {
        upload_locations_.insert(word);
    }
    return word;

}

// TODO: make display of error message more accurate & cleaner
// TODO: make the code cleaner
// TODO: integrate allowed method
// TODO: integrate parsing of index
// TODO: integrate parsing of root
// TODO: refuse extra entries for (index, root, allowed_methods)
// TODO: check if error handling on function like getline, etc. is handled correctly
// ENHANCEMENT: make {} position less rigid
// TODO: error nginx : nginx: [emerg] invalid number of arguments in "autoindex" directive in /etc/nginx/nginx.conf:24
void    ServerConf::parseLocationEntry_(const std::string& line)
{

    std::stringstream  ss(line);
    std::string         word;
    static std::string  route;

    // std::cout << "line: " << line ;
    // Skip leading spaces
    ss >> std::ws;
    if (ss.eof()) // if the line was empty
        return ;

    // Start location parsing
    if (parse_state_ != PARSE_LOCATION_ONGOING_) {
        route = startNewLocation_(ss);
        parse_status_ = !(parse_state_ == PARSE_ERROR_);
        return ;
    }
    // Directive parsing
    getline(ss, word, ':');

    // End location parsing
    if (word == "}" && ss.eof()) {
        parse_state_ = PARSE_NORMAL_STATE_;
        return ;
    }
    // Directive validation
    std::string key;
    key = word;
    if (!isValidLocationDirective_(key)) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        Logger::log(LOG_ERROR) << "location: invalid directive: '" << key << "'" ;
        return ;
    }
    std::string value = addLocationDirective_(key, line);

    if (location_[route].hasDirective(key)) {
        if (key == "cgi") {
            std::istringstream iss_cgi(value);
            std::string ext;
            iss_cgi >> ext;
            if (location_[route].cgi.count(ext)) {
                parse_status_ = false;
                parse_state_ = PARSE_ERROR_;
                Logger::log(LOG_ERROR) << "location: route '" << route << "': cgi directive extenstion duplicate '" << ext << "'" ;
                return ;
            }
        }
        else {
            parse_status_ = false;
            parse_state_ = PARSE_ERROR_;
            Logger::log(LOG_ERROR) << "location: route '" << route << "': directive duplicate '" << key << "'" ;
            return ;
        }
    }
    // std::cout << "about to add a loc directive" ;
    // Add directive
    // getline(ss, value);
    // std::cout << "value: " << value ;
    location_[route].setDirective(key, value);
}

bool    ServerConf::isWithinUploadLocations(const std::string& path) const
{
    Logger::log(LOG_TRACE) << "is within locations() call";
    Logger::log(LOG_TRACE) << (upload_locations_.empty() ? "empty" : "non-empty");
    for (std::set<std::string>::const_iterator it = upload_locations_.begin(); it != upload_locations_.end(); ++it) {
        Logger::log(LOG_TRACE) << "upload location: '" << *it << "'";
    }
    for (std::set<std::string>::const_iterator it = upload_locations_.begin(); it != upload_locations_.end(); ++it) {
        std::string upload_folder = *it;
        upload_folder += upload_folder[upload_folder.size() - 1] != '/' ? "/" : "";
        Logger::log(LOG_TRACE) << "upload folder: " << upload_folder;
        if (path.compare(0, upload_folder.size(), upload_folder) == 0) {
            return true;
        }
    }
    return false;
}

void    ServerConf::Location::setDirective(const std::string& key, const std::string& value)
{
    if (key == "root") {
        root = value;
    } else if (key == "index") {
        index = value;
    } else if (key == "autoindex") {
        autoindex = value;
    } else if (key == "allowed_methods") {
        allowed_methods = value;
    } else if (key == "return") {
        redir = value;
    } else if (key == "upload") {
        upload = value;
    } else if (key == "cgi") {
        std::istringstream iss(value);
        std::string ext, bin;
        iss >> ext >> bin;
        if (!ext.empty() && !bin.empty()) {
            cgi[ext] = bin;
        }
    } else {
        throw::std::runtime_error("Unknown directive: " + key);
    }
}

bool    ServerConf::Location::hasDirective(const std::string& key) const
{
    if (key == "root") {
        return !root.empty();
    } else if (key == "index") {
        return !index.empty();
    } else if (key == "autoindex") {
        return !autoindex.empty();
    } else if (key == "allowed_methods") {
        return !allowed_methods.empty();
    } else if (key == "return") {
        return !redir.empty();
    } else if (key == "upload") {
        return !upload.empty();
    } else if (key == "cgi") {
        return !cgi.empty();
    }
    return false;
}

// const std::string& ServerConf::Location::getDirective(const std::string& key) const {

//     if (key == "root") {
//         return root;
//     } else if (key == "index") {
//         return index;
//     } else if (key == "autoindex") {
//         return autoindex;
//     } else if (key == "allowed_methods") {
//         return allowed_methods;
//     } else if (key == "return") {
//         return redir;
//     } else if (key == "upload") {
//         return upload;
//     }
//     return "";
// }