#ifndef _ROCKS_DB_WRAPPER_HPP
#define _ROCKS_DB_WRAPPER_HPP

#include <rocksdb/db.h>
#include <memory>
#include <string>
#include <stdexcept>

class RocksDbWrapper
{
public:
    explicit RocksDbWrapper(const std::string &pathDatabase)
    {
        rocksdb::Options options;
        options.create_if_missing = true;
        rocksdb::DB* raw_db = nullptr;
        rocksdb::Status status = rocksdb::DB::Open(options, pathDatabase, &raw_db);
        if (!status.ok())
        {
            throw std::runtime_error("Failed to open/create database due: " + status.ToString());
        }
        m_database.reset(raw_db);
    }

    void put(const std::string &key, const rocksdb::Slice &value)
    {
        rocksdb::Status status = m_database->Put(rocksdb::WriteOptions(), key, value);
        if (!status.ok()) throw std::runtime_error("Failed to put key: " + status.ToString());
    }

    bool get(const std::string &key, std::string &value)
    {
        rocksdb::Status status = m_database->Get(rocksdb::ReadOptions(), key, &value);
        return status.ok();
    }

    void delete_(const std::string &key)
    {
        rocksdb::Status status = m_database->Delete(rocksdb::WriteOptions(), key);
        if (!status.ok()) throw std::runtime_error("Failed to delete key: " + status.ToString());
    }

private:
    std::shared_ptr<rocksdb::DB> m_database;
};

#endif // _ROCKS_DB_WRAPPER_HPP
