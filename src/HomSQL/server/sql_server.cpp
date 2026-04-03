#include "sql_server.h"
// public 成员函数
/*
    *构造函数
    @param params SQLParams 参数类型
    @param cipher_input_path 密文输入路径（内含列名.bin）
    @param plain_input_path 明文输入路径（内含列名.csv）
    @param client_table_prefix 客户端表前缀（认为客户端表是ckks密文）
    @param server_table_prefix 服务端表前缀（认为服务端表是明文）
    *后四个参数可以在config.txt中配置
*/
SQLServer::SQLServer(SQLParams &params, std::string &cipher_input_path, std::string &plain_input_path,
                    std::string &client_table_prefix, std::string &server_table_prefix, std::string &server_select_res_path)
    : params(params),
      evaluator(params.context()),
      encoder(params.context()),
      cipher_input_path(cipher_input_path),
      plain_input_path(plain_input_path),
      client_table_prefix(client_table_prefix),
      server_table_prefix(server_table_prefix),
      server_select_res_path(server_select_res_path)
{}

// 把一个CSV文件按列拆开，文件名和第一行均为列名
void SQLServer::splitPlainCSV(const std::string& filepath, const std::string& directory) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filepath << std::endl;
        return;
    }

    std::string line;
    if (!std::getline(file, line)) {
        std::cerr << "Empty file: " << filepath << std::endl;
        return;
    }

    // Replace spaces in column names with underscores to create valid filenames
    std::replace(line.begin(), line.end(), ' ', '_');

    std::istringstream headerStream(line);
    std::vector<std::string> columnNames;
    std::string columnName;
    while (std::getline(headerStream, columnName, ',')) {
        columnNames.push_back(columnName);
    }

    std::string targetPath;

    // Create a CSV file for each column
    for (const auto& columnName : columnNames) {
        // attach server_table_prefix
        targetPath = directory + "/" + server_table_prefix + columnName + ".csv";
        std::ofstream targetFile(targetPath);
        if (!targetFile.is_open()) {
            std::cerr << "Error creating file: " << targetPath << std::endl;
            return;
        }

        // Write column name to the new CSV file
        targetFile << columnName << std::endl;

        // Rewind the input file to read data again
        file.clear();
        file.seekg(0);

        // Skip the header line
        std::getline(file, line);

        // Read data from the specified column and write to the new CSV file
        while (std::getline(file, line)) {
            std::istringstream dataStream(line);
            std::string data;
            int currentColumn = 0;

            while (std::getline(dataStream, data, ',')) {
                if (currentColumn == columnNames.size()) {
                    break;
                }
                if (currentColumn == std::distance(columnNames.begin(), std::find(columnNames.begin(), columnNames.end(), columnName))) {
                    targetFile << data << std::endl;
                    break;
                }
                currentColumn++;
            }
        }

        targetFile.close();
        // std::cout << "File created: " << targetPath << std::endl;
    }

    file.close();
}

// 针对tlwe密文的明密合表
JoinedTable SQLServer::create_inner_join_table(PlainTable &server_plain_table, CipherTable &client_cipher_table, std::string &table_name)
{
    if (server_plain_table.getRowCountOfTable() != client_cipher_table.getRowCountOfTable())
    {
        std::cout << "Row counts of PlainTable: " << server_plain_table.getRowCountOfTable() << std::endl;
        std::cout << "Row counts of CipherTable: " << client_cipher_table.getRowCountOfTable() << std::endl;
        throw std::runtime_error("The row counts of PlainTable and CipherTable must be the same in INNER JOIN.");
    }
    JoinedTable joined_table;
    joined_table.table_name = table_name;
    joined_table.server_plain_table = server_plain_table;
    joined_table.client_cipher_table = client_cipher_table;
    return joined_table;
}

// 根据关键词给SQL语句分段存入字典
std::map<std::string, std::string> SQLServer::parseSQL(const std::string& sql) {
    std::map<std::string, std::string> result;

    // 将 SQL 语句中的大写字母转换为小写字母，以便不区分大小写
    std::string lowercaseSQL = sql;
    std::transform(lowercaseSQL.begin(), lowercaseSQL.end(), lowercaseSQL.begin(), ::tolower);

    // 定义关键字列表
    std::vector<std::string> keywords = {"select", "from", "join", "on", "where"};

    // 遍历关键字列表
    for (const auto& keyword : keywords) {
        // 查找关键字的位置
        size_t pos = lowercaseSQL.find(keyword);

        // 如果找到关键字
        if (pos != std::string::npos) {
            // 截取关键字后的内容，注意value里还是含大写的
            std::string content = sql.substr(pos + keyword.length());

            // 找到下一个关键字的位置（或字符串结尾）
            size_t nextKeywordPos = std::string::npos;
            for (const auto& nextKeyword : keywords) {
                size_t nextPos = lowercaseSQL.find(nextKeyword, pos + keyword.length());
                if (nextPos != std::string::npos && (nextKeywordPos == std::string::npos || nextPos < nextKeywordPos)) {
                    nextKeywordPos = nextPos;
                }
            }

            // 如果找到下一个关键字，则只截取到下一个关键字之前的部分
            if (nextKeywordPos != std::string::npos) {
                content = sql.substr(pos + keyword.length(), nextKeywordPos - (pos + keyword.length()));
            }

            // 去除内容两端的空格和换行符
            content.erase(content.begin(), std::find_if(content.begin(), content.end(), [](int ch) {
                return !std::isspace(ch);
            }));
            content.erase(std::find_if(content.rbegin(), content.rend(), [](int ch) {
                return !std::isspace(ch);
            }).base(), content.end());

            // 存储到结果中
            result[keyword] = content;
        }
    }

    return result;
}

// 替换运算符，在不给select运算式别名的情况下直接用式子当文件名
std::string replaceOperators(const std::string &expression) {
    std::string modifiedExpression = expression;

    // 替换 * 为 _mul_
    std::size_t pos = 0;
    while ((pos = modifiedExpression.find('*', pos)) != std::string::npos) {
        modifiedExpression.replace(pos, 1, "_mul_");
        pos += 5; // 移到替换后的位置继续查找
    }

    // 替换 / 为 _div_
    pos = 0;
    while ((pos = modifiedExpression.find('/', pos)) != std::string::npos) {
        modifiedExpression.replace(pos, 1, "_div_");
        pos += 5; // 移到替换后的位置继续查找
    }

    return modifiedExpression;
}

// 解析 SELECT 语句中的列名，返回字典。单独列则key为列名，value为空；运算式则key为别名，value为运算式。
std::map<std::string, std::string> SQLServer::parseSelectStatement(const std::string& selectStatement) {
    std::map<std::string, std::string> result;

    std::istringstream iss(selectStatement);
    std::string token;
    while (std::getline(iss, token, ',')) {
        // 移除首尾空格
        size_t start = token.find_first_not_of(" \t");
        size_t end = token.find_last_not_of(" \t");
        if (start != std::string::npos && end != std::string::npos) {
            token = token.substr(start, end - start + 1);
        }

        // 查找 "AS" 关键字
        size_t asPos = token.find(" AS ");
        if (asPos != std::string::npos) {
            std::string expression = token.substr(0, asPos);
            std::string aliasName = token.substr(asPos + 4);
            result[aliasName] = expression;
        } else {
            // 如果没有 "AS"，判断是否是运算式
            size_t opPos = token.find_first_of("+-*/");
            if (opPos != std::string::npos) {
                // 是运算式，去除空格
                std::string expression = token;
                expression = trimWhitespace(expression);
                // 转义运算式成为合法的文件名形式，替换*/
                std::string aliasName = replaceOperators(expression);
                
                result[aliasName] = token;
            } else {
                // 不是运算式，直接作为单独列名
                result[token] = "";
            }
        }
    }

    return result;
}

// 处理 SELECT 语句中的表达式。返回选好计算好的vector<Ciphertext>，同时按顺序填充列名（别名）向量alias_name。
vector<Ciphertext> SQLServer::processExpressions(const std::map<std::string, std::string>& expressions, vector<std::string> &alias_name) {
    vector<Ciphertext> server_select_result;
    for (const auto& entry : expressions) {
        const std::string& alias = entry.first;
        const std::string& expression = entry.second;

        // 处理运算式
        if (!expression.empty()) {
            //std::cout << "Processing expression for alias '" << alias << "': " << expression << std::endl;
            std::map<std::string, VariantType> variables = parseExpression(expression);
            Ciphertext select_res = evaluateExpression(expression, variables);
            server_select_result.push_back(select_res);
            alias_name.push_back(alias);
            storeSelectResult(select_res, alias);

        } else {
            //std::cout << "Processing column: " << alias << std::endl;
            std::string filename = cipher_input_path + "/" + alias + ".bin";
            Ciphertext select_res = load_ckks_ciphertext(filename);
            server_select_result.push_back(select_res);
            alias_name.push_back(alias);
            storeSelectResult(select_res, alias);
        }
    }
    return server_select_result;
}

// private 成员函数
Ciphertext SQLServer::load_ckks_ciphertext(std::string &file_name){
    Ciphertext ciphertext;
    ifstream ct;
    ct.open(file_name, ios::binary);
    ciphertext.load(params.context(), ct);
    ct.close();
    // cout << "load ciphertext successfully!" << endl;
    return ciphertext;
}

Plaintext SQLServer::load_ckks_plaintext(std::string &file_name){
    std::vector<std::string> plain_data = readCsvColumn(file_name, 0);
    std::vector<double> plain_data_double = convertToDouble(plain_data);
    Plaintext plain_data_encode;
    encoder.encode(plain_data_double, params.scale, plain_data_encode);
    // cout << "load plaintext successfully!" << endl;
    return plain_data_encode;
}

// 定义 Ciphertext 的运算
Ciphertext SQLServer::addCipher(const Ciphertext &a, const Ciphertext &b) {
    Ciphertext result;
    evaluator.add(a, b, result);
    return result;
}

Ciphertext SQLServer::subtractCipher(const Ciphertext &a, const Ciphertext &b) {
    Ciphertext result;
    evaluator.sub(a, b, result);
    return result;
}

Ciphertext SQLServer::multiplyCipher(const Ciphertext &a, const Ciphertext &b) {
    Ciphertext result;
    evaluator.multiply(a, b, result);
    evaluator.relinearize_inplace(result, relin_keys);
	evaluator.rescale_to_next_inplace(result);
    return result;
}

Ciphertext SQLServer::addPlain(const Ciphertext &a, const Plaintext &b) {
    parms_id_type last_parms_id = a.parms_id();
    Plaintext plain_b = b;
    evaluator.mod_switch_to_inplace(plain_b, last_parms_id);
    plain_b.scale() = a.scale();
    Ciphertext result;
    evaluator.add_plain(a, plain_b, result);
    return result;
}

Ciphertext SQLServer::subtractPlain(const Ciphertext &a, const Plaintext &b) {
    parms_id_type last_parms_id = a.parms_id();
    Plaintext plain_b = b;
    evaluator.mod_switch_to_inplace(plain_b, last_parms_id);
    plain_b.scale() = a.scale();
    Ciphertext result;
    evaluator.sub_plain(a, plain_b, result);
    return result;
}

Ciphertext SQLServer::multiplyPlain(const Ciphertext &a, const Plaintext &b) {
    parms_id_type last_parms_id = a.parms_id();
    Plaintext plain_b = b;
    evaluator.mod_switch_to_inplace(plain_b, last_parms_id);
    plain_b.scale() = a.scale();
    Ciphertext result;
    evaluator.multiply_plain(a, plain_b, result);
	evaluator.rescale_to_next_inplace(result);
    return result;
}

// 解析表达式，拿到列名（别名）和明密文的映射
// variable.first 为变量名，variable.second 为变量的值；variable.second.index()为0既密文，为1则明文
std::map<std::string, VariantType> SQLServer::parseExpression(const std::string& expression) {
    std::map<std::string, VariantType> variables;

    // 使用正则表达式匹配变量名
    std::regex variablePattern("\\b([a-zA-Z0-9_.]+)\\b");
    std::sregex_iterator iterator(expression.begin(), expression.end(), variablePattern);
    std::sregex_iterator endIterator;

    while (iterator != endIterator) {
        std::smatch match = *iterator;
        std::string variableName = match.str();

        // 检查变量是否已经存在于 map 中，避免重复加载
        if (variables.find(variableName) == variables.end()) {
            // 根据变量名前缀加载相应类型的对象
            if (variableName.find(client_table_prefix) == 0) { // 认为客户端列为密文
                std::string ciphertextFilename = cipher_input_path + "/" + variableName + ".bin";
                Ciphertext variableCiphertext = load_ckks_ciphertext(ciphertextFilename);
                variables[variableName] = variableCiphertext;

            } else if (variableName.find(server_table_prefix) == 0) { // 认为服务端列为明文
                std::string plaintextFilename = plain_input_path + "/" + variableName + ".csv";
                Plaintext variablePlaintext = load_ckks_plaintext(plaintextFilename);
                variables[variableName] = variablePlaintext;

            } else if(!variableName.empty()){ // 纯数字情况
                try {
                    double numericValue = std::stod(variableName);
                    Plaintext numericPlaintext;
                    encoder.encode(numericValue, params.scale, numericPlaintext);
                    variables[variableName] = numericPlaintext;
                } catch (const std::invalid_argument& e) {
                    // 如果不能成功转换为 double，说明不是有效的数字
                    std::cerr << "Invalid numeric value for variable: " << variableName << std::endl;
                } catch (const std::out_of_range& e) {
                    // 如果转换超出了 double 的范围
                    std::cerr << "Numeric value out of range for variable: " << variableName << std::endl;
                }
            } else {
                std::cerr << "Unknown variable type for variable: " << variableName << std::endl;
            }
        }

        ++iterator;
    }

    return variables;
}

// 计算表达式，variables传引用
Ciphertext SQLServer::evaluateExpression(const std::string &expression, std::map<std::string, VariantType> &variables) {
    // 剔除表达式字符串的左右空白
    string __exp = trimWhitespace(expression);

    // 处理括号
    handleBrackets(__exp, variables);
    //std::cout << "_exp after handleBrackets: " << __exp << std::endl;

    // 处理乘法除法运算
    handleOperator(__exp, pair<char, char>('*', '/'), variables);
    //std::cout << "_exp after handleOperator */ : " << __exp << std::endl;

    // 处理加法减法运算
    handleOperator(__exp, pair<char, char>('+', '-'), variables);
    //std::cout << "_exp after handleOperator +- : " << __exp << std::endl;

    // 加载计算结果
    std::string file_name = cipher_input_path + "/" + client_table_prefix + "tmp.bin";
    Ciphertext res = load_ckks_ciphertext(file_name);

    // 返回结果
    return res;
}

// 处理括号
void SQLServer::handleBrackets(string &exp, std::map<std::string, VariantType> &variables) {
    size_t pos = 0;
    while (pos < exp.size()) {
        // 查找括号
        size_t openPos = exp.find('(', pos);
        size_t closePos = exp.find(')', pos);

        if (openPos != string::npos && closePos != string::npos && openPos < closePos) {
            // 找到括号
            string content = exp.substr(openPos + 1, closePos - openPos - 1);

            // 将括号里的内容作为新的表达式处理
            Ciphertext tmp = evaluateExpression(content, variables);

            // 将中间结果存进cipher_input_path/client_table_prefix-tmp.bin
            storeTempResult(tmp);

            // 更新 variables
            std::string tmpStr = client_table_prefix + "tmp";
            variables[tmpStr] = tmp;

            // 将`exp`括号部分替换为tmpStr
            exp.replace(openPos, closePos - openPos + 1, tmpStr);

            // 更新`exp`长度和遍历的下标位置
            pos = openPos + tmpStr.size();
        } else {
            // 没有找到括号，结束循环
            break;
        }
    }
}

// 处理运算符
void SQLServer::handleOperator(string& exp, pair<char, char> operators, std::map<std::string, VariantType> &variables)
{
    for (size_t i = 0; i < exp.size(); ++i) {
        for (const auto& op : {operators.first, operators.second}) {
            // 检查当前字符是否为运算符
            if (exp[i] == op) {
                // 如果运算符为"/"，报错退出
                if (op == '/') {
                    throw std::runtime_error("Division is not allowed!");
                }

                // 向左查找左操作数的开始位置
                size_t leftPos = exp.find_last_of("+-*/", i - 1);
                leftPos = (leftPos == std::string::npos) ? 0 : leftPos + 1;

                // 向右查找右操作数的结束位置
                size_t rightPos = exp.find_first_of("+-*/", i + 1);
                rightPos = (rightPos == std::string::npos) ? exp.size() : rightPos;

                // 获取进行计算的变量名
                string strVal1 = exp.substr(leftPos, i - leftPos);
                string strVal2 = exp.substr(i + 1, rightPos - i - 1);

                // 获取计算结果
                Ciphertext tmp = basicCalc(strVal1, exp[i], strVal2, variables);

                // 将中间结果存进 cipher_input_path/client_table_prefix-tmp.bin
                storeTempResult(tmp);

                // 更新 variables
                std::string tmpStr = client_table_prefix + "tmp";
                variables[tmpStr] = tmp;

                // 将 `exp` 运算符部分替换为 `tmpStr`
                exp.replace(leftPos, rightPos - leftPos, tmpStr);

                // 更新 `exp` 长度和遍历的下标位置
                i = leftPos + tmpStr.size() - 1;
            }
        }
    }
}

// 那些基本计算函数要用evaluator，在SQLServer里。要么全部加上传参，要么这些函数（包括下面这个）全进SQLServer的private。
Ciphertext SQLServer::basicCalc(const string& s1, const char& _operator, const string& s2, 
                                std::map<std::string, VariantType> &variables)
{
    // 获取s1和s2对应的值
    VariantType value1 = variables[s1];
    VariantType value2 = variables[s2];

    // 根据变量类型和运算符选择计算方式
    if (std::holds_alternative<Ciphertext>(value1) && std::holds_alternative<Ciphertext>(value2)) {
        Ciphertext cipher1 = std::get<Ciphertext>(value1);
        Ciphertext cipher2 = std::get<Ciphertext>(value2);

        // 将两个密文切换到相同level
        auto chain_index_1 = params.context().get_context_data(cipher1.parms_id())->chain_index();
        auto chain_index_2 = params.context().get_context_data(cipher2.parms_id())->chain_index();
        int index_diff = (chain_index_1 < chain_index_2) ? chain_index_2 - chain_index_1 : chain_index_1 - chain_index_2;
        Ciphertext& cipher_to_operate = (chain_index_1 > chain_index_2) ? cipher1 : cipher2;
        Plaintext plain_one; 
	    encoder.encode(1.0, params.scale, plain_one);
        // 乘以index_diff次1.0再rescale  
        for (int i = 0; i < index_diff; ++i) {
            // 给1切到和cipher_to_operate一样的scale和模数
            plain_one.scale() = cipher_to_operate.scale();
            parms_id_type last_parms_id = cipher_to_operate.parms_id();
            evaluator.mod_switch_to_inplace(plain_one, last_parms_id);
            evaluator.multiply_plain_inplace(cipher_to_operate, plain_one);
		    evaluator.rescale_to_next_inplace(cipher_to_operate);
        }
        // 按符号做计算
        if (_operator == '+') {
            return addCipher(cipher1, cipher2);
        } else if (_operator == '-') {
            return subtractCipher(cipher1, cipher2);
        } else if (_operator == '*') {
            return multiplyCipher(cipher1, cipher2);
        }

    } else if (std::holds_alternative<Plaintext>(value1) && std::holds_alternative<Ciphertext>(value2)) {
        Plaintext plain = std::get<Plaintext>(value1);
        Ciphertext cipher = std::get<Ciphertext>(value2);
        if (_operator == '+') {
            return addPlain(cipher, plain);
        } else if (_operator == '-') {
            //return subtractPlain(cipher, plain);
            throw std::runtime_error("Plaintext - Ciphertext is not allowed!");
        } else if (_operator == '*') {
            return multiplyPlain(cipher, plain);
        }

    } else if (std::holds_alternative<Ciphertext>(value1) && std::holds_alternative<Plaintext>(value2)) {
        Plaintext plain = std::get<Plaintext>(value2);
        Ciphertext cipher = std::get<Ciphertext>(value1);
        if (_operator == '+') {
            return addPlain(cipher, plain);
        } else if (_operator == '-') {
            return subtractPlain(cipher, plain);
        } else if (_operator == '*') {
            return multiplyPlain(cipher, plain);
        }

    } else {
        throw std::runtime_error("Calculation between Plaintext is not allowed!");
    }

    throw std::runtime_error("Unsupported operation or invalid variables");
}

// 去除字符串中所有的空白
std::string SQLServer::trimWhitespace(const std::string &input) {
    // 如果字符串为空，直接返回空字符串
    if (input.empty()) {
        return "";
    }

    std::string result;

    for (char c : input) {
        // 如果字符不是空白字符，则拼接到结果字符串中
        if (!std::isspace(static_cast<unsigned char>(c))) {
            result += c;
        }
    }

    return result;
}

// 将计算的中间结果Ciphertext存储到cipher_input_path/client_table_prefix-tmp.bin文件中
void SQLServer::storeTempResult(Ciphertext &tmp) {
    std::string file_name = cipher_input_path + "/" + client_table_prefix + "tmp.bin";
    // Check if the file exists
    std::ifstream file_check(file_name);
    if (file_check.is_open()) {
        // File exists, close the file and remove it
        file_check.close();
        if (std::remove(file_name.c_str()) != 0) {
            std::cerr << "Error: Unable to remove existing file: " << file_name << std::endl;
            // Handle the error as needed
            return;
        }
        //std::cout << "Existing file removed: " << file_name << std::endl;
    }

    // Open the file for writing
    std::ofstream ct(file_name, std::ios::binary);
    if (!ct.is_open()) {
        std::cerr << "Error: Unable to open file for writing: " << file_name << std::endl;
        // Handle the error as needed
        return;
    }

    // Save ciphertext to the file
    tmp.save(ct);
    ct.close();

    // cout << "save ciphertext successfully!" << endl;
}

// 存储最终select出的密文结果
void SQLServer::storeSelectResult(Ciphertext &res, const std::string &res_name) {
    std::string file_name = server_select_res_path + "/" + res_name + ".bin";
    ofstream ct;
    ct.open(file_name, ios::binary);
    res.save(ct);
    ct.close();
    // cout << "save ciphertext successfully!" << endl;
}