//header file for src/cache.cpp

//g++ src/cache.cpp  src/storage.cpp apps/server.cpp -o build/v_server -I./include (command to build the executable)
//./build/main.out

#ifndef CACHE
#define CACHE

#include <iostream>
#include <string>
#include <unordered_map>
#include <fstream>
#include <chrono>
#include <cstdint>
#include <mutex>

class Cache{

    private:

    struct Node {
        std::string key;
        std::string value;
        int64_t expires_at;
        Node* prev;
        Node* next;
    };
    std::unordered_map<std::string, Node*> cacheMap;

    std::size_t max_size = 0; //junk value will never be present in max_size
    int64_t default_ttl_sec = 100;

    Node* head = nullptr; 
    Node* tail = nullptr;
    
    int64_t set_expiry();

    mutable std::mutex _mtx; //'mutable' lets const methods to lock it
    public:

    //constructor modern way
    //helps in assigning the max_size the moment object is created
    
    Cache(std::size_t maxCapacity) : max_size(maxCapacity){}

    //destructor
    ~Cache(){
        Node* current = head;
        while (current) {
            Node* next_node = current->next;
            delete current;
            current = next_node;
        }
        cacheMap.clear();
    }

    std::string getValue(const std::string& key);
    void putValue(const std::string& key, const std::string& value, int64_t expires_at = 0); //default value would be zero so the expiry time gets freshly calculated
    void attachToHead(Node* &n);
    void disconnect(Node* n);

    void store_cache_data(); //store cache data (persistent data)
    void load_from_file();
    void clear_cache(); //to clear the entire cache
    bool contains(const std::string& key) const;
   
    bool is_expired(int64_t expires_at); 

};
#endif
