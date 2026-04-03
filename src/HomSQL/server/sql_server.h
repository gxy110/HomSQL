#pragma once
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>
#include <cctype> 
#include <sys/stat.h>

#include "seal/seal.h"
#include "HomSQL/common/params.h"
#include "HomSQL/utils/data_structure.h"
#include "HomSQL/utils/file_utils.h"

using namespace seal;
using namespace std;

using VariantType = std::variant<Ciphertext, Plaintext>;

// 有没有可能有些函数能调就行，不用作为SQLServer的成员？为了测试方便先放在这。
class SQLServer
{
public:
    std::string cipher_input_path;
    std::string plain_input_path;
    std::string client_table_prefix;
    std::string server_table_prefix;
    std::string server_select_res_path;
    RelinKeys relin_keys;

    SQLServer(SQLParams &params, std::string &cipher_input_path, std::string &plain_input_path,
              std::string &client_table_prefix, std::string &server_table_prefix, std::string &server_select_res_path);

    void splitPlainCSV(const std::string& filepath, const std::string& directory);

    JoinedTable create_inner_join_table(PlainTable &server_plain_table, CipherTable &client_cipher_table, std::string &table_name);
    
    std::map<std::string, std::string> parseSQL(const std::string& sql);
    std::map<std::string, std::string> parseSelectStatement(const std::string& selectStatement);
    vector<Ciphertext> processExpressions(const std::map<std::string, std::string>& expressions, vector<std::string> &alias_name);
    
    // 这几个运算函数放在这就是方便测试用，以后放private里。
    Ciphertext addCipher(const Ciphertext &a, const Ciphertext &b);
    Ciphertext subtractCipher(const Ciphertext &a, const Ciphertext &b);
    Ciphertext multiplyCipher(const Ciphertext &a, const Ciphertext &b);
    Ciphertext addPlain(const Ciphertext &a, const Plaintext &b);
    Ciphertext subtractPlain(const Ciphertext &a, const Plaintext &b);
    Ciphertext multiplyPlain(const Ciphertext &a, const Plaintext &b);

private:
    SQLParams &params;
    Evaluator evaluator;
    CKKSEncoder encoder;

    Ciphertext load_ckks_ciphertext(std::string &file_name);
    Plaintext load_ckks_plaintext(std::string &file_name);

    std::map<std::string, VariantType> parseExpression(const std::string& expression);
    Ciphertext evaluateExpression(const std::string &expression, std::map<std::string, VariantType> &variables);
    void handleBrackets(string &exp, std::map<std::string, VariantType> &variables);
    void handleOperator(string& exp, pair<char, char> operators, std::map<std::string, VariantType> &variables);
    Ciphertext basicCalc(const string& s1, const char& _operator, const string& s2, std::map<std::string, VariantType> &variables);
    std::string trimWhitespace(const std::string &input);
    void storeTempResult(Ciphertext &tmp);
    void storeSelectResult(Ciphertext &res, const std::string &res_name);
};
