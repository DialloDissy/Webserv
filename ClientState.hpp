#ifndef CLIENT_STATE_HPP
#define CLIENT_STATE_HPP

# include <ctime>           // for time_t
# include "defs.hpp"        // for HttpStatusCode

struct ClientState {
    bool            connection_alive;
    HttpStatusCode  status_code;
    int             socket_fd;
    time_t          last_activity;
};

#endif // CLIENT_STATE_HPP
