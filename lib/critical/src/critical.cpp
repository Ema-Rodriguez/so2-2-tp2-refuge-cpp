/*
 * critical.cpp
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

#include "critical.hpp"
#include "emergency.hpp"

json createAlertsJSON(RocksDbWrapper& rdwrapper)
{

    /* Create the JSON object */
    json alerts;

    /* String to store the value from the database */
    std::string tempValue;

    /* Map of directions to keys */
    std::map<std::string, std::string> directions = {
        {"NORTH", "north_entry"}, {"EAST", "east_entry"}, {"WEST", "west_entry"}, {"SOUTH", "south_entry"}};

    /* Add elements to the object */
    for (const auto& direction : directions)
    {
        rdwrapper.get(direction.first, tempValue);
        if (tempValue.empty())
        {
            alerts["alerts"][direction.second] = 0;
        }
        else
        {
            alerts["alerts"][direction.second] = std::stoi(tempValue);
        }
        tempValue.clear();
    }

    return alerts;
}

int checkValidOps(RocksDbWrapper& rdwrapper, const std::string value)
{
    std::string temporaryValue;

    if (rdwrapper.get(value, temporaryValue))
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

int getValueOrDefault(RocksDbWrapper& db, const std::string& key)
{
    int defaultValue = 0;
    std::string valueStr;

    if (db.get(key, valueStr))
    {
        try
        {
            return std::stoi(valueStr);
        }
        catch (const std::invalid_argument& e)
        {
            return defaultValue;
        }
        catch (const std::out_of_range& e)
        {
            return defaultValue;
        }
    }
    return defaultValue;
}

void addItemsToJSONObject(json& jsonObject, const std::vector<std::string>& items, RocksDbWrapper& rdwrapper)
{
    for (const auto& item : items)
    {
        jsonObject[item] = getValueOrDefault(rdwrapper, item);
    }
}

json createSuppliesJSON(RocksDbWrapper& rdwrapper)
{
    /* Create the main JSON object */
    json supplies;

    /* Create secundary JSON objects */
    json food;
    json medicine;
    json ammo;

    /* Add items to food object */
    std::vector<std::string> foodItems = {"meat", "vegetables", "fruits", "water"};
    addItemsToJSONObject(food, foodItems, rdwrapper);
    supplies["supplies"]["food"] = food;

    /* Add items to medicine object */
    std::vector<std::string> medicineItems = {"antibiotics", "analgesics", "bandages"};
    addItemsToJSONObject(medicine, medicineItems, rdwrapper);
    supplies["supplies"]["medicine"] = medicine;

    /* Add items to ammo object */
    std::vector<std::string> ammoItems = {"pistol ammo", "rifle ammo", "shotgun ammo"};
    addItemsToJSONObject(ammo, ammoItems, rdwrapper);
    supplies["supplies"]["ammo"] = ammo;

    return supplies;
}

int updateItem(RocksDbWrapper& rdwrapper, const std::string& key, const std::string& value, std::string hostname,
               std::string password)
{
    std::string validPassword;
    rdwrapper.get("validPassword", validPassword);
    if (hostname == password && password == validPassword)
    {
        rdwrapper.put(key, value);
        return 0;
    }

    return 1;
}

json createStateSummaryJSON(RocksDbWrapper& rdwrapper)
{
    /* Create the main JSON object */
    json stateSummary;

    /* Create secundary JSON objects */
    json alerts = createAlertsJSON(rdwrapper);
    json supplies = createSuppliesJSON(rdwrapper);
    json emergency = createEmergenciesJSON(rdwrapper);

    /* Add the objects to the main object */
    stateSummary.update(alerts);
    stateSummary.update(supplies);
    stateSummary.update(emergency);

    return stateSummary;
}
