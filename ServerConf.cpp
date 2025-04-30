#include <ServerConf.hpp>
#include <sstream>

const std::string ServerConf::KEY_INDEX                = "index";
const std::string ServerConf::KEY_LISTEN               = "listen";
const std::string ServerConf::KEY_SERVER_NAME          = "server_name";
const std::string ServerConf::KEY_CLIENT_MAX_BODY_SIZE = "client_max_body_size";
const std::string ServerConf::KEY_ALLOWED_METHODS      = "allowed_methods";
const std::string ServerConf::KEY_ROOT                 = "root";
const std::string ServerConf::KEY_ERROR_PAGE           = "error_page";
const std::string ServerConf::KEY_AUTOINDEX            = "autoindex";
const std::string ServerConf::KEY_RETURN               = "return";
const std::string ServerConf::KEY_LOCATION             = "location";
const std::string ServerConf::KEY_CGI                  = "cgi";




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
    }
    return(*this);
}


ServerConf::ServerConf(std::ifstream& ifs): autoindex_("off"), parse_status_(true), parse_stat_(0)
{
    if(!parseConf_(ifs))
        throw ServerConf::ParsingConfException();

    for (std::map<std::string, std::map<std::string, std::string> >::const_iterator it = location_.begin(); it != location_.end(); ++it) {
        std::cout << "location: '" << it->first << "'" << std::endl;
        for (std::map<std::string, std::string>::const_iterator inner_it = it->second.begin(); inner_it != it->second.end(); ++inner_it) {
            std::cout << "  " << inner_it->first << ": '" << inner_it->second << "'" << std::endl;
        }
    }
}

const std::map<std::string, bool>& ServerConf::getValidKeys() {
    static std::map<std::string, bool> keys;
    if (keys.empty()) {
        keys[KEY_INDEX]                = true;
        keys[KEY_LISTEN]               = true;
        keys[KEY_SERVER_NAME]          = true;
        keys[KEY_CLIENT_MAX_BODY_SIZE] = true;
        keys[KEY_ALLOWED_METHODS]      = true;
        keys[KEY_ROOT]                 = true;
        keys[KEY_ERROR_PAGE]           = true;
        keys[KEY_AUTOINDEX]            = true;
        keys[KEY_RETURN]               = true;
        keys[KEY_LOCATION]             = true;
        keys[KEY_CGI]                  = true;
    }
    return keys;
}

bool ServerConf::isValidKeyword_(const std::string& keyword) {
    return getValidKeys().count(keyword) > 0;
}

bool ServerConf::isValidLocationDirective_(const std::string& keyword) {
    return
        keyword == KEY_ALLOWED_METHODS ||
        keyword == KEY_RETURN ||
        keyword == KEY_ROOT ||
        keyword == KEY_AUTOINDEX ||
        keyword == KEY_INDEX ||
        keyword == KEY_CGI
    ;      
}

const char* ServerConf::ParsingConfException::what() const throw() {
    return "webserv: parsing conf error";
}

bool ServerConf::parseConf_(std::ifstream& ifs){
    
    std::string     line;
    while(getline(ifs,line))
    {
        if (parse_stat_ == PARSE_LOCATION_ONGOING_ || line.find("location:") != std::string::npos)
            parseLocationEntry_(line);
        // else if (line.find("listen:"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // else if (line.find("listen"))
        //     yyuuuu(line);
        // if (line.find("server:") == 0)
        //     break;
        if(!parse_status_)
            return(false);
    }
    
    return true;
}

// TODO: do the parsing of the route around the : character
std::string ServerConf::startNewLocation_(std::stringstream& ss)
{
    std::string word, route;

    ss >> word;
    if (word != "location:") {
        parse_stat_ = PARSE_ERROR_;
        std::cerr << "location: bad format: '" << word << "'" << std::endl;
        return route;
    }
    ss >> word;
    // NOTE: For now, I don't accept { to be stick to a location like so: /blog/{
    if (word.find("{") != std::string::npos) {
        parse_stat_ = PARSE_ERROR_;
        return route;
    }
    route = word;
    if (location_.count(route)) {
        parse_stat_ = PARSE_ERROR_;
        std::cerr << "location: route duplicate '" << word << "'" << std::endl;
        return route;
    }
    ss >> word >> std::ws;
    if (word == "{" && !ss.eof()) {
        parse_stat_ = PARSE_ERROR_;
        return route;
    }
    parse_stat_ = PARSE_LOCATION_ONGOING_;
    return route;
}

// TODO: remove support of spaces inside filepath & URI
// TODO: remove support of double quotes as a metacharacter
// TODO: refuse extra entries for (index, root, allowed_methods), return, autoindex
// TODO: parsing of autoindex?
// TODO: parsing of allowed method?
// TODO: integrate parsing of index
// TODO: integrate parsing of root
// TODO: parsing of return
// TODO: make the code cleaner
// TODO: make display of error message more accurate & cleaner
// TODO: check if error handling on function like getline, etc. is handled correctly
// ENHANCEMENT: make {} position less rigid
void    ServerConf::parseLocationEntry_(const std::string& line)
{
    std::stringstream  ss(line);
    std::string         word;
    static std::string  route;

    // std::cout << "line: " << line << std::endl;
    // Skip leading spaces
    ss >> std::ws;
    if (ss.eof()) // if the line was empty
        return ;

    if (parse_stat_ != PARSE_LOCATION_ONGOING_) {
        route = startNewLocation_(ss);
        parse_status_ = !(parse_stat_ == PARSE_ERROR_);
        return ;
    }
    getline(ss, word, ':');
    if (word == "}" && ss.eof()) {
        parse_stat_ = 0;
        return ;
    }
    std::string key, value;
    key = word;
    if (!isValidLocationDirective_(key)) {
        parse_status_ = false;
        parse_stat_ = -1;
        return ;
    }
    if (location_[route].count(key)) {
        parse_status_ = false;
        parse_stat_ = -1;
        std::cerr << "location: route '" << route << "': directive duplicate '" << key << "'" << std::endl;
        return ;
    }
    ss >> std::ws;
    getline(ss, value);
    if (value.empty()) {
        parse_status_ = false;
        parse_stat_ = -1;
        return ;
    }
    value = value.substr(0, value.find_last_not_of(' ') + 1);
    if (key == KEY_ROOT || key == KEY_INDEX) {
        // std::cout << "route:"  << route << ", key: " << key << ", value: " << value << std::endl;
        std::string::size_type  first_double_quote_idx = value.find_first_of('"');
        std::string::size_type  second_double_quote_idx = value.find_first_of('"', first_double_quote_idx + 1);
        if ((first_double_quote_idx != std::string::npos && second_double_quote_idx == std::string::npos) ||
            (first_double_quote_idx != std::string::npos && second_double_quote_idx != std::string::npos &&
                (second_double_quote_idx != value.length() - 1 ||
                 value.find_first_of('"', second_double_quote_idx + 1) != std::string::npos))) {
            parse_status_ = false;
            parse_stat_ = -1;
            return ;
        }
        if (first_double_quote_idx != std::string::npos) {
            std::stringstream   ss2(value);
            std::string tmp, chunk;
            getline(ss2, chunk, '"');
            tmp += chunk;
            getline(ss2, chunk, '"');
            tmp += chunk;
            value = tmp;
        }
    }
    location_[route][key] = value;
}
