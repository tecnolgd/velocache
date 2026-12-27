//cache data storage and loading mechanisms via file handling
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include "../include/cache.hpp"
#include "../include/common.hpp"
#include "../include/utils.hpp"

//to save data present in the DLL
void Cache::store_cache_data() {
    std::lock_guard<std::mutex> lock(_mtx);

    std::fstream cacheFile("assets/cache_data.txt", std::ios::out);
    if (!cacheFile.is_open()) {
        std::cout << "File unable to open";
        return;
    }

    Node* current = tail;
    while (current) {
        cacheFile << current->key << "\t" << current->value << "\t" << current->expires_at << std::endl;
        current = current->prev;
    }
    std::cout << std::endl;
}

//to print DLL data from the file
void printData(){
    //std::lock_guard<std::mutex> lock(_mtx); commented out for now as _mtx shows as not defined

    std::fstream cacheFile;
    std::string currentLine;
    std::string previousLine = "";
    bool isFirst = true;
   
    cacheFile.open("assets/cache_data.txt", std::ios::in);

    std::cout << "Key | Value | Expires At(sec)"<<std::endl;

    while (std::getline(cacheFile, currentLine)) {
        if (currentLine.empty()){ //loop till the n-1 (EOF-1) line
            continue;
        }
        // Print the previous line first (since it wasn't the last line). Executes [total_lines - 1] times
        if (!isFirst) {
            std::cout << previousLine << std::endl;
        }

        previousLine = currentLine;
        isFirst = false;
    }

    // The loop ended, meaning 'previousLine' holds the absolute LAST line in the file
    if (!isFirst && !previousLine.empty()) {
        std::cout << previousLine << "  [ Recent ]" << std::endl;
    }
    else{
        std::cout<<"Oops! Data cant't be displayed at the moment.\n";
    }
}

//load cache data from the last session
void Cache::load_from_file() {
    std::ifstream load_file("assets/cache_data.txt");
    if (!load_file) {
        std::cerr << "Error: Could not open file." << std::endl;
        return;
    }

    if (validate_file(load_file, *this)) {
        std::cout << "LOG: Cache loaded from the file" << std::endl;
    } else {
        std::cerr << "Error: Loading failed." << std::endl;
        clear_cache();
    }
    load_file.close();
}

//clear cache
void Cache::clear_cache() {
    std::lock_guard<std::mutex> lock(_mtx);

    Node* current = head;
    while (current != nullptr) {
        Node* next_node = current->next;
        delete current;
        current = next_node;
    }

    head = nullptr;
    tail = nullptr;
    cacheMap.clear();

    std::ofstream clear_file("assets/cache_data.txt", std::ios::out | std::ios::trunc);
    clear_file.close();

    std::cout << "Cache cleared successfully." << std::endl;
}
//function to load valid data from the files
int validate_file(std::ifstream &fileObj, Cache &cache) {
    std::string line;
    int success_line_count = 0;

    while(std::getline(fileObj, line)){      
        if(line.empty()){
            continue;
        }
        
        std::stringstream ss(line);
        std::string key, value;
        int64_t expires_at;

        // '\t' acts ad the delimiter: key\tvalue\texpires_at
        if(std::getline(ss, key, '\t')){
            // check for empty values as well since even a single string(key) would result in a success which is wrong
            std::getline(ss, value, '\t');
            ss >> expires_at;
            if(! cache.is_expired(expires_at)){
                cache.putValue(key, value, expires_at);
                success_line_count ++;
            }
        }
    }

    if(success_line_count > 0){
        return 1;
    }
    return 0;
}
