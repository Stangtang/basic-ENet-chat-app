#ifdef _WIN32

#include <winsock2.h>
#pragma comment(lib, "Ws2_32.lib")
#define poll WSAPoll
typedef WSAPOLLFD pollfd;

#else

#include <poll.h>

#endif