#if defined(_WIN32)

// link suggestions
#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "Winmm.lib")

#else
// not sure what to include here

#endif

#define ENET_IMPLEMENTATION
#include "enet.h"  // IWYU pragma: keep