#ifndef NETCODE_HPP
#define NETCODE_HPP

#include <SDL3_net/SDL_net.h>
#include <SDL3/SDL_stdinc.h>
#include <cstddef>
#include <memory>
#include <vector>
#include <string>

typedef std::vector<std::byte> Bytes;

struct Connection {
    private:
        NET_StreamSocket* stream;
    public:
        Connection(NET_StreamSocket* stream): stream(stream) {};
        ~Connection();

        bool send(const Bytes& data);
        bool recieve(const int max_size, Bytes& data);
};

struct ClientConnection : public Connection {
    private:
    public:
        Uint8 client_num;
        Uint8 player_num;
        std::string player_name;
        bool authenticated;

        ClientConnection(NET_StreamSocket* stream, const Uint8& client_num): Connection(stream), client_num(client_num) {};
};

class Server {
    private:
        NET_Server* server;
        std::vector<std::unique_ptr<ClientConnection>> clients;
    public:
        Server(Uint16 port=0);
        ~Server() = default;

        bool send_message(Uint8 client_num, std::string message);
        bool get_client();
        bool authenticate_client(Uint8 client_num);
        bool process_requests();
};

#endif