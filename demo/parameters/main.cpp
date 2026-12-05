#include "cparametersapplication.h"
#include "demomain.h"

int main(int argc, char** argv)
{
    return rtc::demo::runDemo<CParametersApplication>(argc, argv, "Real-Time Cameras - Camera Parameters");
}
