//
// Created by Max Tyson on 01/11/2026.
//

#include <interface/interface.h>


using namespace MaxOS;
using namespace MaxOS::KPI;
using namespace NetServer;
using namespace NetServer::interface;
using namespace LibNet;
using namespace LibNet::address;

InterfaceBinding::InterfaceBinding(Interface* interface)
: m_interface(interface)
{
    m_interface->bind(this);
}

InterfaceBinding::~InterfaceBinding() = default;

void InterfaceBinding::handle_packet(MaxOS::common::byte_span_t data) {

    NOT_IMPLEMENTED;

}

void InterfaceBinding::send(MaxOS::common::byte_span_t data) {
    m_interface->send(data);
}

Interface::Interface() {
}

Interface::~Interface() = default;


void Interface::set_ipv4_address(ipv4_address_t address) {
    m_ipv4_address = address;
}

void Interface::set_mac_address(mac_t mac) {
    m_mac_address = mac;
}

void Interface::configure(ipv4_address_t address, Subnet subnet, ipv4_address_t gateway,  ipv4_address_t dns_server) {
    m_ipv4_address = address;
    m_subnet_mask = subnet;
    m_gateway = gateway;
    m_dns_server = dns_server;

    klog("Ethernet interface: network ready with ip  %s\n", address.to_string().c_str());
    m_ready = true;
}

void Interface::bind(InterfaceBinding* binding) {
    m_binding.push_back(binding);
}

void Interface::unbind(InterfaceBinding* binding) {
    m_binding.erase(binding);
}

void Interface::receive(common::byte_span_t data) {

    for (const auto& binding : m_binding)
        binding->handle_packet(data);

}

void Interface::send(MaxOS::common::byte_span_t data) {

    NOT_IMPLEMENTED;

}

mac_t Interface::mac() const {

    return m_mac_address;

}

ipv4_address_t Interface::ipv4_address() const {
    return m_ipv4_address;
}

Subnet Interface::subnet() const {
    return m_subnet_mask;
}

ipv4_address_t Interface::gateway() const {
    return m_gateway;
}

ipv4_address_t Interface::dns() const {
    return m_dns_server;
}

bool Interface::ready() const {
    return m_ready && m_driver_ready;
}

bool Interface::driver_ready() const {
    return m_driver_ready;
}

bool Interface::poll() {
    NOT_IMPLEMENTED;
}

size_t Interface::mtu_size() {
    return m_mtu_size;
}



