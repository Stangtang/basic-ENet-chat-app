#ifdef _WIN32

#include <winsock2.h>
#define poll WSAPoll
typedef WSAPOLLFD pollfd;

#else

#include <poll.h>

#endif