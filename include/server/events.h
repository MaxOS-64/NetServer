//
// Created by Max Tyson on 09/12/2026.
//

#ifndef NETSERVER_SERVER_EVENTS_H
#define NETSERVER_SERVER_EVENTS_H

#include <libdriver/server/drivermanager_client.h>
#include <libdriver/generic/ethernet.h>

#include <network/manager.h>
#include <interface/ethernet.h>


namespace NetServer::server {

    class NSDriverManagerEventHanlder : public EventHandler_drivermanager {

        private:
            network::NetworkManager* m_network;

        public:

            NSDriverManagerEventHanlder(network::NetworkManager* network);
            ~NSDriverManagerEventHanlder();

            void on_driver_ready(mstring id) override;
    };


}

#endif //NETSERVER_SERVER_EVENTS_H
