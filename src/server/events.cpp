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


void NSDriverManagerEventHanlder::register_device(const string& id) {

    // Prevent duplicate registration if an event arrives during the initial scan.
    for (const auto& existing : m_registered_devices)
        if (existing == id)
            return;

    //  Only care about network devives (@todo only sub to eth/wifi?)
    device_identification_t info = get_device_identification(id);
    if (info.driver_type != DriverType::ETHERNET)
        return;

    // Register interface
    m_registered_devices.push_back(id);
    auto* en0 = new EthernetInterface(id);
    m_network->add_interface(en0);

    klog("added ethernet interface with device id=%s\n", id.c_str());

}


void NSDriverManagerEventHanlder::on_driver_ready(mstring id) {
    register_device(id);
}

bool NSDriverManagerEventHanlder::try_setup() {

    // Already setup
    if (m_initial_scan_done)
        return true;

    // Ensure events are listened to, so new events aren't missed
    if (!try_setup_self())
        return false;

    // Try scan all existing devices for any already setup network devices
    int count = get_device_count();
    for (int id = 0; id < count; ++id)
        register_device(mstring(id));

    m_initial_scan_done = true;
    return true;
}
