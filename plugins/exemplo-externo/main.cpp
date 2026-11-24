#include "ExemploPlugin.h"
#include "RunPlugin.h"

int main(int argc, char **argv)
{
    exemplo::ExemploPlugin plugin;
    return airo::plugin::sdk::runPlugin(argc, argv, plugin);
}
