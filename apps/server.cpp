//server.cpp --> the cache application

#include "../include/cache.hpp"
#include "../include/common.hpp"
#include "../include/protocol.hpp"
#include "../include/utils.hpp"
#include <cctype>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <sys/socket.h>
#include <sys/un.h>
#include <atomic>

constexpr const char* kSocketPath = "/tmp/velocache.sock";
std::atomic<bool> g_running{true};

void handleSignal(int) {
    g_running = false;
}

void setupSignals() {
    std::signal(SIGPIPE, SIG_IGN); // Prevent crash if client disconnects mid-send

    struct sigaction sa{};
    sa.sa_handler = handleSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; // No SA_RESTART so accept()/recv() unblock on signal

    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
}

std::string executeCommand(Cache& cache, const Command& cmd, bool& client_quit) {
    switch (cmd.type) {  // cmd.type : GET, PUT, CLEAR, SAVE, QUIT, INVALID
        case CommandType::PUT:
            cache.putValue(cmd.key, cmd.value, cmd.default_ttl);
            return formatOk();

        case CommandType::GET: {
            std::string res = cache.getValue(cmd.key);
            if (res == "Value NOT found!\n" || res == "Value NOT found (TTL expired)!") {
                return formatNotFound();
            }
            return formatValue(res);
        }

        case CommandType::CLEAR:
            cache.clear_cache();
            return formatOk();

        case CommandType::SAVE:
            cache.store_cache_data();
            return formatOk();

        case CommandType::DUMP:
            return formatValue(getDumpData());

        case CommandType::QUIT:
            client_quit = true;
            return formatOk();

        case CommandType::INVALID:
        default:
            return formatError(cmd.error_msg);
    }
}

void handleClient(int client_fd, Cache& cache) {
    std::string read_buffer;
    char chunk[4096];
    bool client_quit = false;

    while (g_running && !client_quit) {
        ssize_t bytes_read = recv(client_fd, chunk, sizeof(chunk), 0);
        if (bytes_read <= 0) {
            break; // 0 = client closed connection cleanly; <0 = error or EINTR on shutdown
        }

        read_buffer.append(chunk, static_cast<size_t>(bytes_read));

        while (auto frame = extractFrame(read_buffer)) {
            Command cmd = parseCommand(*frame); 
            std::string reply = executeCommand(cache, cmd, client_quit);
            send(client_fd, reply.data(), reply.size(), 0);

            if (client_quit) {
                break;
            }
        }
    }
}

namespace {

    int parseCacheCapacity(int argc, char* argv[], int defaultCapacity = 3) {
        int capacity = defaultCapacity;
        for (int i = 1; i + 1 < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--capacity" || arg == "-c") {
                try {
                    capacity = std::stoi(argv[++i]);
                } catch (...) {
                    capacity = defaultCapacity;
                }
            }
        }
        return capacity > 0 ? capacity : defaultCapacity;
    }
}



/*int main(int argc, char* argv[]) {
    int number, choice;
    std::string userName, data;
    std::string dataNeeded;

    int capacity = parseCacheCapacity(argc, argv);
    static Cache cache(capacity); // static so g_cache remains valid for the atexit callback
    g_cache = &cache;

    std::cout << "velocache >>>>\n";
    std::cout << "Cache capacity: " << capacity << "" << std::endl;

    cache.load_from_file(); //load cache data once every session

    registerShutdownHandlers(); //save cache data during normal exits and termination signals

    do{
        st::cout<<"\nOperations supported\n1. Data storage\n2. Data retrieval\n3. Cache display\n4. Save Cache\n5. Clear Cache\n6. Exit\n";
        
        choice = getValidatedChoice();  //get validated choice from 'utils/input_validation.cpp'
        
        switch(choice){
            case 1:
                
                std::cout << "Enter number of users: ";
                number = getValidatedNumberInput(1000);
                
                for(int i=0; i<number; i++){
                    std::cout<<"\n--- User "<<i+1<<" ---\n";
                    userName = getValidatedKeyInput();
                    
                    //runs always, returns true if overwrite is needed or even if there is no overwrite issue; returns false if overwrite should be avoided and just continue ot the next input
                    //prompts and messages are displayed by the function itself
                    if (!confirmOverwrite(userName, cache)) {
                        continue;
                    }

                    data = getValidatedValueInput();
                    cache.putValue(userName, data);
                }
                break;

            case 2: 
                std::cout<<"\n";
                dataNeeded = getValidatedKeyInput();
                if (!dataNeeded.empty()) {
                    std::cout << "Getting data: " << cache.getValue(dataNeeded) << std::endl;
                }
                break;

            case 3:
                std::cout<<std::endl;
                printData();
                break;
            
            case 4: 
                std::cout << "Saving cache to disk..." << std::endl;
                cache.store_cache_data();
                std::cout << "Cache saved successfully." << std::endl;
                break;

            case 5: 
                std::cout << "Clearing cache..." << std::endl;
                cache.clear_cache();
                break;

            case 6:
                std::cout << "Server terminated.\n";
                return 0; // normal shutdown triggers destructors and atexit handlers
            
            default: std::cout<<"Invalid choice! Try again.\n";
        }
    }while(true);
        
    return 0;
}*/

int startUnixServer(const char* socket_path) {
    // 1. Create a stream-oriented Unix domain socket (returns a file descriptor)
    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return -1;
    }

    // 2. Delete any leftover .sock file from a previous crash so bind() won't fail
    unlink(socket_path);

    // 3. Fill out the Unix address struct with the file path
    struct sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    // 4. Bind the socket fd to "/tmp/velocache.sock" (creates the .sock file on disk)
    if (bind(server_fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return -1;
    }

    // 5. Mark the socket as passive (ready to accept incoming connections, backlog = 16)
    if (listen(server_fd, 16) < 0) {
        perror("listen");
        close(server_fd);
        unlink(socket_path);
        return -1;
    }

    return server_fd;
}

int main(int argc, char* argv[]) {
    setupSignals();

    // 1. Initialize the Cache instance (e.g., default capacity 3 or from CLI arg)
    int capacity = parseCacheCapacity(argc, argv);
    Cache cache(capacity);
    
    // 2. Load any previously saved entires from disk on startup
    cache.load_from_file();

    // 3. Start the AF_UNIX socket server
    int server_fd = startUnixServer(kSocketPath);
    if (server_fd < 0) {
        return 1;
    }

    std::cout << "velocache listening on " << kSocketPath << " (capacity=" << capacity << ")...\n";

    // 4. Accept & serve clients until SIGINT/SIGTERM flips g_running to false
    while (g_running) {
        int client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd < 0) {
            if (!g_running) break;
            continue;
        }

        handleClient(client_fd, cache); // Passes `cache` by reference into handleClient
        close(client_fd);
    }

    // 5. Clean shutdown: close socket, remove .sock file, and save `cache` to disk
    close(server_fd);
    unlink(kSocketPath);
    cache.store_cache_data();
    std::cout << "velocache shut down successfully.\n";
    return 0;
}
