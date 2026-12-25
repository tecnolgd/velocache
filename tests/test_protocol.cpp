// tests/test_protocol.cpp

#include <gtest/gtest.h>
#include "../include/protocol.hpp"

TEST(ProtocolParserTest, ValidCommandsAndCaseInsensitivity) {
    auto c1 = parseCommand("put user1 alice");
    EXPECT_EQ(c1.type, CommandType::PUT);
    EXPECT_EQ(c1.key, "user1");
    EXPECT_EQ(c1.value, "alice");
    EXPECT_EQ(c1.default_ttl, 0);

    auto c2 = parseCommand("PUT user2 bob 120\r\n");
    EXPECT_EQ(c2.type, CommandType::PUT);
    EXPECT_EQ(c2.key, "user2");
    EXPECT_EQ(c2.value, "bob");
    EXPECT_EQ(c2.default_ttl, 120);

    auto c3 = parseCommand("get user1");
    EXPECT_EQ(c3.type, CommandType::GET);
    EXPECT_EQ(c3.key, "user1");
}

TEST(ProtocolParserTest, RejectsMalformedCommands) {
    EXPECT_EQ(parseCommand("").type, CommandType::INVALID);
    EXPECT_EQ(parseCommand("GET").type, CommandType::INVALID);
    EXPECT_EQ(parseCommand("GET k1 extra").type, CommandType::INVALID);
    EXPECT_EQ(parseCommand("PUT only_key").type, CommandType::INVALID);
    EXPECT_EQ(parseCommand("PUT k v not_a_number").type, CommandType::INVALID);
    EXPECT_EQ(parseCommand("UNKNOWN foo").type, CommandType::INVALID);
}

TEST(ProtocolFramingTest, HandlesPartialAndCoalescedChunks) {
    std::string buf;

    // Chunk 1: half a command arrives
    buf += "PUT key1 ";
    EXPECT_FALSE(extractFrame(buf).has_value());

    // Chunk 2: rest of first command + a complete second command + start of third
    buf += "val1\r\nGET key1\nQUIT";

    auto f1 = extractFrame(buf);
    ASSERT_TRUE(f1.has_value());
    EXPECT_EQ(*f1, "PUT key1 val1");

    auto f2 = extractFrame(buf);
    ASSERT_TRUE(f2.has_value());
    EXPECT_EQ(*f2, "GET key1");

    // Third command hasn't received '\n' yet
    EXPECT_FALSE(extractFrame(buf).has_value());
    EXPECT_EQ(buf, "QUIT");
}

