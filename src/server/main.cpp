/*
 * main.cpp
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

#include "RESTHandler.hpp"
#include "cppSocket.hpp"
#include "critical.hpp"
#include "emergency.hpp"
#include "httplib.h"
#include "rocksDbWrapper.hpp"
#include "server.hpp"
#include <iostream>
#include <nlohmann/json.hpp>
#include <thread>

#define DATABASE_PATH "./db"
#define HTTP_ADDRESS "0.0.0.0"
#define HTTP_PORT "60060"

#define SERVER_ADDRESS "::"
#define SERVER_PORT "50050"

using json = nlohmann::json;

int main()
{
    /* Start database application */
    RocksDbWrapper rdwrapper(DATABASE_PATH);

    /* Start REST API */
    RESTHandler restHandler(HTTP_ADDRESS, HTTP_PORT, rdwrapper);

    /* Start temperature alerts logger */
    sensorLog logger(rdwrapper);
    std::thread loggerThread([&logger]() { logger.startSensor(); });
    loggerThread.detach();

    /* Start emergency alerts logger */
    std::thread emergencyThread([&rdwrapper]() { statusLog emergency(rdwrapper); });
    emergencyThread.detach();

    /* Start server */
    Server server(SERVER_ADDRESS, SERVER_PORT, true, restHandler, rdwrapper);

    std::thread serverThread([&restHandler, &rdwrapper, &server]() { server.start(); });
    serverThread.join();

    return 0;
}
