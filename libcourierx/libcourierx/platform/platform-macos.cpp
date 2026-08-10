#include "platform.h"

#include <unistd.h>


bool isRunningAsAdmin()
{
    return (geteuid() == 0);
}

void logDeviceInfo() {}
