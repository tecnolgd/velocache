// apps/cli.cpp 

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>

#include "../include/protocol.hpp"
#include "../include/utils.hpp"
#include "../include/common.hpp"

constexpr const char* kSocketPath = "/tmp/velocache.sock";

int connectToServer(const char* socket_path) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    struct sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    if (connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("connect (is v_server running?)");
        close(fd);
        return -1;
    }
    return fd;
}

std::string sendAndReceive(int sock_fd, const std::string& command_line) {
    if (send(sock_fd, command_line.data(), command_line.size(), 0) < 0) {
        return "ERROR: Failed to send command";
    }

    std::string read_buffer;
    char chunk[4096];
    while (true) {
        ssize_t n = recv(sock_fd, chunk, sizeof(chunk), 0);
        if (n <= 0) {
            return "ERROR: Server disconnected";
        }
        read_buffer.append(chunk, static_cast<size_t>(n));
        if (auto frame = extractFrame(read_buffer)) {
            return *frame;
        }
    }
}

int main(){
	int sock_fd = connectToServer(kSocketPath);
	if(sock_fd < 0){
		return -1;
	}

	std::cout<<"Connected to velocache at " << kSocketPath << "\n";

	int choice = 0, number;
    std::string key, value;
    std::string dataNeeded;

	do {    
        std::cout << "\n--- velocache CLI ---\n";
        std::cout<<"\nOperations supported\n1. Data storage\n2. Data retrieval\n3. Cache display\n4. Save Cache\n5. Clear Cache\n6. Exit\n";
        
        choice = getValidatedChoice();  //get validated choice from 'utils/input_validation.cpp'
        
        switch(choice){
            case 1:
                
                std::cout << "Enter number of users: ";
                number = getValidatedNumberInput(1000);
                
                for(int i=0; i<number; i++){
                    std::cout<<"\n--- User "<<i+1<<" ---\n";
                    key = getValidatedKeyInput();
                    
                    //runs always, returns true if overwrite is needed or even if there is no overwrite issue; returns false if overwrite should be avoided and just continue ot the next input
                    //prompts and messages are displayed by the function itself
                    bool exists = (sendAndReceive(sock_fd, "GET " + key + "\n") != "NOT_FOUND");
                    if (!confirmOverwrite(key, exists)) {
                        continue; // User typed 'n' -> skip this user!
                    }

                    value = getValidatedValueInput();
                    std::cout << "Server: " << sendAndReceive(sock_fd, "PUT " + key + " " + value + "\n") << "\n";
                }
                break;

            case 2: 
                std::cout<<"\n";
                dataNeeded = getValidatedKeyInput();
                if (!dataNeeded.empty()) { // Here, the key is described as 'dataNeeded'
                    std::cout << "Server: " << sendAndReceive(sock_fd, "GET " + dataNeeded + "\n") << "\n";
                }
                break;

            case 3:{
                std::cout<<"Dump Data (from assets/cache_data.txt)\n";
                std::string reply = sendAndReceive(sock_fd, "DUMP\n");
                
                if (reply.rfind("VALUE ", 0) == 0) {
                    reply.erase(0, 6); // Remove "VALUE " prefix
                }

                size_t pos = 0;
                while ((pos = reply.find("||", pos)) != std::string::npos) {
                    reply.replace(pos, 2, "\n");
                    pos += 1;
                }
                std::cout << "\n" << reply << "\n";
                break;
            }
            case 4:
                std::cout << "Saving cache to disk..." << std::endl;
                std::cout << "Server: " << sendAndReceive(sock_fd, "SAVE\n") << "\n";
                std::cout << "Cache saved successfully." << std::endl;

                break;

            case 5: 
                std::cout << "Clearing cache..." << std::endl;
                std::cout << "Server: " << sendAndReceive(sock_fd, "CLEAR\n") << "\n";
                break;
            
            case 6:
                sendAndReceive(sock_fd, "QUIT\n");
                close(sock_fd);
                std::cout << "Disconnected.\n";
                return 0;

            default:
                std::cout << "Invalid choice! Try again.\n";
        }
    } while (true);

    close(sock_fd);
    return 0;
} 
