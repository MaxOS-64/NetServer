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
#include <server/events.h>
#include <server/resources.h>


using namespace MaxOS::KPI;
using namespace MaxOS::KPI::ipc;
using namespace MaxOS::KPI::processes;
using namespace NetServer;
using namespace NetServer::protocol;
using namespace NetServer::protocol::link;
using namespace NetServer::protocol::network;
using namespace NetServer::protocol::transport;
using namespace NetServer::interface;
using namespace NetServer::network;
using namespace NetServer::server;
using namespace LibNet;
using namespace LibNet::address;

// TODO:
// - IPv4: frag, recv chck, rcv ver len valid, ttl, broad/multi cast
// - ICMP: more messages
// - DHCP
// - DNS
// - UDP: check val, len validation
// - TCP: retransmission, ooo bufferin, dupes, sliding recv, cogest control, window mgmg, mss nego, multi connection, accpt queue
// - ARP: cache expirey/refresh
//

static void test(NetworkManager& network) {

    static int stage = 0;
    static TCPSocket* tcp = nullptr;

    NetworkStack* stack = network.default_stack();
    if (stack == nullptr || stage >= 4)
        return;

    switch (stage) {
        case 0: {

            mac_t mac = stack->arp()->resolve(ipv4_address_t(10, 0, 2, 2));
            klog("TEST: 10.0.2.2 is at mac %s, shoiuld be 52:55:0a:00:02:02\n", mac.to_string().c_str());

            stage = mac.raw_address() != 0 ? 1 : -1;
            break;
        }
        case 1:
            tcp = stack->tcp()->connect(ipv4_address_t(10, 0, 2, 2), port_t(8000));
            klog("TEST: connecting\n");

            stage = tcp ? 2 : -1;
            break;
        case 2: {

            static const char request[] = "GET / HTTP/1.0\r\n\r\n";
            if (tcp->send(request, sizeof(request) - 1) >= 0) {
                klog("TEST: request sent\n");
                stage = 3;
            }
            break;
        }
        case 3: {
            char buffer[128];
            int received = tcp->recv(buffer, sizeof(buffer) - 1);
            if (received > 0) {
                buffer[received] = 0;
                klog("TEST: received %d bytes: %s\n", received, buffer);
                stage = 4;
            } else if (received < 0) {
                klog("TEST: connection closed\n");
                stage = -1;
            }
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