#include <ServerConf.hpp>
#include <sstream>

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

const char* ServerConf::ParsingConfException::what() const throw() {
    return "webserv: parsing conf error";
}

bool ServerConf::parseConf_(std::ifstream& ifs){

    std::string     line;
    while(getline(ifs,line))
    {
        if (parse_stat_ == 1 || line.find("location:") != std::string::npos)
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

// TODO: handle file paths with spaces
// TODO: handle newlines inside location {}
// TODO: check if keys are valid before adding them to the map
void    ServerConf::parseLocationEntry_(const std::string& line)
{
    std::stringstream  ss(line);
    std::string         word;
    static std::string  route;

    // std::cout << "line: " << line << std::endl;
    if (parse_stat_ != 1) {
        // std::cout << "location parsing start..." << std::endl;
        ss >> word;
        if (word != "location:") {
            parse_status_ = false;
            parse_stat_ = -1;
            std::cerr << "location: bad format: '" << word << "'" << std::endl;
            return ;
        }
        ss >> word;
        // NOTE: For now, I don't accept { to be stick to a location like so: /blog/{
        if (word.find("{") != std::string::npos) {
            parse_status_ = false;
            parse_stat_ = -1;
            return ;
        }
        route = word;
        ss >> word >> std::ws;
        if (word == "{" && !ss.eof()) {
            parse_status_ = false;
            parse_stat_ = -1;
            return ;
        }
        parse_stat_ = 1;
        return ;
    }
    ss >> std::ws;
    getline(ss, word, ':');
    if (word == "}" && ss.eof()) {
        parse_stat_ = 0;
        return ;
    }
    std::string key, value;
    key = word;
    ss >> std::ws;
    getline(ss, value);
    if (value.empty()) {
        parse_status_ = false;
        parse_stat_ = -1;
        return ;
    }
    value = value.substr(0, value.find_last_not_of(' ') + 1);
    location_[route][key] = value;
}
