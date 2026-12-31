//header file for implementing text-based wire protocol

#ifndef PROTOCOL
#define PROTOCOL

#include <cstdint>
#include <string>
#include <optional>

enum class CommandType {
	PUT,
	GET,
	SAVE,
	DUMP,
	CLEAR,
	QUIT,
	INVALID
};

struct Command {
	CommandType type = CommandType::INVALID;
	std::string key;
	std::string value;
	int64_t default_ttl = 100; // default ttl used in include/cache.hpp
	std::string error_msg; // populated when type == INVALID
};

Command parseCommand(std::string_view raw_line);
std::optional<std::string> extractFrame(std::string& read_buffer);
std::string formatOk();
std::string formatValue(std::string_view val);
std::string formatNotFound();
std::string formatError(std::string_view reason);

#endif


