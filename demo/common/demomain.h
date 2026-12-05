#pragma once

#include "ogre/crtcapplication.h"

#include <string>
#include <utility>

namespace rtc::demo {

/// Shared main() body: parse the command line, run the application, return its exit code.
template <typename TApplication>
int runDemo(int const argc, char** const argv, std::string title)
{
    SApplicationConfig config;
    config.title = std::move(title);

    std::string error;
    if (!config.parseCommandLine(argc, argv, error))
    {
        reportError(error, true);
        return 2;
    }

    TApplication application(std::move(config));
    return application.run();
}

} // namespace rtc::demo
