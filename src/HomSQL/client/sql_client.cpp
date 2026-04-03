#include "sql_client.h"
SQLClient::SQLClient(SQLParams &params, std::string &client_table_prefix, std::string &server_table_prefix)
    : params(params),
      keygen(params.context()),
      secret_key(keygen.secret_key()),
      client_table_prefix(client_table_prefix),
      server_table_prefix(server_table_prefix)
{
    keygen.create_public_key(public_key_);
	keygen.create_relin_keys(relin_keys_);
}
PublicKey& SQLClient::public_key()
{
    return public_key_;
}

RelinKeys SQLClient::relin_keys()
{
    return relin_keys_;
}

Ciphertext SQLClient::encrypt_inputs(vector<double> &inputs)
{
    SEALContext context = params.context();
    Encryptor encryptor(context, public_key_);
    CKKSEncoder encoder(context);
    Plaintext plain_encode;
    Ciphertext encrypted_data;
    encoder.encode(inputs, params.scale, plain_encode);
    encryptor.encrypt(plain_encode, encrypted_data);
    return encrypted_data;
}

// 提取不带表前缀的列名
std::string extract_name(const std::string &part, const std::string &table_prefix) {
    // 找到表前缀后面的点号的位置
    size_t dot_pos = part.find(table_prefix);
    if (dot_pos != std::string::npos) {
        // 返回点号后面的部分作为 "name"
        return part.substr(dot_pos + (table_prefix).length());
    } else {
        // 如果找不到表前缀，可能是格式错误，可以抛出异常或返回空字符串，视情况而定
        std::runtime_error("The format of column name should be prefix.name!");
        return "";
    }
    // 如果找不到表前缀，或者表前缀后面没有点号，可能是格式错误，可以抛出异常或返回空字符串，视情况而定
    return "";
}

std::vector<double> SQLClient::decrypt_results(Ciphertext &encrypted_results)
{
    SEALContext context = params.context();
    Decryptor decryptor(context, secret_key);
    CKKSEncoder encoder(context);
    Plaintext decrypted_result;
    decryptor.decrypt(encrypted_results, decrypted_result);
    vector<double> result_values;
    encoder.decode(decrypted_result, result_values);
    return result_values;
}

// 检查sql语句是否同时含join和on，有序拿出on里对应的C/S列名
bool SQLClient::check_join(const std::string &sql, std::vector<std::string> &extracted_strings)
{
    std::string lowercaseSql = sql;
    std::transform(lowercaseSql.begin(), lowercaseSql.end(), lowercaseSql.begin(), ::tolower);

    size_t joinPos = lowercaseSql.find("join");
    size_t onPos = lowercaseSql.find("on");

    if (joinPos != std::string::npos) {
        if (onPos != std::string::npos){
            // 提取 "on" 后面的内容
            std::string onClause = sql.substr(onPos + 2);  // 2 是 "on" 的长度

            // 定义正则表达式模式
            std::regex pattern(R"((\w+\.\w+)\s*=\s*(\w+\.\w+))");

            // 匹配正则表达式
            std::smatch match;
            if (std::regex_search(onClause, match, pattern)) {
                // 输出匹配到的结果
                //std::cout << "Matched: " << match[0] << std::endl;

                // 提取 "name"，这里使用了每个括号内的匹配结果
                std::string firstPart = match[1];
                std::string secondPart = match[2];

                // 按先 client_table_prefix.name，后 server_table_prefix.name 的顺序填充
                if (firstPart.find(client_table_prefix) != std::string::npos && secondPart.find(server_table_prefix) != std::string::npos) {
                    extracted_strings.push_back(extract_name(firstPart, client_table_prefix));
                    extracted_strings.push_back(extract_name(secondPart, server_table_prefix));
                } else if (firstPart.find(server_table_prefix) != std::string::npos && secondPart.find(client_table_prefix) != std::string::npos) {
                    extracted_strings.push_back(extract_name(secondPart, client_table_prefix));
                    extracted_strings.push_back(extract_name(firstPart, server_table_prefix));
                } else {
                    std::runtime_error("The SQL query does not match the expected pattern.");
                    return false;
                }

                return true;
            } else {
                std::cout << "No match found." << std::endl;
                std::runtime_error("The SQL query grammar has some problems.");
            }
        } else {
            std::runtime_error("The SQL query should contain both JOIN and ON.");
        }
    } else {
        std::cout << "The SQL query does not contain JOIN." << std::endl;
        return false;
    }
    return false;
}

// 提取csv文件第一行的列名
std::vector<std::string> SQLClient::get_client_column_names(const std::string &csv_path){
    std::vector<std::string> column_names;

    std::ifstream file(csv_path);
    if (!file.is_open()) {
        std::cerr << "Error opening CSV file: " << csv_path << std::endl;
        return column_names;
    }

    std::string line;
    if (getline(file, line)) {
        std::istringstream line_stream(line);
        std::string column;
        while (getline(line_stream, column, ',')) {
            column_names.push_back(client_table_prefix + column); // 在这里加一下客户端表前缀
        }
    } else {
        std::cerr << "Empty CSV file: " << csv_path << std::endl;
    }

    file.close();
    return column_names;
}

// 按列加密csv文件中的数据
vector<Ciphertext> SQLClient::encrypt_csv(const std::string &csv_path){
    vector<Ciphertext> encrypted_inputs;
    std::vector<std::string> column_names = get_client_column_names(csv_path);
    for(int i = 0; i < column_names.size(); i++){
        std::vector<std::string> tmp_column = readCsvColumn(csv_path, i);
        std::vector<double> tmp_column_pt = convertToDouble(tmp_column);
        Ciphertext encrypted_tmp = encrypt_inputs(tmp_column_pt);
        encrypted_inputs.push_back(encrypted_tmp);
    }
    return encrypted_inputs;
}