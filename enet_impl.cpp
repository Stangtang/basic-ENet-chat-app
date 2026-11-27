#if defined(_WIN32)

// link the Windows libraries ENet needs
#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "Winmm.lib")

#else
// no extra linker flags needed on linux?

#endif

#define ENET_IMPLEMENTATION
#include "enet.h"  // IWYU pragma: keep