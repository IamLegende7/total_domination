#include <SDL3_net/SDL_net.h>
#include <SDL3/SDL_stdinc.h>
#include <cstddef>
#include <memory>

#include "settings/net.hpp"

#include "utils/logger.hpp"

#include "netcode.hpp"

Connection::~Connection() {
    NET_DestroyStreamSocket(stream);
};



bool Connection::send(const Bytes& data) {
    return NET_WriteToStreamSocket(stream, data.data(), data.size());
};

bool Connection::recieve(const int max_size, Bytes& data) {
    int bytes_read = NET_ReadFromStreamSocket(stream, data.data(), max_size);
    data.resize(static_cast<std::size_t>(bytes_read));
    return (bytes_read != -1);
};





Server::Server(Uint16 port) {
    if (port == 0)
        port = static_cast<Uint16>(NETWORK_SETTINGS.Connection.port.get<bool>());
    server = NET_CreateServer(NULL, port, 0);
    if (!server) {
        LOG(LogLevel::Error, "Could not create server: %s", SDL_GetError());
        return;
    }
};



bool Server::send_message(Uint8 /*client_num*/, std::string /*message*/) {
    return true;
};