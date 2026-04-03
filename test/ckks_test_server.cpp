#include <cstdint>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <signal.h>

#include <boost/asio.hpp>
#include <nlohmann/json.hpp>

#include "HomSQL/utils/file_utils.h"
#include "HomSQL/utils/networking.h"
#include "HomSQL/common/params.h"
#include "HomSQL/common/config.h"
#include "HomSQL/server/sql_server.h"
#include "HomSQL/server/apsi_server.h"

using namespace std;
using namespace boost::asio;
using namespace seal;
namespace fs = std::filesystem;

namespace {
void remove_bin_files(const fs::path& root)
{
    if (!fs::exists(root)) {
        return;
    }

    for (const auto& entry : fs::recursive_directory_iterator(root)) {
        if (entry.is_regular_file() && entry.path().extension() == ".bin") {
            fs::remove(entry.path());
        }
    }
}
}  // namespace

int main()
{
    remove_bin_files("../../test/data");

    std::unordered_map<std::string, std::string> configMap;
    Config myConfig;
    if (readConfig("../../src/HomSQL/common/config.txt", configMap)) {
       myConfig = initializeConfig(configMap);
    }

    std::string server_plain_data_csv = myConfig.server_plain_data_csv;
    std::string server_get_intersection_path = myConfig.server_get_intersection_path;
    std::string server_plain_intersection_csv = myConfig.server_plain_intersection_csv;
    std::string relin_keys_load_path = myConfig.server_relin_keys_load_path;
    std::string client_ciphertexts_load_path = myConfig.client_ciphertexts_load_path;
    std::string server_ciphertexts_load_path = myConfig.server_ciphertexts_load_path;
    std::string server_ciphertexts_save_path = myConfig.server_ciphertexts_save_path; //这是最终sql结果路径，暂时用不到
    std::string server_plain_input_path = myConfig.server_plain_data;
    std::string server_vector_save_path = myConfig.server_vector_save_path;
    std::string server_vector_load_path = myConfig.server_vector_load_path;
    std::string client_vector_load_path = myConfig.client_vector_load_path;
    std::string client_ip = myConfig.client_ip;
    std::string client_user_name = myConfig.client_user_name;
    std::string client_table_prefix = myConfig.client_table_prefix;
    std::string server_table_prefix = myConfig.server_table_prefix;
    std::string server_select_res_path = myConfig.server_select_res_path;
    std::string server_ssh_private_key_path = myConfig.server_ssh_private_key_path;
 
    size_t poly_modulus_degree = 16384;
    unsigned short port = 9999;

    io_context context;
    ip::tcp::acceptor acceptor(context);
    ip::tcp::endpoint endpoint(ip::tcp::v4(), port);
    acceptor.open(endpoint.protocol());
    acceptor.set_option(ip::tcp::acceptor::reuse_address(true));
    acceptor.bind(endpoint);
    acceptor.listen();

    cout << "--listening" << endl;

    ip::tcp::socket socket(context);
    acceptor.accept(socket);
    Networking net(socket);

    cout << "--accepted, waiting for hello" << endl;
    net.read_hello();

    // 未来应该等client发信息过来才能初始化SQLParams。
    cout << "--picking params" << endl; 
    SQLParams params(poly_modulus_degree);
    SQLServer server(params, server_ciphertexts_load_path, server_plain_input_path, 
                    client_table_prefix, server_table_prefix, server_select_res_path);

    cout << "--waiting for relin keys" << endl;
    RelinKeys client_rk;
    net.load_relin_keys(relin_keys_load_path, client_rk, params.context());
    server.relin_keys = client_rk;

    cout << "--waiting for sql" << endl;
    std::string sql = net.receive_string();

    cout << "--checking join" << endl;
    std::string server_csv_path;
    if (net.read_uint32() == NET_MAGIC_HAS_JOIN){
        std::string common_column_name = net.receive_string();
        std::string json_config_path = "../../src/HomSQL/server/apsi_server_config.json";
        std::ifstream file(json_config_path);
        if (!file.is_open()) {
            std::cerr << "Error opening JSON file: " << json_config_path << std::endl;
            return 1;
        }
        json jsonData;
        file >> jsonData;
        std::string common_column_path = jsonData["dbFile"];
        extractColumn(server_plain_data_csv, common_column_path, common_column_name);

        cout << "--running apsi" << endl;
        APSIServer apsiServer;  // 有个问题是apsi服务端进程会一直保持开启，需要手动kill掉
        net.write_uint32(NET_MAGIC_RUN_APSI);
        apsiServer.run_apsi_server();
        if (net.read_uint32() == NET_MAGIC_STOP_APSI){
            kill(apsiServer.child_pid, SIGTERM);
            std::cout << "--server apsi done" << std::endl;
        } else {
            std::cerr << "apsi server failed to stop" << std::endl;
            return 1;
        }
        // cout << "--waiting for intersection csv" << endl;
        cout << "--waiting for encrypted intersection" << endl;
        if (net.read_uint32() == NET_MAGIC_TRANS_INTERSECTION) {
            cout << "--get encrypted intersection csv" << endl;
        }

        find_intersection_table(server_get_intersection_path, server_plain_data_csv, server_plain_intersection_csv, common_column_name);
        server_csv_path = server_plain_intersection_csv;

    } else if (net.read_uint32() == NET_MAGIC_NO_JOIN){
        server_csv_path = server_plain_data_csv;
    }

    cout << "--waiting for encrypted client data" << endl;

    cout << "--operating server plain data" << endl;
    server.splitPlainCSV(server_csv_path, server_plain_input_path);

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
    assert(net.read_uint32() == NET_MAGIC_VECTOR_CIPHERTEXT);
    cout << "--receive encrypted client data successfully" << endl;
    vector<std::string> alias_name;  
    vector<Ciphertext> select_results = server.processExpressions(select_key_word_map, alias_name);

    cout << "--sending server's column names" << endl;
    net.save_vector(server_vector_save_path, alias_name);
    net.scp_transfer_file(server_ssh_private_key_path, server_vector_save_path, client_vector_load_path, client_user_name, client_ip);
    net.write_uint32(NET_MAGIC_VECTOR_STRING);
    
    cout << "--sending server's calculated results" << endl;
    net.save_ckks_ciphertexts(server_ciphertexts_save_path, select_results, alias_name);
    net.scp_transfer_directory(server_ssh_private_key_path, server_select_res_path, client_ciphertexts_load_path, client_user_name, client_ip);
    net.write_uint32(NET_MAGIC_VECTOR_CIPHERTEXT);

    cout << "--server query done" << endl;
}
