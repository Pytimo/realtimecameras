#include "cshowcaseapplication.h"
#include "demomain.h"

int main(int argc, char** argv)
{
    return rtc::demo::runDemo<CShowcaseApplication>(argc, argv, "Real-Time Cameras - Showcase");
}
