/**
 * @file main.cpp
 * @brief Entry point for the MaxOS NetServer program
 *
 * @date 31st October 2026
 * @author Max Tyson
 */

#include <cstdint>
#include <libkpi/syscalls.h>
#include <interface/ethernet.h>
#include <libnet/protocol/link/arp.h>
#include <libnet/server/netserver_server.h>
#include <network/manager.h>
#include <protocol/link/arp.h>
#include <protocol/network/icmp.h>
#include <protocol/transport/tcp.h>
#include <protocol/application/dns.h>
#include <server/events.h>
#include <server/resources.h>


using namespace MaxOS;
using namespace MaxOS::KPI;
using namespace MaxOS::KPI::ipc;
using namespace MaxOS::KPI::processes;
using namespace NetServer;
using namespace NetServer::protocol;
using namespace NetServer::protocol::link;
using namespace NetServer::protocol::network;
using namespace NetServer::protocol::transport;
using namespace NetServer::protocol::application;
using namespace NetServer::interface;
using namespace NetServer::network;
using namespace NetServer::server;
using namespace LibNet;
using namespace LibNet::address;

// TODO:
// - DNS - cache
// - TCP: retransmission timers, ooo, recv window, peer recv window
// - ARP: cache expirey/refresh
// - HTTP: server & userspace shit
// - e2000 driver

static void test(NetworkManager& network) {

    static int stage = 0;
    static  int dns_query_id = 0;
    static uint32_t server_address;
    static TCPSocket* tcp = nullptr;

    string test_host = "example.com";

    NetworkStack* stack = network.default_stack();
    if (stack == nullptr || stage >= 6)
        return;

    switch (stage) {
        case 0: {

            dns_query_id = stack->dns()->query(test_host);
            klog("TEST: resolving %s\n", test_host.c_str());
            stage = 1;

            break;
        }

        case 1: {

            auto dns_state = stack->dns()->state(dns_query_id);
            if (dns_state == DNSClientState::QUERYING)
                break;

            server_address = stack->dns()->resolved_address(dns_query_id).raw_address();
            klog("TEST: %s is at ip %s\n", test_host.c_str(), ipv4_address_t(server_address).to_string().c_str());

            stage = 3;
            break;
        }

        case 3:
            tcp = stack->tcp()->connect(ipv4_address_t(server_address), port_t(80));
            klog("TEST: connecting\n");

            stage = tcp ? 4 : -1;
            break;
        case 4: {

            static const char request[] = "GET / HTTP/1.0\r\n\r\n";
            int sent = tcp->send(request, sizeof(request) - 1);
            if (sent > 0) {
                klog("TEST: request sent\n");
                stage = 5;
            }

            break;
        }
        case 5: {
            char buffer[128];
            int received = tcp->recv(buffer, sizeof(buffer) - 1);

            if (received == 0)
                break;

            buffer[received] = 0;
            klog("TEST: received %d bytes: %s\n", received, buffer);

            stage = 6;
            break;
        }
    }
}

extern "C" void _start(int argc, char* argv[]){

    // Setup the network
    klog("Setting up NetServer\n");
    NetworkManager network;

    // Setup the servers
    SocketResourceServer sockets(&network);
    uint64_t handle = register_netserver();
    NSDriverManagerEventHanlder ns_driver_manager_event_handler(&network);

    while(true) {

        test(network);

        // Try to handle any rpc call
        bool did_main_server = rpc_server_process_next(handle, false);
        bool did_event_server = ns_driver_manager_event_handler.process_next();

        // Handle resource calls
        bool did_resource = sockets.process_next();
        bool did_network = network.poll();

        // Try register for events (need driver manager to start)
        ns_driver_manager_event_handler.try_setup();

        // Check if there is anything to do
        bool did_work = did_main_server || did_event_server || did_resource || did_network;
        if (!did_work)
            yield();
    }
}