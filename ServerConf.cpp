#include <ServerConf.hpp>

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

ServerConf::ServerConf(std::ifstream& ifs): parse_status_(true), autoindex_("off")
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

         if (line.find("listen:"))
            yyuuuu(line);
        else if (line.find("listen"))
            yyuuuu(line);
        else if (line.find("listen"))
            yyuuuu(line);
        else if (line.find("listen"))
            yyuuuu(line);
        else if (line.find("listen"))
            yyuuuu(line);
        else if (line.find("listen"))
            yyuuuu(line);
        else if (line.find("listen"))
            yyuuuu(line);
        if (line.find("server:") == 0)
            break;
        if(!parse_status_)
            return(false);
    }
    
    return true;
}