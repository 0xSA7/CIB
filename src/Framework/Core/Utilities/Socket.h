#ifndef _SOCKET_H_
#define _SOCKET_H_

#include <stdio.h>
#include <string>
#include <string.h>
#include "Performance.h"

using namespace utility;

#ifdef _VRXEVO
    #define POLLIN      0x0001    /* There is data to read */
    #define POLLPRI     0x0002    /* There is urgent data to read */
    #define POLLOUT     0x0004    /* Writing now will not block */
    #define POLLERR     0x0008    /* Error condition */
    #define POLLHUP     0x0010    /* Hung up */
    #define POLLNVAL    0x0020    /* Invalid request: fd not open */
#else
    #include <unistd.h>
    #include <sys/poll.h>
    #include <sys/socket.h>
    #include <errno.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <fcntl.h>
#endif

namespace communication
{

enum SockError
{
    seOK,
    seConnectionError,
    seNoData
};

enum SockType
{
    stClient,
    stServer
};

class Socket
{
private:
    int                         m_fd;
    int                         m_fd_access;
    unsigned short              m_port;
    bool                        timedOut(int timeout);
    utility::Performance        m_performance;

public:
    /**
     * @brief Default constructor
     */
    Socket                                ( );
    ~Socket                               ( );
    /**
     * @brief Initialize socket of sockType
     * @param[in] sockType type of socket: client/server
     * @param[in] port port to bind/connect to
     * @return SockError
     */
    SockError             init            (SockType sockType, unsigned short port);
    /**
     * @brief Connects to provided address and port (passed in init())
     * @param[in] addr address of server
     * @param[in] timeoutMsec timeout (0 - returns without blocking, -1 blocks, >0 waits)
     */
    SockError             connect         (const std::string& addr, int timeoutMsec);
    /**
     * @brief Takes first pending connection from accept queue
     * param[in] timeoutMsec timeout (0 - returns without blocking, -1 blocks, >0 waits)
     */
    SockError             accept          (int timeoutMsec);
    /**
     * @brief Receives data
     * @param[out] buf pointer to buffer
     * @param[in] len length of a buffer
     * @param[in] timeout timeout (0 - returns without blocking, -1 blocks, >0 waits)
     * @param[out] bytesRead returns how many bytes were actually received
     */
    SockError             recv            (char *buf, size_t len, int timeout, size_t *bytesRead = 0);
    /**
     * @brief Sends data
     * @param[in] buf pointer to buffer, containing data
     * @param[in] len length of a buffer
     * @param[in] timeoutMsec timeout (0 - returns without blocking, -1 blocks, >0 waits)
     * @param[out] bytesRead returns how many bytes were actually sent
     */
    SockError             send            (const char *buf, size_t len, int timeoutMsec, size_t *bytesRead = 0);
    /*
     * @brief Closes socket
     */
    void                  close           ( );
};
}
#endif
