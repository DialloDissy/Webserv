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

ServerConf::ServerConf(std::ifstream& ifs): parse_status_(true), autoindex_("off"), parse_stat_(0)
{
    if(!parseConf_(ifs))
        throw ServerConf::ParsingConfException();
}

const char* ServerConf::ParsingConfException::what() const throw() {
    return "webserv: parsing conf error";
}

bool ServerConf::parseConf_(std::ifstream& ifs){

    std::string     line;
    while(getline(ifs,line))
    {
        if (parse_stat_ == 1 || line.find("location:"))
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

void    ServerConf::parseLocationEntry_(const std::string& line)
{
    std::istringstream  iss(line);
    std::string         word;
    static std::string  main_key;

    if (parse_stat_ != 1) {
        iss >> word;
        if (word != "location:") {
            parse_status_ = false;
            parse_stat_ = -1;
            return ;
        }
        iss >> word;
        // NOTE: For now, I don't accept { to be stick to a location like so: /blog/{
        if (word.find("{") != std::string::npos) {
            parse_status_ = false;
            parse_stat_ = -1;
            return ;
        }
        main_key = word;
        iss >> word;
        if (word == "{" && !iss.eof()) {
            parse_status_ = false;
            parse_stat_ = -1;
            return ;
        }
        parse_stat_ = 1;
        return ;
    }
    std::string key, value;
    iss >> key;
    size_t value_idx = iss.str().find_first_not_of(' ');
    if (value_idx == std::string::npos) {
        parse_status_ = false;
        parse_stat_ = -1;
        return ;
    }
    value = iss.str().substr(value_idx);
    location_[main_key][key] = value;
}
