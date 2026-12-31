// src/protocol.cpp

#include "../include/protocol.hpp"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace {
	std::string toUpper(std::string_view sv){
		std::string out(sv);
		std::transform(out.begin(), out.end(), out.begin(),
		 [](unsigned char c){return static_cast<char>(std::toupper(c)); });
		return out;
	}
} //namespace

std::optional<std::string> extractFrame(std::string& read_buffer) {
	size_t pos = read_buffer.find('\n'); // frames are seperated by '\n' e.g., GET key\nPUT key value
    	if (pos == std::string::npos) {
        	return std::nullopt; // Incomplete frame; wait for more bytes
    	}

    	std::string frame = read_buffer.substr(0, pos); // return only the one message part in case of multiple messages
    	read_buffer.erase(0, pos + 1); // Remove extracted frame + '\n'

    	// Strip trailing '\r' if client sent CRLF (\r\n)
    	if (!frame.empty() && frame.back() == '\r') {
        	frame.pop_back();
    	}
    	return frame;
}

Command parseCommand(std::string_view raw_line) {
    // Strip trailing \r or \n if passed directly without extractFrame
    while (!raw_line.empty() && (raw_line.back() == '\n' || raw_line.back() == '\r')) {
        raw_line.remove_suffix(1);
    } // not needed in prod. since extractFrame() would clear up the frames anyway; just kept for the test suite

    std::istringstream ss{std::string(raw_line)}; //istringstream works for std::string now string_view so convert
    std::string op_raw;
    if (!(ss >> op_raw)) {
        return {CommandType::INVALID, "", "", 0, "Empty command"};
    }

    // std::move gives the responsibility of the value to the caller type whatever is returned; here it is 'Command' so there won't be any value in the local variable(which gets cleaned anyways when the function exits)
    std::string op = toUpper(op_raw);

    if (op == "GET") {
        std::string key, extra;
        if (!(ss >> key) || (ss >> extra)) {
            return {CommandType::INVALID, "", "", 0, "GET requires exactly 1 argument: GET <key>"};
        }
        return {CommandType::GET, std::move(key), "", 0, ""};
    }

    if (op == "PUT" || op == "PUT") {
        std::string key, value, extra;
        int64_t ttl = 0;
        if (!(ss >> key >> value)) {
            return {CommandType::INVALID, "", "", 0, "PUT requires at least 2 arguments: PUT <key> <value> [ttl]"};
        }
        if (ss >> ttl) {
            if (ttl < 0 || (ss >> extra)) {
                return {CommandType::INVALID, "", "", 0, "Invalid TTL or extra arguments"};
            }
        } else if (!ss.eof()) {
            // Failed to parse ttl because non-numeric trailing token was present
            return {CommandType::INVALID, "", "", 0, "TTL must be a positive integer"};
        }
        return {CommandType::PUT, std::move(key), std::move(value), ttl, ""};
    }

    if (op == "CLEAR" || op == "SAVE" || op == "DUMP" || op == "QUIT") {
        std::string extra;
        if (ss >> extra) {
            return {CommandType::INVALID, "", "", 0, op + " takes no arguments"};
        }
	// just a short way to write cause save, vlear and quit use the same notification message format anyways
        CommandType type = (op == "CLEAR") ? CommandType::CLEAR
                         : (op == "SAVE")  ? CommandType::SAVE
                         : (op == "DUMP")  ? CommandType::DUMP
                                           : CommandType::QUIT;
        return {type, "", "", 0, ""};
    }

    return {CommandType::INVALID, "", "", 0, "Unknown command: " + op};
}

std::string formatOk() { 
	return "OK\n"; 
}
std::string formatValue(std::string_view val) {
	return "VALUE " + std::string(val) + "\n"; 
}
std::string formatNotFound() { 
	return "NOT_FOUND\n"; 
}
std::string formatError(std::string_view reason) {
	return "ERROR " + std::string(reason) + "\n"; 
} 
