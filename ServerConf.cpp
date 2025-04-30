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


std::string ServerConf::handleMethods_(std::string line)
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


bool ServerConf::parseConf_(std::ifstream& ifs)
{

    std::string     line;
    while(getline(ifs,line))
    {

         if (line.find("allowed_methods:") != std::string::npos)
        {
            //peut on modifier l autorisation des methodes dans location??
            allowed_methods_ =  handleMethods_(line);
            std::cout<< allowed_methods_<<std::endl;

        }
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
        // else if (line.find("listen"))
            // yyuuuu(line);
        if (line.find("server:") == 0)
            break;
        if(!parse_status_)
            return(false);
    }
    
    return true;
}