#if RVS_WITH_PROFILER
#include <tracy/Tracy.hpp>
#define RVS_PROFILE ZoneScoped
#define RVS_PROFILE_FRAME(x) FrameMark
#define RVS_PROFILE_SECTION(x) ZoneScopedN(x)
#define RVS_PROFILE_TAG(y, x) ZoneText(x, strlen(x))
#define RVS_PROFILE_LOG(text, size) TracyMessage(text, size)
#define RVS_PROFILE_VALUE(text, value) TracyPlot(text, value)

// Memory profiler:
#include <tracy/TracyC.h>
#define LUXE_PROFILE_ALLOC(p, size) TracyCAllocS(p, size, 12)
#define LUXE_PROFILE_FREE(p) TracyCFreeS(p, 12)


// TODO add GPU https://luxeengine.com/integrating-tracy-profiler-in-cpp/ as a class
#else
#define RVS_PROFILE
#define RVS_PROFILE_FRAME(x)
#define RVS_PROFILE_SECTION(x)
#define RVS_PROFILE_TAG(y, x)
#define RVS_PROFILE_LOG(text, size)
#define RVS_PROFILE_VALUE(text, value)

#define RVS_PROFILE_ALLOC(p, size) 
#define RVS_PROFILE_FREE(p) 
#endif