/*
 * emergency.cpp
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

#include "emergency.hpp"

std::mutex log_mutex;

sensorLog::sensorLog(RocksDbWrapper& rdwrapper) : m_rocksdb(rdwrapper)
{
}

void sensorLog::startSensor()
{
    logSensorData();
}

double sensorLog::tempGenerator()
{
    std::random_device rd;  // Will be used to obtain a seed for the random number engine
    std::mt19937 gen(rd()); // Standard mersenne_twister_engine seeded with rd()
    std::uniform_real_distribution<> dis(0.0, 1.0);

    double random_value = dis(gen);

    double temp;
    if (random_value <= 0.8)
    {
        /* Returns a value between MIN_TEMP and MIN_TEMP + 2.9 */
        temp = MIN_TEMP + random_value * 2.9;
    }
    else
    {
        /* Returns a value between MAX_TEMP and MAX_TEMP + 3 */
        temp = MAX_TEMP + (random_value - 0.8) * 15;
    }

    /* Limit to one decimal place only */
    temp = std::round(temp * 10) / 10;
    return temp;
}

std::string sensorLog::generateDirection(int dir)
{
    Direction direction = static_cast<Direction>(dir);

    switch (direction)
    {
    case Direction::NORTH:
        return "NORTH";
    case Direction::SOUTH:
        return "SOUTH";
    case Direction::WEST:
        return "WEST";
    case Direction::EAST:
        return "EAST";
    default:
        return "";
    }
}

void sensorLog::logSensorData()
{
    int wait_interval;
    double temperature;
    time_t now;
    struct tm* t;
    char timestamp[TIMESTAMP_SIZE];
    std::string direction;
    int dir_num;

    srand(time(NULL));

    /* Open file SENSOR_DATA_LOG in append mode */
    std::ofstream file(SENSOR_DATA_LOG, std::ios::app);
    if (!file.is_open())
    {
        refugeLog("[ERROR] Opening the log file", 1, m_rocksdb);
        throw std::runtime_error("Error opening file");
    }

    while (true)
    {
        temperature = tempGenerator();

        /* Returns a number between 1 and 4 */
        dir_num = rand() % 4 + 1;
        direction = generateDirection(dir_num);

        /* Returns a number between 100 and 200 */
        wait_interval = rand() % 101 + 100;

        now = time(NULL);
        t = localtime(&now);

        // Format date and time
        strftime(timestamp, sizeof(timestamp), "%a %b %d %H:%M:%S %Y", t);

        // Format temperature with 1 decimal precision
        std::ostringstream tempStream;
        tempStream << std::fixed << std::setprecision(1) << temperature;
        std::string temperatureStr = tempStream.str();

        // Log the data
        std::string log = std::string(timestamp) + ", " + direction + " ENTRY, " + temperatureStr + "\n";

        file << log;
        file.flush();

        if (file.fail())
        {
            refugeLog("[ERROR] Writing to the log file", 1, m_rocksdb);
            throw std::runtime_error("Failed to write to log file");
        }

        if (temperature > MAX_TEMP)
        {
            std::string warning_message = "Temperature alert in " + direction + " entry, " + temperatureStr;

            /* Log file and update database */
            refugeLog(warning_message, 0, m_rocksdb);

            std::string quantity = std::to_string(updateTemp(direction));
            m_rocksdb.put(direction, quantity);

            sleep(wait_interval);
        }
    }
}

int sensorLog::updateTemp(std::string direction)
{
    std::string quantity;
    int quant;

    /* If the key is found, then updates the value*/
    if (m_rocksdb.get(direction, quantity))
    {
        quant = std::stoi(quantity);
        return ++quant;
    }
    /* If it's not found, returns 1 so it will be created by caller function */
    return 1;
}

statusLog::statusLog(RocksDbWrapper& rdwrapper)
{
    setEmergenciesUpdates(rdwrapper);
}

void statusLog::setEmergenciesUpdates(RocksDbWrapper& rdwrapper)
{
    while (true)
    {
        /* Get the current time */
        std::string timestamp = getCurrentTimestamp();

        /* Write last keepalived to the database */
        rdwrapper.put("last_keepalived", timestamp);

        /* Wait interval */
        sleep(SLEEP_TIME);
    }
}

std::string getCurrentTimestamp()
{
    time_t now = time(NULL);
    struct tm* t = localtime(&now);

    char timestamp[TIMESTAMP_SIZE];
    strftime(timestamp, sizeof(timestamp), "%a %b %d %H:%M:%S %Y", t);
    return std::string(timestamp);
}

void lockFile(int fd)
{
    if (flock(fd, LOCK_EX) == -1)
    {
        throw std::runtime_error("Failed to lock file");
    }
}

void unlockFile(int fd)
{
    if (flock(fd, LOCK_UN) == -1)
    {
        throw std::runtime_error("Failed to unlock file");
    }
}

void refugeLog(const std::string& log, int error, RocksDbWrapper& rocksdb)
{
    std::lock_guard<std::mutex> guard(log_mutex);

    std::ofstream file;
    int fd;
    if (error == 1)
    {
        file.open(ERROR_LOG, std::ios::app);
        fd = open(ERROR_LOG, O_RDWR | O_CREAT, 0664);
    }
    else if (error == 0)
    {
        file.open(REFUGE_LOG, std::ios::app);
        fd = open(REFUGE_LOG, O_RDWR | O_CREAT, 0664);
    }
    else
    {
        std::cerr << "[ERROR] Invalid error value" << std::endl;
        return;
    }

    if (!file.is_open() || fd == -1)
    {
        std::cerr << "[ERROR] Opening the refuge log file" << std::endl;
        throw std::runtime_error("Error opening log file");
    }

    lockFile(fd);

    std::string timestamp = getCurrentTimestamp();
    /* Log into file and database */
    rocksdb.put("last_event", log);
    file << timestamp << ", " << log << "\n";
    file.flush();

    unlockFile(fd);

    close(fd);
    file.close();
}

json createEmergenciesJSON(RocksDbWrapper& rdwrapper)
{
    json emergency;
    std::string returnValue;

    rdwrapper.get("last_keepalived", returnValue);
    emergency["emergency"]["last_keepalived"] = returnValue;

    rdwrapper.get("last_event", returnValue);
    emergency["emergency"]["last_event"] = returnValue;

    return emergency;
}
