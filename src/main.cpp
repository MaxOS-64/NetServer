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

extern "C" void _start(int argc, char* argv[]){

    klog("Setting up NetServer\n");

    EthernetInterface en0 = EthernetInterface("id");

    // Setup the network
    NetworkManager network;

    // Setup the servers
    SocketResourceServer sockets(&network);
    uint64_t handle = register_netserver();
    NSDriverManagerEventHanlder ns_driver_manager_event_handler(&network);

    while(true) {

        // Try to handle any rpc call
        bool did_main_server = rpc_server_process_next(handle, false);
        bool did_event_server = ns_driver_manager_event_handler.process_next();

        // Handle resource calls
        bool did_resource = sockets.process_next();

        // Try register for events (need driver manager to start)
        ns_driver_manager_event_handler.try_setup_self();

        // Check if there is anything to do
        bool did_work = did_main_server || did_event_server || did_resource;
        if (!did_work)
            yield();
    }
}