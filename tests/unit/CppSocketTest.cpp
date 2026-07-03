#include "cppSocket.hpp"
#include <chrono>
#include <gtest/gtest.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

TEST(CppSocketTCPv4Test, AutoSelectPortAndRoundTrip)
{
    TCPv4Connection server("", "", true);
    ASSERT_TRUE(server.bind());
    std::string assignedPort = server.GetPort();
    ASSERT_FALSE(assignedPort.empty());
    ASSERT_GT(std::stoi(assignedPort), 0);

    std::string serverReceived;
    std::thread serverThread([&]() {
        int clientFd = server.connect();
        ASSERT_GE(clientFd, 0);
        serverReceived = server.receiveFrom(clientFd);
        EXPECT_TRUE(server.sendto("pong-v4", clientFd));
        ::close(clientFd);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    TCPv4Connection client("127.0.0.1", assignedPort, true);
    ASSERT_EQ(client.connect(), 1);
    EXPECT_TRUE(client.send("ping-v4"));
    std::string clientReceived = client.receive();

    serverThread.join();

    EXPECT_EQ(serverReceived, "ping-v4");
    EXPECT_EQ(clientReceived, "pong-v4");
    EXPECT_THROW(client.receive(), std::runtime_error);
}

TEST(CppSocketTCPv4Test, ExplicitPortBindAndOptions)
{
    TCPv4Connection server("127.0.0.1", "54321", true);
    ASSERT_TRUE(server.bind());
    EXPECT_EQ(server.GetPort(), "54321");

    int originalSock = server.getSocket();
    EXPECT_GE(originalSock, 0);
    server.setSocket(originalSock);
    EXPECT_EQ(server.getSocket(), originalSock);
    EXPECT_THROW(server.changeOptions(), std::runtime_error);
}

TEST(CppSocketTCPv4Test, ErrorPaths)
{
    EXPECT_THROW(TCPv4Connection("invalid.host.local.invalid", "80", true), std::runtime_error);

    TCPv4Connection client("127.0.0.1", "59991", true);
    EXPECT_THROW(client.connect(), std::runtime_error);
    EXPECT_THROW(client.send("hello"), std::runtime_error);
    EXPECT_THROW(client.sendto("hello", -1), std::runtime_error);
    EXPECT_THROW(client.receive(), std::runtime_error);
    EXPECT_THROW(client.receiveFrom(-1), std::runtime_error);
}

TEST(CppSocketTCPv4Test, ReceiveFromPeerClosed)
{
    TCPv4Connection server("", "", true);
    ASSERT_TRUE(server.bind());
    std::string port = server.GetPort();

    bool threwOnClosed = false;
    std::thread serverThread([&]() {
        int clientFd = server.connect();
        try
        {
            server.receiveFrom(clientFd);
        }
        catch (const std::runtime_error&)
        {
            threwOnClosed = true;
        }
        ::close(clientFd);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    {
        TCPv4Connection client("127.0.0.1", port, true);
        ASSERT_EQ(client.connect(), 1);
    }
    serverThread.join();
    EXPECT_TRUE(threwOnClosed);
}

TEST(CppSocketTCPv6Test, AutoSelectPortAndRoundTrip)
{
    TCPv6Connection server("", "", true);
    ASSERT_TRUE(server.bind());
    std::string assignedPort = server.GetPort();
    ASSERT_FALSE(assignedPort.empty());
    ASSERT_GT(std::stoi(assignedPort), 0);

    std::string serverReceived;
    std::thread serverThread([&]() {
        int clientFd = server.connect();
        ASSERT_GE(clientFd, 0);
        serverReceived = server.receiveFrom(clientFd);
        EXPECT_TRUE(server.sendto("pong-v6", clientFd));
        ::close(clientFd);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    TCPv6Connection client("::1", assignedPort, true);
    ASSERT_EQ(client.connect(), 1);
    EXPECT_TRUE(client.send("ping-v6"));
    std::string clientReceived = client.receive();

    serverThread.join();

    EXPECT_EQ(serverReceived, "ping-v6");
    EXPECT_EQ(clientReceived, "pong-v6");
    EXPECT_THROW(client.receive(), std::runtime_error);
}

TEST(CppSocketTCPv6Test, ExplicitPortBindAndErrors)
{
    TCPv6Connection server("::1", "54322", true);
    ASSERT_TRUE(server.bind());

    int origSock = server.getSocket();
    EXPECT_GE(origSock, 0);
    server.setSocket(origSock);
    EXPECT_EQ(server.getSocket(), origSock);
    EXPECT_THROW(server.changeOptions(), std::runtime_error);

    EXPECT_THROW(TCPv6Connection("invalid.host.local.invalid", "80", true), std::runtime_error);

    TCPv6Connection client("::1", "59992", true);
    EXPECT_THROW(client.connect(), std::runtime_error);
    EXPECT_THROW(client.send("hello"), std::runtime_error);
    EXPECT_THROW(client.sendto("hello", -1), std::runtime_error);
    EXPECT_THROW(client.receive(), std::runtime_error);
    EXPECT_THROW(client.receiveFrom(-1), std::runtime_error);
}

TEST(CppSocketTCPv6Test, ReceiveFromPeerClosed)
{
    TCPv6Connection server("", "", true);
    ASSERT_TRUE(server.bind());
    std::string port = server.GetPort();

    bool threwOnClosed = false;
    std::thread serverThread([&]() {
        int clientFd = server.connect();
        try
        {
            server.receiveFrom(clientFd);
        }
        catch (const std::runtime_error&)
        {
            threwOnClosed = true;
        }
        ::close(clientFd);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    {
        TCPv6Connection client("::1", port, true);
        ASSERT_EQ(client.connect(), 1);
    }
    serverThread.join();
    EXPECT_TRUE(threwOnClosed);
}

TEST(CppSocketUDPTest, IPv4AutoPortSendReceiveAndMethods)
{
    UDPConnection receiver("", "", true, false);
    ASSERT_TRUE(receiver.bind());
    std::string assignedPort = receiver.GetPort();
    ASSERT_FALSE(assignedPort.empty());
    ASSERT_GT(std::stoi(assignedPort), 0);

    UDPConnection sender("127.0.0.1", assignedPort, true, false);
    ASSERT_EQ(sender.connect(), 1);
    EXPECT_TRUE(sender.send("udp-v4-msg"));

    std::string received = receiver.receive();
    EXPECT_EQ(received, "udp-v4-msg");

    EXPECT_TRUE(sender.sendto("udp-v4-msg2", sender.getSocket()));
    EXPECT_EQ(receiver.receiveFrom(receiver.getSocket()), "udp-v4-msg2");

    int sock = sender.getSocket();
    sender.setSocket(sock);
    EXPECT_EQ(sender.getSocket(), sock);
    EXPECT_THROW(sender.changeOptions(), std::runtime_error);
}

TEST(CppSocketUDPTest, IPv4ExplicitPortAndNonBlocking)
{
    UDPConnection receiver("127.0.0.1", "54323", false, false);
    ASSERT_TRUE(receiver.bind());
    EXPECT_THROW(receiver.receive(), std::runtime_error);

    UDPConnection unconnected("", "", true, false);
    EXPECT_FALSE(unconnected.send("should-fail"));
}

TEST(CppSocketUDPTest, IPv6AutoPortAndExplicitBind)
{
    UDPConnection receiver("", "", true, true);
    ASSERT_TRUE(receiver.bind());
    std::string assignedPort = receiver.GetPort();
    ASSERT_FALSE(assignedPort.empty());

    UDPConnection sender("::1", assignedPort, true, true);
    ASSERT_EQ(sender.connect(), 1);
    EXPECT_TRUE(sender.send("udp-v6-msg"));
    EXPECT_EQ(receiver.receive(), "udp-v6-msg");

    UDPConnection receiver2("::1", "54324", true, true);
    ASSERT_TRUE(receiver2.bind());
    EXPECT_THROW(UDPConnection("invalid.host.local.invalid", "80", true, false), std::runtime_error);
}

TEST(CppSocketFactoryTest, CreateConnectionProtocols)
{
    auto tcp4 = createConnection("127.0.0.1", "54330", true, TCP);
    ASSERT_NE(tcp4, nullptr);
    EXPECT_GE(tcp4->getSocket(), 0);

    auto tcp6 = createConnection("::1", "54331", true, TCP);
    ASSERT_NE(tcp6, nullptr);
    EXPECT_GE(tcp6->getSocket(), 0);

    auto udp4 = createConnection("127.0.0.1", "54332", true, UDP);
    ASSERT_NE(udp4, nullptr);
    EXPECT_GE(udp4->getSocket(), 0);

    auto udp6 = createConnection("::1", "54333", true, UDP);
    ASSERT_NE(udp6, nullptr);
    EXPECT_GE(udp6->getSocket(), 0);

    EXPECT_THROW(createConnection("127.0.0.1", "54334", true, 999), std::invalid_argument);
}
