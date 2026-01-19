#include <fstream>
#include <net.h>
#include <signal.h>

class PacketSender{
    std::ifstream file;
    size_t offset;
    void WriteFromFile(Socket& socket, SocketEventHandler::Event event){
        char buffer[0x400];
        file.read(buffer, sizeof(buffer));
        int read = file.gcount(), sent;
        socket.Send(buffer, read, sent);
        if (sent < read)
            if(file.seekg(sent - read, std::ios::cur).fail()){
                file.clear();
                file.seekg(0, std::ios::beg);
            }
        offset += sent;
        logger << "Sent " << offset << " bytes!\n";
        if (file.eof()){
            socket.UnregisterHandler(SocketEventHandler::NormalWrite);
            file.close();
            if (finishedCallback)
                finishedCallback(this);
        }
    }
    public:
    std::function<void(PacketSender*)> finishedCallback;
    PacketSender(Socket& socket, const char* fileName) : file(fileName, std::ios::binary | std::ios::in), offset(0) {
        if (file.is_open())
            socket.RegisterHandler(SocketEventHandler::NormalWrite, [this] (Socket& socket, SocketEventHandler::Event event) { this->WriteFromFile(socket, event); });
        else
        {
            logger << "Failed to open the file\n";
            if (finishedCallback)
                finishedCallback(this);
        }
    }
};

// void ReadInComingMessage(Socket& caller, SocketEvent event){
//     std::string message;
//     message.resize(0x400);
//     int bytes = 0;
//     caller.Recv(message.data(), message.size(), bytes);
//     message.resize(bytes);
//     std::cout << "Socket[" << std::hex << caller.GetHandle() << std::dec << "] sent " << bytes << " bytes: " << message << '\n';
// }

// void ConfirmSocketOpen(Socket& socket, SocketEvent event){
//     std::cout << "Connection accepted!?\n";
//     socket.UnregisterHandler(Any);
//     socket.RegisterHandler(NormalRead, ReadInComingMessage);
// }

// void CloseAndTryAgain(Socket& caller, SocketEvent event){
//     caller.UnregisterHandler(Any);
//     caller.Close();
//     if (!caller.Create(4)) {
//         logger << "Can't create socket\n" << FormatError(NET_GET_ERROR);
//         return;
//     }
//     auto address = IPv4Address(LoopBack, 5532);
//     if (!caller.Connect(address)) {
//         logger << "Failed to establish a connection\n" << FormatError(NET_GET_ERROR);
//         return;
//     }
//     caller.RegisterHandler(NormalWrite, ConfirmSocketOpen);
//     caller.RegisterHandler(SocketError, CloseAndTryAgain);
//     caller.RegisterHandler(Disconnected, CloseAndTryAgain);
// }


std::condition_variable cvWakeUp;
volatile sig_atomic_t signalStatus  = 0;

void HandleInterupt(int sig){
    signalStatus = sig;
    std::cout << "Ctrl + C detected\n";
    cvWakeUp.notify_all();
}

void CloseAndExit(Socket& caller, SocketEventHandler::Event event) {
    logger << "An error has occurred.\n";
    caller.Close();
    signalStatus = -1;
    cvWakeUp.notify_all();
}

int main() {
    signal(SIGINT, HandleInterupt);
    std::mutex trapMutex;
    logger.out(std::cerr);
    Networking net;
    Socket cSocket;
    if (!cSocket.Create(4)) {
        logger << "Can't create socket\n" << FormatError(NET_GET_ERROR);
        return EXIT_FAILURE;
    }
    auto address = IPv4Address(Router, 8888);
    if (!cSocket.Connect(address)) {
        logger << "Failed to establish a connection\n" << FormatError(NET_GET_ERROR);
        return EXIT_FAILURE;
    }
    std::cout << "Connect successfully. Attempting to send file\n";
    cSocket.SetBlocking(false);
    PacketSender* newSender = new PacketSender(cSocket, "file");
    newSender->finishedCallback = [&cSocket](PacketSender* self){ cSocket.Close(); delete self; cvWakeUp.notify_all(); };
    cSocket.RegisterHandler(SocketEventHandler::SocketError, CloseAndExit);
    cSocket.RegisterHandler(SocketEventHandler::Disconnected, CloseAndExit);
    std::unique_lock<std::mutex> lk(trapMutex);
    cvWakeUp.wait(lk, []{
        return signalStatus != 0;
        });
    std::cout << "Closing the connection!\n";
}