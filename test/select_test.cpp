#include "HomSQL/server/sql_server.h"
#include "HomSQL/common/config.h"
#include "HomSQL/common/params.h"

using namespace std;
using namespace seal;

/**
    * 本文件仅测试select功能。
    * 
    * 要求：
    *    select 语句中的运算式不允许用除法，不允许单独select服务端的列（还是很难保护服务端数据隐私的），
    *           不允许进行服务端的列之间的二元运算，不允许做明文-密文（纯粹是seal没给这个运算的函数）。
    *    from 和 join 中双端的表必须用AS给出别名，select列前必须加表别名.。
    *    join （暂时）只能（服务端）明（客户端）密合表，不能密密也不能三个及以上合表。
    *    on （暂时）只能用一个等值条件。
    *    where 中（暂时）不允许出现计算式，（暂时）只支持明密简单比较（虽然整个where都还没封）。
    * 
    * 示例语句：
    *    SELECT 
    *       client.loan_amount, server.loan_amount + 4 * (client.frozen_amount - 20000) AS test_calc
    *    FROM 
    *       client_table AS client 
    *    JOIN 
    *       server_table AS server 
    *    ON 
    *       client.id = server.id 
    *    WHERE 
    *       server.risk_category >= 2
   */

int main() {
   std::string sql = "SELECT client.loan_amount, server.loan_amount + 4 * (client.frozen_amount - 20000) AS test_calc FROM client_table AS client JOIN server_table AS server ON client.id = server.id WHERE server.risk_category >= 2";
   std::cout << "Test for 'select' part of:" << std::endl << sql << std::endl;

   // 读取配置
   std::unordered_map<std::string, std::string> configMap;
   Config myConfig;
   if (readConfig("../../src/HomSQL/common/config.txt",configMap)) {
      myConfig = initializeConfig(configMap);
   }

   std::string cipher_input_path = myConfig.server_ciphertexts_load_path;
   std::string plain_input_path = myConfig.server_plain_data;
   std::string client_table_prefix = myConfig.client_table_prefix;
   std::string server_table_prefix = myConfig.server_table_prefix;
   std::string server_csv_path = myConfig.server_plain_data_csv;
   std::string server_select_res_path = myConfig.server_select_res_path;

   // 设置参数，构建实例
   size_t poly_modulus_degree = 16384;
   SQLParams params(poly_modulus_degree);
   SQLServer server(params, cipher_input_path, plain_input_path, 
                  client_table_prefix, server_table_prefix, server_select_res_path);

   // 先把server端的原始csv文件分割成多个文件
   server.splitPlainCSV(server_csv_path, plain_input_path);
   
   // 根据关键字解析SQL语句
   std::map<std::string, std::string> split_key_word_map = server.parseSQL(sql);
   std::cout << std::endl << "split_key_word_map: " << std::endl;
   for (const auto& entry : split_key_word_map) {
      std::cout << "Key: " << entry.first << ", Value: " << entry.second << std::endl;
   }std::cout << std::endl;

   // 解析select部分语句中的列名/别名
   std::string select_statement = split_key_word_map["select"];
   std::map<std::string, std::string> select_key_word_map = server.parseSelectStatement(select_statement);
   std::cout << "select_key_word_map: " << std::endl;
   for (const auto& entry : select_key_word_map) {
      std::cout << "Key: " << entry.first << ", Value: " << entry.second << std::endl;
   }std::cout << std::endl;

   // 处理select部分语句中的表达式，并放回计算的密文结果向量和对应列名
   vector<std::string> alias_name;  // 为了之后和where的结果对应相乘，在这里拿列名是必要的。
   vector<Ciphertext> select_results = server.processExpressions(select_key_word_map, alias_name);
   std::cout << "Select result column name: ";
   for (const auto& name : alias_name) {
      std::cout << name << " ";
   }std::cout << std::endl;
}
