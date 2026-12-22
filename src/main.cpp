#include "app/App.h"

#include <exception>
#include <iostream>

int main()
{
    try
    {
        optics::App application;
        return application.run();
    }
    catch (const std::exception& exception)
    {
        std::cerr << "Fatal error: " << exception.what() << '\n';
        return 1;
    }
}
