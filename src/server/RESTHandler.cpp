/*
 * RESTHandler.cpp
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

RESTHandler::RESTHandler(std::string address, std::string port, RocksDbWrapper& rdwrapper)
    : m_address(address), m_port(port), m_rdwrapper(rdwrapper)
{
    refugeLog("Starting HTTP server", 0, m_rdwrapper);
    m_server = std::make_unique<httplib::Server>();

    serverGET("/supplies");
    serverGET("/alerts");
    serverGET("/test");

    m_serverThread = std::thread([this] { m_server->listen(m_address.c_str(), std::stoi(m_port)); });

    std::string logMessage = "HTTP server up and listening on " + m_address + ":" + m_port;
    refugeLog(logMessage, 0, m_rdwrapper);
}

RESTHandler::~RESTHandler()
{
    if (m_server)
    {
        m_server->stop();
    }
    if (m_serverThread.joinable())
    {
        m_serverThread.join();
    }
}

void RESTHandler::serverGET(const std::string& endpoint)
{
    std::string logMessage = endpoint + " endpoint is up";
    refugeLog(logMessage, 0, m_rdwrapper);

    m_server->Get(endpoint.c_str(), [this, endpoint](const httplib::Request&, httplib::Response& res) {
        try
        {
            json response;
            if (endpoint == "/supplies")
            {
                response = createSuppliesJSON(m_rdwrapper);
            }
            else if (endpoint == "/alerts")
            {
                response = createAlertsJSON(m_rdwrapper);
            }
            else if (endpoint == "/test")
            {
                response = "OK";
            }
            res.status = 200;
            res.set_content(response.dump(4), "application/json");
        }
        catch (const std::exception& e)
        {
            json errorResponse = {{"code", "500"}, {"message", "Bad Server"}};
            res.status = 500;
            res.set_content(errorResponse.dump(4), "application/json");
            refugeLog("Error processing request for endpoint " + endpoint + ": " + e.what(), 1, m_rdwrapper);
        }
        catch (...)
        {
            json errorResponse = {{"code", "500"}, {"message", "Bad Server"}};
            res.status = 500;
            res.set_content(errorResponse.dump(4), "application/json");
            refugeLog("Unknown error processing request for endpoint " + endpoint, 1, m_rdwrapper);
        }
    });
}

std::string RESTHandler::clientGET(const std::string& endpoint)
{
    httplib::Client client(m_address.c_str(), std::stoi(m_port));
    auto res = client.Get(endpoint.c_str());

    if (res && res->status == 200)
    {
        refugeLog("GET request successful", 0, m_rdwrapper);
        return res->body;
    }
    else
    {
        refugeLog("GET request failed", 1, m_rdwrapper);
        return "";
    }
}
