/*
 * server.hpp
 * Copyright (C) 2024 UNC <emanuel.rodriguez@mi.unc.edu.ar>
 * Apr 2024.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 */

#pragma once
#include "RESTHandler.hpp"
#include "cannyEdgeFilter.hpp"
#include "cppSocket.hpp"
#include "filesystem"
#include "rocksDbWrapper.hpp"
#include "satelliteImageWrapper.hpp"
#include <arpa/inet.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>
#include <zlib.h>

const std::string SAT_IMAGES_DIR = "./sat-images";
const std::string VALID_HOSTNAME = "ubuntu";

using json = nlohmann::json;

/**
 * @brief server class responsible for starting the server and handling connections
 */
class Server
{
  public:
    /**
     * @brief Construct a new Server object
     *
     * @param address: the server address
     * @param port: the server port
     * @param isIPv6: whether the server is IPv6 or not
     * @param restHandler: the RESTHandler object
     * @param rdwrapper: the RocksDbWrapper object
     */
    Server(std::string address, std::string port, bool isIPv6, RESTHandler& restHandler, RocksDbWrapper& rdwrapper);

    /**
     * @brief Destroy the Server object
     *
     */
    ~Server();

    /**
     * @brief Start the server
     *
     */
    void start();

    /**
     * @brief Get the Address object
     *
     * @return std::string
     */
    std::string getAddress()
    {
        return address;
    }

    /**
     * @brief Get the Port object
     *
     * @return std::string
     */
    std::string getPort()
    {
        return port;
    }

    /**
     * @brief Handle the client connection
     *
     * @param connection
     * @param clientSocket
     */
    void handleClient(IConnection* connection, int clientSocket);

    /**
     * @brief Update the supplies
     *
     * @param connection
     * @param clientSocket
     * @return void
     */
    void updateSupplies(IConnection* connection, int clientSocket);

    /**
     * @brief authClient
     * Check if the client is authrorized
     *
     * @param connection
     * @param clientSocket
     * @param supplies object with client's ID
     * @param clientIP
     * @param clientPort
     * @return 1 if the client is not authorized, 0 otherwise
     */
    int authClient(IConnection* connection, int& clientSocket, std::string& supplies, std::string& clientIP,
                   std::string& clientPort);

    /**
     * @brief Parse the supply info
     * Looks for the supply sent by the client and it's value
     *
     * @param json_str client's message
     * @param supply the supplied item to be returned
     * @param value the value of the supplied item to be returned
     */
    void parseSupplyInfo(const std::string& json_str, std::string& supply, int& value);

    /**
     * @brief Update the RocksDB database
     *
     * @param supply: the supply to be updated
     * @param value: the value of the supply to be updated
     * @return void

    */
    void updateDatabase(const std::string& supply, int value);

    /**
     * @brief Send the image options to the client
     *
     * @param connection: TCP connection
     * @param clientSocket
     * @return std::string: the option selected by the client
     */
    std::string sendImageOptions(IConnection* connection, int clientSocket);

    /**
     * @brief Send the image to the client
     *
     * @param connection: TCP connection
     * @param clientSocket
     * @param image: path to the image to be sent
     * @return void
     */
    void sendImage(IConnection* connection, int clientSocket, std::string image);

    /**
     * @brief Get the client's IP and PORT
     *
     * @param clientSocket the file descriptor of the connection
     * @param clientIp the client's IP to be returned
     * @param clientPort the client's PORT to be returned
     * @return void
     */
    void getClientInfo(int clientSocket, std::string& clientIp, std::string& clientPort);

    /**
     * @brief Compress the image
     * Compresses an image using gzip
     */
    std::string compressImage(const std::string& inputImage);

    /**
     * @brief Get the option selected by the client
     *
     * @param option the options to be selected from
     * @param connection: TCP connection
     * @param clientSocket: the file descriptor of the connection
     * @return std::string: the option selected by the client
     *
     */
    std::string getOption(std::string option, IConnection* connection, int clientSocket);

  private:
    std::unique_ptr<IConnection> connection;
    std::string address;
    std::string port;
    bool isIPv6;
    RESTHandler& restHandler;
    RocksDbWrapper& rdwrapper;
};
