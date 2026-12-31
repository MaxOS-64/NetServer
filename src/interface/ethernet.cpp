//
// Created by Max Tyson on 01/11/2026.
//

#include <interface/ethernet.h>

using namespace MaxOS;
using namespace MaxOS::common;
using namespace MaxOS::KPI;
using namespace NetServer;
using namespace NetServer::interface;
using namespace LibDriver;
using namespace LibDriver::generic;
using namespace LibDriver::generic;
using namespace LibNet;
using namespace LibNet::address;

EthernetInterface::EthernetInterface(const string& driver_id)
: EventHandler_Ethernet(driver_id),
  m_ethernet_driver(driver_id)
{

    m_mtu_size = ETHERNET_DEFAULT_MTU_SIZE;

}

EthernetInterface::~EthernetInterface() = default;

void EthernetInterface::send(byte_span_t data) {
    m_ethernet_driver.send(data);
}

void EthernetInterface::on_data_received(byte_span_t data) {
    receive(data);
}

bool EthernetInterface::poll() {

    // Still setting up
    if (!is_ready()) {

        // Driver not setup yet yet
        if (!try_setup_self())
            return false;

        set_mac_address(mac_t(m_ethernet_driver.get_mac_address()));

        // @todo DHCP, currently QEMU user network
        configure(ipv4_address_t(10, 0, 2, 15), Subnet(ipv4_address_t(10, 0, 2, 0), 24), ipv4_address_t(10, 0, 2, 2));

        klog("Ethernet interface ready: mac %s\n", mac().to_string().c_str());
        return true;
    }

    // Handle driver events
    return process_next();
}


