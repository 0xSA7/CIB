#include "Socket.h"

#include <time.h>
#include <ctime>

#ifdef _VRXEVO
#include <SVC_NET.H>

struct pollfd
{
    int fd;
    short events;
    short revents;
};

static int poll(struct pollfd *ufds, unsigned int nfds, int timeout)
{
    fd_set *preadset, *pwriteset, readset, writeset, errorset;
    struct timeval tv;

    FD_ZERO(&readset);
    FD_ZERO(&writeset);
    FD_ZERO(&readset);

    int maxfd = -1;
    preadset = pwriteset = 0;

    for(int i = 0; i < nfds; i++)
    {
        if(ufds[i].events & POLLIN)
        {
            FD_SET(ufds[i].fd, &readset);
            preadset = &readset;
        }
        if(ufds[i].events & POLLOUT)
        {
            FD_SET(ufds[i].fd, &writeset);
            pwriteset = &writeset;
        }
        FD_SET(ufds[i].fd, &errorset);
        if(maxfd < ufds[i].fd) maxfd = ufds[i].fd;
    }

    if(maxfd == -1 || (!preadset && !pwriteset)) return -1;

    if(timeout >= 0)
    {
        tv.tv_sec = timeout/1000;
        tv.tv_usec = timeout%1000*1000;
    }
    int res = select(maxfd + 1, preadset, pwriteset, &errorset, timeout >= 0? &tv : 0);
    for(size_t i = 0; i < nfds; i++)
    {
        ufds[i].revents = 0;
        if(preadset && FD_ISSET(ufds[i].fd, preadset)) ufds[i].revents |= POLLIN;
        if(pwriteset && FD_ISSET(ufds[i].fd, pwriteset)) ufds[i].revents |= POLLOUT;
        if(FD_ISSET(ufds[i].fd,&errorset)) ufds[i].revents |= POLLERR;
    }
    return res;
}
#endif
static bool setNonBlock(int fd)
{
#ifdef _VRXEVO
    int bogus = 1;
    return (socketioctl(fd, FIONBIO, &bogus) == 0);
#else
    int flags = fcntl(fd, F_GETFL, 0);
    return (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0);
#endif
}
namespace communication
{
bool Socket::timedOut(int timeoutMsec)
{

    if (m_performance.get(Performance::cnSocketPollTime) > (timeoutMsec / 1000))
    {
        return true;

    }
    return false;
}

Socket::Socket() :
    m_fd(-1), m_fd_access(-1), m_performance()
{
}

Socket::~Socket()
{
    close();
}

SockError Socket::init(SockType sockType, unsigned short port)
{
    close();
    m_port = port;
    if (sockType == stServer)
    {
        if ((m_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
        {
            return seConnectionError;
        }

        struct sockaddr_in socket_addr;
        memset(&socket_addr, 0, sizeof(socket_addr));
        socket_addr.sin_family = AF_INET;
        socket_addr.sin_port = htons(m_port);
        socket_addr.sin_addr.s_addr = INADDR_ANY;

        int on = 1;
        setsockopt(m_fd, SOL_SOCKET, SO_REUSEADDR, (const char*) &on, sizeof(on));
        if (::bind(m_fd, (struct sockaddr*) &socket_addr, sizeof(socket_addr)) == -1)
        {
            close();
            return seConnectionError;
        }
        setNonBlock(m_fd);

        if (::listen(m_fd, 10) == -1)
        {
            close();
            return seConnectionError;
        }
    }
    else if (sockType == stClient)
    {
        //0 - PROTOTCP
        if ((m_fd_access = ::socket(AF_INET, SOCK_STREAM, 0)) == -1)
        {
            return seConnectionError;
        }
    }
    return seOK;
}

SockError Socket::send(const char* buf, size_t len, int timeoutMsec, size_t *bytesRead)
{
    size_t pos = 0;
    if(bytesRead)
        *bytesRead = 0;
    struct pollfd pf = { m_fd_access, POLLOUT };
    m_performance.clear(Performance::cnSocketPollTime);
    m_performance.start(Performance::cnSocketPollTime);
    while (pos < len)
    {
        int r = poll(&pf, 1, timeoutMsec);

        // if error occured and no POLLOUT
        if ((r == -1) || (!(pf.revents & POLLOUT)))
        {
            if (pf.revents & POLLERR)
            {
                return seConnectionError;
            }
        }

        //if no data, check for timeout
        if (r == 0 || !(pf.revents & POLLOUT))
        {
            if (timedOut(timeoutMsec))
                //if no time left, return timeout status
                return seConnectionError;
            else
                continue;
        }
        else if (r > 0)
        {
            int n = ::send(m_fd_access, &buf[pos], len - pos, 0);

            if (n == -1)
            {
                return seConnectionError;

            }
            else if (n > 0)
                pos += n;
        }
    }
    if(bytesRead)
        *bytesRead = pos;
    return seOK;
}
SockError Socket::accept(int timeoutMsec)
{

    SockError res = seOK;
    struct sockaddr_in sock_addr;
    size_t sock_size;
    m_performance.clear(Performance::cnSocketPollTime);
    m_performance.start(Performance::cnSocketPollTime);
    while (1)
    {
        sock_size = sizeof(sock_addr);
        m_fd_access = ::accept(m_fd, (struct sockaddr *) &sock_addr, &sock_size);
        if (m_fd_access < 0)
        {
            if (timedOut(timeoutMsec))
            {
                res = seConnectionError;
                break;
            }
        }
        else if (m_fd_access > 0)
        {
            int on = 1;
            setsockopt(m_fd_access, SOL_SOCKET, SO_KEEPALIVE, (const char*) &on, sizeof(on));
            setNonBlock(m_fd_access);
            break;
        }
    }

    return res;
}

SockError Socket::connect(const std::string& addr, int timeoutMsec)
{
    SockError res = seOK;
    struct sockaddr_in socket_addr;

    m_performance.clear(Performance::cnSocketPollTime);
    m_performance.start(Performance::cnSocketPollTime);

    memset(&socket_addr, 0, sizeof(socket_addr));
    socket_addr.sin_family = AF_INET;
    socket_addr.sin_port = htons(m_port);
    in_addr_t addr_t = inet_addr(addr.c_str());
    socket_addr.sin_addr.s_addr = addr_t;

    while (1)
    {
        if (!::connect(m_fd_access, (struct sockaddr*) &socket_addr, sizeof(socket_addr)))
        {
            setNonBlock(m_fd_access);
            break;
        }
        else if (timedOut(timeoutMsec))
        {
            res = seConnectionError;
            break;
        }
    }

    return res;
}

SockError Socket::recv(char* buf, size_t len, int timeoutMsec, size_t *bytesRead)
{
    size_t pos = 0;
    if(bytesRead)
        *bytesRead = 0;
    m_performance.clear(Performance::cnSocketPollTime);
    m_performance.start(Performance::cnSocketPollTime);
    while (pos < len)
    {
        struct pollfd pf = { m_fd_access, POLLIN };
        int r = poll(&pf, 1, timeoutMsec);
        if (r == 0)
        {
            if (timedOut(timeoutMsec))
            {
                return seNoData;
            }
            else
                continue;
        }
        if (r == -1)
        {
            return seConnectionError;
        }

        int n = ::recv(m_fd_access, &buf[pos], len - pos, 0);

        if (n == -1)
        {
            return seConnectionError;
        }
        if (n == 0)
        {
            return seNoData;
        }
        pos += n;
    }
    if(bytesRead)
        *bytesRead = pos;
    return seOK;
}

void Socket::close()
{
    if (m_fd != -1)
    {
        ::close(m_fd);
        m_fd = -1;
    }

    if (m_fd_access != -1)
    {
        ::close(m_fd_access);
        m_fd_access = -1;
    }
}
}
