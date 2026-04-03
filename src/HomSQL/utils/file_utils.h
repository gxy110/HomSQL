#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include <boost/asio.hpp>
#include "data_structure.h"

using namespace std;
using json = nlohmann::json;
using boost::asio::ip::tcp;

// Assuming that all data in csv files is integer
// How to process float and string needed to be considered later

// Get plain table corresponding to the intersection with given column_name
void find_intersection_table(const string &intersection_csv, const string &target_csv, const string &output_csv, const string &column_name);

// Convert a csv file to PlainTable
void csv_to_plain_table(const string &csv_path, PlainTable &table, const string& table_name);

// Convert CipherTable to JSON
void cipher_table_to_json(const CipherTable &cipher_table, json &output_json);

// Convert JSON to CipherTable
void json_to_cipher_table(CipherTable &cipher_table, const json &input_json);

// Convert CipherColumn to JSON
void cipher_column_to_json(const CipherColumn &cipher_column, json &output_json);

// Convert JSON to CipherColumn
void json_to_cipher_column(CipherColumn &cipher_column, const json &input_json);

// Send CipherTable to the server
void send_cipher_table_to_server(tcp::socket& socket, const CipherTable &cipher_table);

// Send CipherColumns to the server
void send_cipher_columns_to_server(tcp::socket& socket, const std::vector<CipherColumn> &cipher_columns);

// Receive CipherTable from the client
void receive_cipher_table_from_client(tcp::socket& socket, CipherTable &cipher_table);

// Receive CipherColumns from the client
void receive_cipher_columns_from_client(tcp::socket& socket, std::vector<CipherColumn> &cipher_columns);

// Check if the file exists
void check_file(const string &file_name);

// Get the plain table corresponding to the intersection with given column_name
PlainTable get_intersection_plain_table();

// Send the intersection csv file to the server
void send_csv_file_to_server(tcp::socket& socket, const std::string &csvFilePath);

// Receive the intersection csv file from the client
void receive_csv_file_from_client(tcp::socket& socket, const std::string &outputFilePath);

// Store joined_table as json
void joined_table_to_json(const JoinedTable &joined_table, const std::string &output_josn_path);

// 从CSV文件中读取指定列的数据
std::vector<std::string> readCsvColumn(const std::string& filename, int columnNumber);

// 将 vector<string> 转换为 vector<double>
std::vector<double> convertToDouble(const std::vector<std::string>& input);

// 将 vector<string> 转换为 vector<uint64_t>
std::vector<uint64_t> convertToUint64(const std::vector<std::string>& input);

// 根据列名从CSV文件中提取指定列并另存
void extractColumn(const std::string& inputFilePath, const std::string& outputFilePath, const std::string& targetColumn);