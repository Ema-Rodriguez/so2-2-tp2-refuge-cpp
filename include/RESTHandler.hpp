/*
 * RESTHandler.hpp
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

#include "critical.hpp"
#include "emergency.hpp"
#include "httplib.h"
#include "rocksDbWrapper.hpp"
#include <iostream>
#include <nlohmann/json.hpp>
#include <thread>

using json = nlohmann::json;

/**
 * @brief RESTHandler class responsible for the HTTP server and handling REST requests
 *
 */
class RESTHandler
{
  public:
    /**
     * @brief Construct a new RESTHandler object
     *
     * @param address: the server address
     * @param port: the server port
     * @param m_rdwrapper: the database object to get information from
     */
    RESTHandler(std::string address, std::string port, RocksDbWrapper& m_rdwrapper);

    /**
     * @brief Destroy the RESTHandler object
     *
     */
    ~RESTHandler();

    /**
     * @brief Get the server GET object
     * Establishes the GET request from the server
     *
     * @param endpoint: on which to make the GET request
     * @return void
     */
    void serverGET(const std::string& endpoint);

    /**
     * @brief Get the client GET object
     * Makes the GET request to the server from the client
     *
     * @param endpoint: to make the GET request
     * @return string with the response from the server

    */
    std::string clientGET(const std::string& endpoint);

    /**
     * @brief Get the server httplib::Server object
     */
    httplib::Server& getServer()
    {
        return *m_server;
    }

    /**
     * @brief Get the Address object
     */
    std::string getAddress() const
    {
        return m_address;
    }

    /**
     * @brief Get the Port object
     */
    std::string getPort() const
    {
        return m_port;
    }

    /**
     * @brief Get the RdWrapper object
     */
    RocksDbWrapper& getRdWrapper()
    {
        return m_rdwrapper;
    }

  private:
    std::unique_ptr<httplib::Server> m_server;
    std::thread m_serverThread;
    std::string m_address;
    std::string m_port;
    RocksDbWrapper& m_rdwrapper;
};
