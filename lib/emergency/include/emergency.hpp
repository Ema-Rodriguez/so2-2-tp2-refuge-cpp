/*
 * emergency.hpp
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

#include "rocksDbWrapper.hpp"
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <mutex>
#include <nlohmann/json.hpp>
#include <random>
#include <stdexcept>
#include <string>
#include <sys/file.h>
#include <unistd.h>

// Definir constantes según sea necesario
#define REFUGE_LOG "/var/log/refuge.log"
#define ERROR_LOG "/var/log/server_error.log"
#define SENSOR_DATA_LOG "/var/log/sensor_data.log"

#define MAX_TEMP 38
#define MIN_TEMP 35
#define TIMESTAMP_SIZE 30
#define DIRECTION_SIZE 6
#define SLEEP_TIME 60
#define MESSAGE_SIZE 1024

using json = nlohmann::json;

enum class Direction
{
    NORTH = 1,
    SOUTH,
    WEST,
    EAST
};

/**
 * @brief sensorLog class responsible for logging sensor data.
 */
class sensorLog
{
  public:
    /**
     * @brief Constructor for the sensorLog class.
     */
    sensorLog(RocksDbWrapper& rdwrapper);

    /**
     * @brief Starts the sensor data logger.
     */
    void startSensor();

    /**
     * @brief Generates a string representing a direction.
     * @param int dir The direction to generate a string from the enum
     * @return A string representing the direction.
     */
    std::string generateDirection(int dir);

    /**
     * @brief Generates a random temperature value.
     * @return A random temperature value between predefined ranges.
     */
    double tempGenerator();

    /**
     * @brief Logs sensor data to a file and optionally writes warnings to a pipe.
     */
    void logSensorData();

    /**
     * @brief Updates the temperature value in the database by adding 1.
     * @param std::string direction The direction to get the old temperature value.
     *
     * @return int The new temperature value.
     */
    int updateTemp(std::string direction);

  private:
    RocksDbWrapper& m_rocksdb;
};

/**
 * @brief statusLog class responsible for logging status data.
 */
class statusLog
{
  public:
    /**
     * @brief Constructor for the statusLog class.
     * Initializes the statusLog class.
     *
     * @param std::string pathDatabase The path to the database.
     */
    statusLog(RocksDbWrapper& rdwrapper);

  private:
    /**
     * @brief Sets the emergency updates process.
     *
     * @param RocksDbWrapper rdwrapper The RocksDbWrapper object.
     */
    void setEmergenciesUpdates(RocksDbWrapper& rdwrapper);
};

/**
 * @brief Returns a timestamp string
 */
std::string getCurrentTimestamp();

/**
 * @brief Locks a file for writing.
 */
void lockFile(std::ofstream& file);

/**
 * @brief Unlocks a file for writing.
 */
void unlockFile(std::ofstream& file);

/**
 * @brief Logs a message to a file.
 *
 * @param std::string log The message to log.
 * @param int error Flag that indicates if the message is an error.
 * @param RocksDbWrapper* rocksdb The RocksDbWrapper object.
 */
void refugeLog(const std::string& log, int error, RocksDbWrapper& rocksdb);

/**
 * @brief Creates a json object representing an emergency.
 * @param RocksDbWrapper rdwrapper The RocksDbWrapper object.
 *
 * @return A json object representing an emergency.
 */
json createEmergenciesJSON(RocksDbWrapper& rdwrapper);
