#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <fstream>

// 函数用于解析配置文件并填充配置结构体
bool readConfig(const std::string& filename, std::unordered_map<std::string, std::string>& configMap);

struct Config {
    std::string client_plain_data_csv;
    std::string client_plain_intersection_csv;
    std::string client_relin_keys_save_path;
    std::string client_ciphertexts_save_path;
    std::string client_ciphertexts_load_path;
    std::string client_vector_save_path;
    std::string client_vector_load_path;
    std::string client_ssh_private_key_path;

    std::string server_plain_data_csv;
    std::string server_get_intersection_path;
    std::string server_plain_intersection_csv;
    std::string server_plain_data;
    std::string server_relin_keys_load_path;
    std::string server_ciphertexts_save_path;
    std::string server_ciphertexts_load_path;
    std::string server_vector_save_path;
    std::string server_vector_load_path;
    std::string server_select_res_path;
    std::string server_ssh_private_key_path;

    std::string server_ip;
    std::string server_user_name;
    std::string client_ip;
    std::string client_user_name;

    std::string client_table_prefix;
    std::string server_table_prefix;
};

Config initializeConfig(std::unordered_map<std::string, std::string>& configMap);


// 函数用于解析配置文件并填充映射
bool readConfig(const std::string& filename, std::unordered_map<std::string, std::string>& configMap) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening config file: " << filename << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        // 跳过注释和空行
        if (line.empty() || line[0] == '#') {
            continue;
        }

        size_t delimiterPos = line.find('=');
        if (delimiterPos != std::string::npos) {
            std::string key = line.substr(0, delimiterPos);
            std::string value = line.substr(delimiterPos + 1);

            // 移除前导和尾随空格
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);

            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);

            // 将键值对添加到映射中
            configMap[key] = value;
        }
    }

    return true;
}
Config initializeConfig(std::unordered_map<std::string, std::string>& configMap) {
    Config myConfig;

    // ----------------------------------client file paths below-------------------------------------

    if (configMap.find("client_plain_data_csv") != configMap.end()) {
        myConfig.client_plain_data_csv = configMap["client_plain_data_csv"];
    }

    if (configMap.find("client_plain_intersection_csv") != configMap.end()) {
        myConfig.client_plain_intersection_csv = configMap["client_plain_intersection_csv"];
    }

    if (configMap.find("client_relin_keys_save_path") != configMap.end()) {
        myConfig.client_relin_keys_save_path = configMap["client_relin_keys_save_path"];
    }

    if (configMap.find("client_ciphertexts_save_path") != configMap.end()) {
        myConfig.client_ciphertexts_save_path = configMap["client_ciphertexts_save_path"];
    }

    if (configMap.find("client_ciphertexts_load_path") != configMap.end()) {
        myConfig.client_ciphertexts_load_path = configMap["client_ciphertexts_load_path"];
    }

    if (configMap.find("client_vector_save_path") != configMap.end()) {
        myConfig.client_vector_save_path = configMap["client_vector_save_path"];
    }

    if (configMap.find("client_vector_load_path") != configMap.end()) {
        myConfig.client_vector_load_path = configMap["client_vector_load_path"];
    }

    if (configMap.find("client_ssh_private_key_path") != configMap.end()) {
        myConfig.client_ssh_private_key_path = configMap["client_ssh_private_key_path"];
    }

    // ----------------------------------server file paths below-------------------------------------

    if (configMap.find("server_get_intersection_path") != configMap.end()) {
        myConfig.server_get_intersection_path = configMap["server_get_intersection_path"];
    }

    if (configMap.find("server_plain_data_csv") != configMap.end()) {
        myConfig.server_plain_data_csv = configMap["server_plain_data_csv"];
    }

    if (configMap.find("server_plain_intersection_csv") != configMap.end()) {
        myConfig.server_plain_intersection_csv = configMap["server_plain_intersection_csv"];
    }

    if (configMap.find("server_plain_data") != configMap.end()) {
        myConfig.server_plain_data = configMap["server_plain_data"];
    }

    if (configMap.find("server_relin_keys_load_path") != configMap.end()) {
        myConfig.server_relin_keys_load_path = configMap["server_relin_keys_load_path"];
    }

    if (configMap.find("server_ciphertexts_save_path") != configMap.end()) {
        myConfig.server_ciphertexts_save_path = configMap["server_ciphertexts_save_path"];
    }

    if (configMap.find("server_ciphertexts_load_path") != configMap.end()) {
        myConfig.server_ciphertexts_load_path = configMap["server_ciphertexts_load_path"];
    }

    if (configMap.find("server_vector_save_path") != configMap.end()) {
        myConfig.server_vector_save_path = configMap["server_vector_save_path"];
    }

    if (configMap.find("server_vector_load_path") != configMap.end()) {
        myConfig.server_vector_load_path = configMap["server_vector_load_path"];
    }

    if (configMap.find("server_select_res_path") != configMap.end()) {
        myConfig.server_select_res_path = configMap["server_select_res_path"];
    }

    if (configMap.find("server_ssh_private_key_path") != configMap.end()) {
        myConfig.server_ssh_private_key_path = configMap["server_ssh_private_key_path"];
    }

    // ----------------------------------other params below-------------------------------------

    if (configMap.find("server_ip") != configMap.end()) {
        myConfig.server_ip = configMap["server_ip"];
    }

    if (configMap.find("client_ip") != configMap.end()) {
        myConfig.client_ip = configMap["client_ip"];
    }

    if (configMap.find("server_user_name") != configMap.end()) {
        myConfig.server_user_name = configMap["server_user_name"];
    }

    if (configMap.find("client_user_name") != configMap.end()) {
        myConfig.client_user_name = configMap["client_user_name"];
    }

    if (configMap.find("server_table_prefix") != configMap.end()) {
        myConfig.server_table_prefix = configMap["server_table_prefix"];
    }

    if (configMap.find("client_table_prefix") != configMap.end()) {
        myConfig.client_table_prefix = configMap["client_table_prefix"];
    }

    return myConfig;
}