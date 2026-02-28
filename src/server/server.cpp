/*
 * server.cpp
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

#include "server.hpp"

Server::Server(std::string address, std::string port, bool isIPv6, RESTHandler& restHandler, RocksDbWrapper& rdwrapper)
    : address(address), port(port), isIPv6(isIPv6), restHandler(restHandler), rdwrapper(rdwrapper)
{
    if (isIPv6)
    {
        connection = std::make_unique<TCPv6Connection>(address, port, true);
    }
    else
    {
        connection = std::make_unique<TCPv4Connection>(address, port, true);
    }
}

Server::~Server()
{
}

void Server::start()
{
    std::string protocol = isIPv6 ? "IPv6" : "IPv4";
    connection->bind();
    std::string logMessage = "Server is listening on port " + port + " for " + protocol;
    refugeLog(logMessage, 0, rdwrapper);

    while (true)
    {
        int clientSocket = connection->connect();
        std::thread(&Server::handleClient, this, connection.get(), clientSocket).detach();
    }
}

void Server::handleClient(IConnection* connection, int clientSocket)
{
    std::string clientIp;
    std::string clientPort;
    getClientInfo(clientSocket, clientIp, clientPort);

    std::string logMessage = "A survivor has arrived from " + clientIp + ":" + clientPort;
    refugeLog(logMessage, 0, rdwrapper);
    try
    {
        while (true)
        {
            std::string message = connection->receiveFrom(clientSocket);
            logMessage = "Received message: " + message + " from " + clientIp + ":" + clientPort;
            refugeLog(logMessage, 0, rdwrapper);

            if (message == "/supplies")
            {
                std::string response = restHandler.clientGET("/supplies");
                connection->sendto(response, clientSocket);
            }
            else if (message == "/alerts")
            {
                std::string response = restHandler.clientGET("/alerts");
                connection->sendto(response, clientSocket);
            }
            else if (message == "/image")
            {
                std::string imageToSend = sendImageOptions(connection, clientSocket);
                if (imageToSend.empty())
                {
                    return;
                }
                sendImage(connection, clientSocket, imageToSend);
            }
            else if (message == "/update")
            {
                updateSupplies(connection, clientSocket);
            }
            else if (message == "/exit")
            {
                logMessage = "Survivor " + clientIp + ":" + clientPort + " has left the refuge.";
                refugeLog(logMessage, 0, rdwrapper);
                break;
            }
            else
            {
                logMessage = "Invalid message received from " + clientIp + ":" + clientPort;
                refugeLog(logMessage, 1, rdwrapper);
            }
        }
    }
    catch (const std::exception& e)
    {
        logMessage = "ERROR " + std::string(e.what()) + " from " + clientIp + ":" + clientPort;
        refugeLog(logMessage, 1, rdwrapper);
    }
    ::close(clientSocket);
}

void Server::updateSupplies(IConnection* connection, int clientSocket)
{
    /* Get supplies to update from the client */
    std::string supplies_update = connection->receiveFrom(clientSocket);

    /* Get client info */
    std::string clientIP;
    std::string clientPort;
    getClientInfo(clientSocket, clientIP, clientPort);

    if (supplies_update == "/return")
    {
        std::string logMessage = "Survivor " + clientIP + ":" + clientPort + " has stopped the transaction.";
        refugeLog(logMessage, 0, rdwrapper);
        return;
    }

    /* Checks if the client is authorized to update supplies */
    if (authClient(connection, clientSocket, supplies_update, clientIP, clientPort) == 1)
    {
        return;
    }

    std::string supply;
    int value;

    /* Find the supply and it's new value */
    parseSupplyInfo(supplies_update, supply, value);

    if (value < 0)
    {
        std::string logMessage = "Invalid value for supply " + supply + " from " + clientIP + ":" + clientPort;
        refugeLog(logMessage, 1, rdwrapper);
        return;
    }

    /* Update the database */
    updateDatabase(supply, value);

    /* Update log file */
    std::string logMessage =
        "Supply: " + supply + " updated by " + clientIP + ":" + clientPort + " to " + std::to_string(value) + " units.";
    refugeLog(logMessage, 0, rdwrapper);
}

int Server::authClient(IConnection* connection, int& clientSocket, std::string& suppliesUpdate, std::string& clientIP,
                       std::string& clientPort)
{
    json suppliesJSON = json::parse(suppliesUpdate);
    std::string hostname = suppliesJSON["hostname"];

    if (hostname != VALID_HOSTNAME)
    {
        refugeLog("Invalid supplies update from unauthorized client " + clientIP + " " + clientPort, 1, rdwrapper);
        connection->sendto("Unable to update supplies: unauthorized client.", clientSocket);
        return 1;
    }
    else
    {
        connection->sendto("Supplies update successful.", clientSocket);
        return 0;
    }
}

void Server::parseSupplyInfo(const std::string& json_str, std::string& supply, int& value)
{
    /* Parse from JSON to string */
    auto json_obj = json::parse(json_str);

    /* Checks that the key exists */
    if (json_obj.contains("supplies"))
    {
        auto supplies_obj = json_obj["supplies"];

        if (supplies_obj.contains("medicine"))
        {
            auto medicine_obj = supplies_obj["medicine"];
            for (auto it = medicine_obj.begin(); it != medicine_obj.end(); ++it)
            {
                supply = it.key();
                value = it.value();
                return;
            }
        }
        /* Checks that "food" exists */
        else if (supplies_obj.contains("food"))
        {
            auto food_obj = supplies_obj["food"];
            for (auto it = food_obj.begin(); it != food_obj.end(); ++it)
            {
                supply = it.key();
                value = it.value();
                return;
            }
        }
        /* Checks that "ammo" exists */
        else if (supplies_obj.contains("ammo"))
        {
            auto ammo_obj = supplies_obj["ammo"];
            for (auto it = ammo_obj.begin(); it != ammo_obj.end(); ++it)
            {
                supply = it.key();
                value = it.value();
                return;
            }
        }
        else
        {
            refugeLog("Invalid supply", 1, rdwrapper);
        }
    }
    else
    {
        refugeLog("Invalid JSON", 1, rdwrapper);
    }
}

void Server::updateDatabase(const std::string& supply, int value)
{
    try
    {
        rdwrapper.put(supply, std::to_string(value));
    }
    catch (const std::exception& e)
    {
        std::string logMessage = "Could not update database: " + std::string(e.what()) + "using supply " + supply +
                                 " and value " + std::to_string(value);
        refugeLog(logMessage, 1, rdwrapper);
    }
}

std::string Server::sendImageOptions(IConnection* connection, int clientSocket)
{
    json optionsJSON;

    int index = 1;
    std::string options;

    if (!std::filesystem::exists(SAT_IMAGES_DIR) || std::filesystem::is_empty(SAT_IMAGES_DIR))
    {
        std::string options = "[ERROR] No satellite images were found in the server.";
        refugeLog(options, 1, rdwrapper);

        connection->sendto("no images were found", clientSocket);
        return "";
    }

    for (const auto& entry : std::filesystem::directory_iterator(SAT_IMAGES_DIR))
    {
        if (entry.path().extension() == ".tif" && entry.path().filename().string() != "output.tif")
        {
            optionsJSON[std::to_string(index)] = entry.path().filename().string();
            ++index;
        }
    }

    if (optionsJSON.empty())
    {
        std::string options = "[ERROR] No satellite images were found in the server.";
        refugeLog(options, 1, rdwrapper);

        return "";
    }

    options = optionsJSON.dump();

    std::string clientResponse = getOption(options, connection, clientSocket);
    std::string cleanSatImagesDir = SAT_IMAGES_DIR.substr(2);
    std::string fullPath = std::filesystem::current_path().string() + "/" + cleanSatImagesDir + "/" + clientResponse;

    return fullPath;
}

void Server::sendImage(IConnection* connection, int clientSocket, std::string image)
{
    /* Measure function time */
    auto start = std::chrono::high_resolution_clock::now();

    /* Strings for logging */
    std::string clientIp;
    std::string clientPort;
    std::string logMessage;
    getClientInfo(clientSocket, clientIp, clientPort);

    EdgeDetection edgeDetection(40.0f, 80.0f, 1.0f);
    SatelliteImageWrapper satelliteImage(image);

    std::filesystem::path imagePath(image);
    imagePath.replace_filename("output.tif");
    std::string outputImage = imagePath.string();

    /* Run the Canny Edge filter */
    try
    {
        edgeDetection.cannyEdgeDetection(image, outputImage);
    }
    catch (const std::runtime_error& e)
    {
        logMessage = "Runtime error: " + std::string(e.what());
        refugeLog(logMessage, 1, rdwrapper);
        return;
    }
    catch (...)
    {
        logMessage = "An unknown error occurred.";
        refugeLog(logMessage, 1, rdwrapper);
        return;
    }

    logMessage = "Sending image to " + clientIp + ":" + clientPort + "...";
    refugeLog(logMessage, 0, rdwrapper);

    /* Compress the image */
    std::string compressedImage = compressImage(outputImage);

    /* Open the compressed image */
    std::ifstream image_file(compressedImage, std::ios::binary);
    if (!image_file.is_open())
    {
        logMessage = "Could not open image file: " + outputImage;
        refugeLog(logMessage, 1, rdwrapper);
        return;
    }

    /* Read the image into a buffer */
    std::vector<char> buffer((std::istreambuf_iterator<char>(image_file)), std::istreambuf_iterator<char>());
    image_file.close();

    /* Send the size of the image first */
    size_t image_size = buffer.size();
    std::string image_size_str = std::to_string(image_size);
    connection->sendto(image_size_str, clientSocket);

    /* Send the image data */
    std::string image_str(buffer.data(), buffer.size());
    connection->sendto(image_str, clientSocket);

    logMessage = "Image sent successfully to " + clientIp + ":" + clientPort;
    refugeLog(logMessage, 0, rdwrapper);

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    logMessage = "Time elapsed: " + std::to_string(elapsed.count()) + " seconds.";
    refugeLog(logMessage, 0, rdwrapper);
}

void Server::getClientInfo(int clientSocket, std::string& clientIp, std::string& clientPort)
{
    struct sockaddr_in addr;
    socklen_t addr_size = sizeof(struct sockaddr_in);
    int res = getpeername(clientSocket, (struct sockaddr*)&addr, &addr_size);

    if (res == 0)
    {
        clientIp = inet_ntoa(addr.sin_addr);
        clientPort = std::to_string(ntohs(addr.sin_port));
    }
    else
    {
        std::string logMessage = "Could not get client info with file descriptor " + std::to_string(clientSocket);
        refugeLog(logMessage, 1, rdwrapper);
    }
}

std::string Server::compressImage(const std::string& inputImage)
{
    /* Open the input image */
    std::ifstream notCompressedImage(inputImage, std::ios::binary);
    if (!notCompressedImage)
    {
        refugeLog("Unable to open image to compress", 1, rdwrapper);
        return "";
    }

    std::string compressedImageName = inputImage + ".gz";

    /* Open output image in write modee */
    gzFile compressedImage = gzopen(compressedImageName.c_str(), "wb");
    if (!compressedImage)
    {
        refugeLog("Unable to open compressed image", 1, rdwrapper);
        return "";
    }

    /* Define the size of the read buffer */
    const int bufferSize = 1024;
    char buffer[bufferSize];

    /* Read the input file and write it compressed to the gzip file */
    int bytesRead = 0;
    while ((bytesRead = notCompressedImage.read(buffer, bufferSize).gcount()) > 0)
    {
        if (gzwrite(compressedImage, buffer, bytesRead) != bytesRead)
        {
            refugeLog("Error writing compressed image", 1, rdwrapper);
            gzclose(compressedImage);
            return "";
        }
    }

    /* Close files */
    notCompressedImage.close();
    gzclose(compressedImage);

    return compressedImageName;
}

std::string Server::getOption(std::string options, IConnection* connection, int clientSocket)
{
    connection->sendto(options, clientSocket);
    std::string option = connection->receiveFrom(clientSocket);

    return option;
}
