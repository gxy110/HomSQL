#pragma once
#include "seal/seal.h"
#include "HomSQL/common/params.h"
#include "HomSQL/utils/file_utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <regex>

using namespace seal;

class SQLClient
{
public:
    std::string client_table_prefix;
    std::string server_table_prefix;

    SQLClient(SQLParams &params, std::string &client_table_prefix, std::string &server_table_prefix);
    PublicKey& public_key();
    RelinKeys relin_keys();
    Ciphertext encrypt_inputs(vector<double> &inputs);
    std::vector<double> decrypt_results(Ciphertext &encrypted_results); // 解密ckks密文仅目前测试使用，最终有where条件时，服务端应给客户端发送tlwe密文
    bool check_join(const std::string &sql, std::vector<std::string> &extracted_strings);
    std::vector<std::string> get_client_column_names(const std::string &csv_path);
    vector<Ciphertext> encrypt_csv(const std::string &csv_path);

private:
    SQLParams &params;
    KeyGenerator keygen;
    PublicKey public_key_;
    RelinKeys relin_keys_;
    SecretKey secret_key;
};
