/*
 * critical.hpp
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
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

/**
 * @brief Create a JSON object with temperatue alerts
 * @param rdwrapper RocksDbWrapper object to get the temp values from
 *
 * @return json object with the temp alerts
 */
json createAlertsJSON(RocksDbWrapper& rdwrapper);

/**
 * @brief Check if a key exists in the database
 * @param rdwrapper RocksDbWrapper object to check the key
 * @param value key to check
 *
 * @return 0 if the key exists, 1 otherwise

*/
int checkValidOps(RocksDbWrapper& rdwrapper, const std::string value);

/**
 * @brief Checks if key exists in database
 * @param db RocksDbWrapper object to get the value from
 * @param key key to search in the db
 *
 * @return value found in the db or 0 if it doesn't exist
 */
int getValueOrDefault(RocksDbWrapper& db, const std::string& key);

/**
 * @brief Adds items to a JSON object
 * @param jsonObject JSON object to add the items to
 * @param items vector of strings with the items to add
 * @param rdwrapper RocksDbWrapper object to get the values from
 *
 * @return void
 */
void addItemsToJSONObject(json& jsonObject, const std::vector<std::string>& items, RocksDbWrapper& rdwrapper);

/**
 * @brief Create a JSON object with supplies
 * @param rdwrapper RocksDbWrapper object to get the supplies from
 *
 * @return json object with the supplies
 */
json createSuppliesJSON(RocksDbWrapper& rdwrapper);

/**
 * @brief Lets and authenticated client update an item in the database
 * @param rdwrapper RocksDbWrapper object to update the item
 * @param key key to update
 * @param value value to update
 * @param hostname of the client
 * @param password of the client
 *
 * @return 1 if the update was successful, 0 otherwise

*/
int updateItem(RocksDbWrapper& rdwrapper, const std::string& key, const std::string& value, std::string hostname,
               std::string password);

/**
 * @brief Create a JSON object with the state summary
 * @param rdwrapper RocksDbWrapper object to get the state summary from
 *
 * @return json object with the state summary
 */
json createStateSummaryJSON(RocksDbWrapper& rdwrapper);
