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
                    error_pages_[nbr] = sub_chunk;
                }
            }
        }
    }
    if(i <=1)
        parse_status_= false;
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


std::string ServerConf::handleRoot(std::string line)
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
                return(chunk);
            }
            else if(countword > 1)
            {
                parse_status_ = false;
                return(NULL);    
            }
        }
    }
    if(i <=1)
        parse_status_= false;
    return(NULL);

}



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


std::string ServerConf::handleIndex_(std::string line)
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
                return(chunk);
            }
            else if(countword > 1)
            {
                parse_status_ = false;
                return(NULL);    
            }
        }
    }
    if(i <=1)
        parse_status_= false;
    return(NULL);

}




void ServerConf::handleServerName_(std::string line)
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
                server_name_ = chunk;
            else if(countword > 1)
                parse_status_ = false;    
        }
    }
    if(i <=1)
        parse_status_= false;

}


bool static checkIntPort(const long value)
{
    if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
    {
        if(value < 0 || value > 65535)
         return false;
        else 
            return true;
    }
    else
    {
        return false;   
    }
}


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
        listen_[ip_host] = value;
    }    
    else
    {
        parse_status_ = false;
        return;
    }
    std::map<std::string, unsigned int>::iterator it;

    for (it = listen_.begin(); it != listen_.end(); ++it) 
    {
        std::cout << it->first << ": " << it->second << std::endl;
    }

    
}




static bool checkIntSize(const long value)
{
    if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
    {
        if(value < 0 || value > 1024)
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
        // std::cout<< line <<std::endl;
        if(line.find("server_name") != std::string::npos)
        {
            handleServerName_(line);
            std::cout << server_name_ << std::endl;
        }
         if (line.find("listen:") != std::string::npos)
         {
            handleListen_(line);
            // std::cout<< line <<std::endl;

         }

        
        if (line.find("client_max_body_size:") != std::string::npos)
        {
            clientBodySize(line);
            std::cout << client_max_body_size_ << std::endl;
        }
        if (has_exact_key(line,"index"))
        {
            if(index.empty())
            {
                index = handleIndex_(line);
                std::cout<<index<<std::endl;
            }
            /// else pour les autres index

        }

         if (line.find("root:") != std::string::npos)
        {
            if(root_.empty())
            {
                root_= handleRoot(line);
                std::cout<<root_<<std::endl;
            // else if (line.find("listen"))
            //     yyuuuu(line);
            }
        }

         if (line.find("allowed_methods:") != std::string::npos)
        {
            //peut on modifier l autorisation des methodes dans location??
            allowed_methods_ =  handleMethods_(line);
            std::cout<< allowed_methods_<<std::endl;

        }
       
            // yyuuuu(line);

         if (line.find("error_page:") != std::string::npos)
         {
            handleErrorPage_(line);
            for (std::map<unsigned int, std::string>::iterator it = error_pages_.begin(); it != error_pages_.end(); ++it) {
                std::cout << "Code: " << it->first << " - Message: " << it->second << std::endl;
            }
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
        //     yyuuuu(line);
        if (line.find("server:") == 0)
            break;
        if(!parse_status_)
            return(false);
    }
    
    return true;
}