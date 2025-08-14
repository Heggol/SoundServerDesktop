#include <exception>
#include <iostream>

#include "Application.h"

int main()
{
    try
    {
        SoundServer::Application app;
        app.Run();
    }
    catch(const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return -1;
    }
}