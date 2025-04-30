#include <ServerConf.hpp>
#include <sstream>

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


ServerConf::ServerConf(std::ifstream& ifs): autoindex_("off"), parse_status_(true), parse_state_(0)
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
        if (parse_state_ == PARSE_LOCATION_ONGOING_ || line.find("location:") != std::string::npos)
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

std::string ServerConf::startNewLocation_(std::stringstream& ss)
{
    std::string word, route;

    getline(ss, word, ':');
    if (word != KEY_LOCATION) {
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: bad format: '" << word << "'" << std::endl;
        return route;
    }
    ss >> word;
    // NOTE: For now, I don't accept { to be stick to a location like so: /blog/{
    if (word.find("{") != std::string::npos) {
        parse_state_ = PARSE_ERROR_;
        return route;
    }
    route = word;
    if (location_.count(route)) {
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: route duplicate '" << word << "'" << std::endl;
        return route;
    }
    ss >> word >> std::ws;
    if (word == "{" && !ss.eof()) {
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
        { KEY_ROOT, &ServerConf::handleRoot },
        { KEY_INDEX, &ServerConf::handleIndex },
        { KEY_AUTOINDEX, &ServerConf::handleAutoindex },
        { KEY_ALLOWED_METHODS, &ServerConf::handleAllowedMethods },
        { KEY_RETURN, &ServerConf::handleReturn },
        { 0, 0 } // sentinel
    };

    for (int i = 0; handlers[i].key; ++i) {
        if (key == handlers[i].key) {
            return (this->*handlers[i].func)(line);
        }
    }
    return "";
}


static  bool isValidUriChar(char c) {
    return (std::isalnum(static_cast<unsigned char>(c)) ||
            c == '-' || c == '.' || c == '_' || c == '~' ||
            c == ':' || c == '/' || c == '?' || c == '#' ||
            c == '[' || c == ']' || c == '@' ||
            c == '!' || c == '$' || c == '&' || c == '\'' ||
            c == '(' || c == ')' || c == '*' || c == '+' ||
            c == ',' || c == ';' || c == '=');
}

// WARN: % is not handled
static bool isValidURI(const std::string& uri) {

    for (std::string::const_iterator it = uri.begin(); it != uri.end(); ++it) {
        if (!isValidUriChar(*it))
            return false;
    }
    return true;
}

std::string ServerConf::handleRoot(const std::string& value)
{
    return value;
}

std::string ServerConf::handleIndex(const std::string& value)
{
    return value;
}

std::string ServerConf::handleAllowedMethods(const std::string& value)
{
    return value;
}

std::string ServerConf::handleAutoindex(const std::string& value)
{
    std::stringstream ss(value);
    std::string word;


    ss >> word >> std::ws;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: empty directive" << std::endl;
        return "";
    }
    if (!ss.eof()) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: autoindex: more than 2 value entries " << std::endl;
        return "";
    }
    if (word != "on" && word != "off") {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: autoindex: invalid value '" << word << "'" << std::endl;
        return "";
    }
    return word;
}

std::string ServerConf::handleReturn(const std::string& value)
{
    std::stringstream   ss(value);
    std::string         word, ret_val;
    std::string         valid_code("301 302 303 307 308");

    ss >> word;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: empty directive" << std::endl;
        return "";
    }
    if (valid_code.find(word) == std::string::npos) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: return: unsuported code '" << word << "'" << std::endl;
        return "";
    }
    ret_val += word + " ";
    ss >> word >> std::ws;
    if (word.empty())
    {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: return: missing uri" << std::endl;
        return "";
    }
    if (!isValidURI(word)) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: return: invalid uri: " << word << std::endl;
        return "";
    }
    if (!ss.eof()) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: return: more than 2 value entries " << std::endl;
        return "";
    }
    ret_val += word;
    return ret_val;
}

// TODO: make display of error message more accurate & cleaner
// TODO: make the code cleaner
// TODO: integrate allowed method
// TODO: integrate parsing of index
// TODO: integrate parsing of root
// TODO: refuse extra entries for (index, root, allowed_methods)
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
        parse_state_ = PARSE_NORMAL_STATE;
        return ;
    }
    // Directive validation
    std::string key, value;
    key = word;
    if (!isValidLocationDirective_(key)) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: invalid directive: '" << key << "'" << std::endl;
        return ;
    }
    if (location_[route].count(key)) {
        parse_status_ = false;
        parse_state_ = PARSE_ERROR_;
        std::cerr << "location: route '" << route << "': directive duplicate '" << key << "'" << std::endl;
        return ;
    }
    // Add directive
    getline(ss, value, ':');
    location_[route][key] = addLocationDirective_(key, value);

    // ss >> std::ws;
    // getline(ss, value);
    // if (value.empty()) {
    //     parse_status_ = false;
    //     parse_state_ = PARSE_ERROR_;
    //     std::cerr << "location: empty directive" << std::endl;
    //     return ;
    // }
    // // Remove trailing spaces
    // value = value.substr(0, value.find_last_not_of(' ') + 1);
    // // Add directive
    // location_[route][key] = value;
}
