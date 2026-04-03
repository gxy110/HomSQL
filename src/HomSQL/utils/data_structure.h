#include "HEDB/utils/types.h"
#pragma once

using namespace std;

using Lvl2 = TFHEpp::lvl2param;
using TLWELvl2 = TFHEpp::TLWE<Lvl2>;

// Define table structure by columns
typedef struct PlainColumn
{
    string column_name;
    uint32_t plain_bits;
    vector<uint64_t> data;

    PlainColumn() = default;

    uint32_t getRowCountOfColumn() const
    {
        if (!data.empty())
        {
            return data.size();
        }
        return 0;
    }
} PlainColumn;

typedef struct PlainTable
{
    string table_name;
    vector<PlainColumn> columns;

    PlainTable() = default;

    uint32_t getRowCountOfTable() const
    {
        if (!columns.empty())
        {
            return columns.front().getRowCountOfColumn();
        }
        return 0;
    }

    uint32_t getColumnCountOfTable() const
    {
        if (!columns.empty())
        {
            return columns.size();
        }
        return 0;
    }

    uint32_t getPlainBitsByName(const string &input_name) const
    {
        for (const PlainColumn &column : columns)
        {
            if (column.column_name == input_name)
            {
                return column.plain_bits;
            }
        }
        return -1;
    }
} PlainTable;

typedef struct CipherColumn
{
    string column_name;
    uint32_t plain_bits;
    vector<TLWELvl2> data;

    CipherColumn() = default;

    uint32_t getRowCountOfColumn() const
    {
        if (!data.empty())
        {
            return data.size();
        }
        return 0;
    }
} CipherColumn;

typedef struct CipherTable
{
    string table_name;
    vector<CipherColumn> columns;

    CipherTable() = default;

    uint32_t getRowCountOfTable() const
    {
        if (!columns.empty())
        {
            return columns.front().getRowCountOfColumn();
        }
        return 0;
    }

    uint32_t getColumnCountOfTable() const
    {
        if (!columns.empty())
        {
            return columns.size();
        }
        return 0;
    }

    uint32_t getPlainBitsByName(const string &input_name) const
    {
        for (const CipherColumn &column : columns)
        {
            if (column.column_name == input_name)
            {
                return column.plain_bits;
            }
        }
        return -1;
    }

    vector<TLWELvl2> getCipherColumnByName(const string &input_name)
    {
        vector<TLWELvl2> result;
        for (const CipherColumn &column : columns)
        {
            if (column.column_name == input_name)
            {
                result = column.data;
                break;
            }
        }
        return result;
    }
} CipherTable;

// Simply combine PlainTable from the server with CipherTable from the client
typedef struct JoinedTable
{
    string table_name;
    PlainTable server_plain_table;
    CipherTable client_cipher_table;
}JoinedTable;
