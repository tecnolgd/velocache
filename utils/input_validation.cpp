//utility function for validating choices and key-value input entered by the user


#include "../include/cache.hpp"
#include "../include/utils.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>


int getValidatedChoice() {
    std::string input;
    int choice;
    
    std::cout << "Select an option (1-6): ";
    while (std::getline(std::cin, input)) {
        try {
            choice = std::stoi(input);

            if (choice >= 1 && choice <= 6 && input.length() == 1) {
                return choice;
            }
            
        } catch (...){}
        std::cout << "Invalid choice. Try again: ";
    }
    return 1;
}

std::string getValidatedKeyInput() {
    std::string key;

    while (true) {
        std::cout << "Enter key: ";
        if (!std::getline(std::cin, key) || key.empty()) {
            std::cerr << "Error: Key cannot be empty. Try again.\n";
            continue;
        }
        
        if(key.find(' ') != std::string::npos){
            std::cerr << "Error: Key must be a single string.\n";
            continue;
        }

        if (key.length() > 256) { // Arbitrary limit for a cache key
            std::cout << "Error: Key too long (max 256 chars).\n";
            continue;
        }
        return key;
    }
}

std::string getValidatedValueInput() {
    std::string value;

    while (true) {
        std::cout << "Enter value: ";
        if (!(std::getline(std::cin, value))) {
            std::cin.clear(); // Reset stream state
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Error reading input. Please try again.\n";
            continue;
        }
        
        return value;
    }
}

int getValidatedNumberInput(int maxLimit) {
  
    std::string input;
    int choice;
    
    while (std::getline(std::cin, input)) {
        try {
            choice = std::stoi(input);

            if (choice >= 1 && choice <= maxLimit && input.length() == 1) {
                return choice;
            }
            
        } catch (...){}
        std::cout<<"Invalid user count! Try Again: ";
    }
    return 0;
}

bool confirmOverwrite(const std::string& key, const Cache &cache) {
    std::string input;
    
    if (cache.contains(key)) {
        while (true) {
            std::cout << "Warning: key '" << key << "' already exists. Overwrite? (y/n): ";

            if (!std::getline(std::cin, input)) {
                std::cin.clear();
                continue;
            }
            if (input.empty()) {
                continue;
            }
            char choice = std::tolower(input[0]);
            if (choice == 'y') {
                std::cout << "Overwriting existing value for key: " << key << "\n";
                return true;
            }
            if (choice == 'n') {
                std::cout << "Skipped duplicate key: " << key << "\n";
                return false;
            }
            std::cout << "Please enter 'y' or 'n'.\n";
        }
    }
    return true;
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
            std::cout << expires_at << std::endl; //debug statement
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
