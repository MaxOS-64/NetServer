//
// Created by Max Tyson on 09/12/2026.
//

#include <server/events.h>

#include "libdriver/server/ethernet_client.h"


using namespace MaxOS;
using namespace MaxOS::KPI;
using namespace LibDriver;
using namespace LibDriver::generic;
using namespace NetServer;
using namespace NetServer::server;
using namespace NetServer::interface;
using namespace NetServer::network;

NSDriverManagerEventHanlder::NSDriverManagerEventHanlder(NetworkManager* network)
: m_network(network)
{

}

NSDriverManagerEventHanlder::~NSDriverManagerEventHanlder() = default;

void NSDriverManagerEventHanlder::on_driver_ready(mstring id) {
    
    //  Only care about network devives (@todo only sub to eth/wifi?)
    device_identification_t info =  get_device_identification(id);
    if (info.driver_type != DriverType::ETHERNET)
        return;

    // Register interface
    auto en0 = new EthernetInterface(id);
    m_network->add_interface(en0);

    klog("added ethernet interface with device id=%s\n", id.c_str());
}
