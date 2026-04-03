#include <cassert>
#include <iostream>

#include <boost/asio.hpp>
#include <nlohmann/json.hpp>

#include "HomSQL/utils/file_utils.h"
#include "HomSQL/utils/networking.h"
#include "HomSQL/client/sql_client.h"
#include "HomSQL/client/apsi_client.h"
#include "HomSQL/common/params.h"
#include "HomSQL/common/config.h"
#include "seal/serializable.h"

using namespace std;
using namespace boost::asio;
using namespace seal;
using json = nlohmann::json;

// 各种文件路径都应该写进一个config里供配置
int main()
{
    std::unordered_map<std::string, std::string> configMap;
    Config myConfig;
    if (readConfig("../../src/HomSQL/common/config.txt",configMap)) {
       myConfig = initializeConfig(configMap);
    }

    std::string client_plain_data_csv = myConfig.client_plain_data_csv;
    std::string client_plain_intersection_csv = myConfig.client_plain_intersection_csv;
    std::string server_get_intersection_path = myConfig.server_get_intersection_path;
    std::string relin_keys_save_path = myConfig.client_relin_keys_save_path;
    std::string relin_keys_load_path = myConfig.server_relin_keys_load_path;
    std::string client_ciphertexts_save_path = myConfig.client_ciphertexts_save_path;
    std::string server_ciphertexts_load_path = myConfig.server_ciphertexts_load_path;
    std::string client_ciphertexts_load_path = myConfig.client_ciphertexts_load_path;
    std::string client_vector_save_path = myConfig.client_vector_save_path;
    std::string server_vector_load_path = myConfig.server_vector_load_path;
    std::string client_vector_load_path = myConfig.client_vector_load_path;
    std::string server_ip = myConfig.server_ip;
    std::string server_user_name = myConfig.server_user_name;
    std::string client_table_prefix = myConfig.client_table_prefix;
    std::string server_table_prefix = myConfig.server_table_prefix;
    std::string client_ssh_private_key_path = myConfig.client_ssh_private_key_path;

    size_t poly_modulus_degree = 16384;
    unsigned short port = 9999;

    io_context context;
    ip::tcp::socket socket(context);
    ip::tcp::resolver resolver(context);
    connect(socket, resolver.resolve("localhost", "9999", resolver.numeric_service));
    Networking net(socket);

    cout << "--connected, sending hello" << endl;
    net.write_hello();

    // 未来应该根据sql解析自动选参数（主要看乘法深度），初始化SQLParams。
    cout << "--picking params" << endl; 
    SQLParams params(poly_modulus_degree);
    SQLClient client(params, client_table_prefix, server_table_prefix);

    cout << "--sending relin keys" << endl;
    RelinKeys client_rk = client.relin_keys();
    net.save_relin_keys(relin_keys_save_path, client_rk);
    net.scp_transfer_file(client_ssh_private_key_path, relin_keys_save_path, relin_keys_load_path, server_user_name, server_ip);
    net.write_uint32(NET_MAGIC_RELIN_KEYS);

    cout << "--sending sql" << endl;
    std::string sql = "SELECT client.loan_amount, server.loan_amount + 4 * (client.frozen_amount - 20000) AS test_calc FROM client_table AS client JOIN server_table AS server ON client.id = server.id WHERE server.risk_category >= 2";
    net.send_string(sql);

    cout << "--checking join" << endl;
    std::string client_csv_path;
    vector<string> intersection_names;
    bool has_join = client.check_join(sql, intersection_names);
    if (has_join) {
        std::string json_config_path = "../../src/HomSQL/client/apsi_client_config.json";
        std::ifstream file(json_config_path);
        if (!file.is_open()) {
            std::cerr << "Error opening JSON file: " << json_config_path << std::endl;
            return 1;
        }
        json jsonData;
        file >> jsonData;
        std::string common_column_path = jsonData["queryFile"];
        std::string client_save_intersection_path = jsonData["outFile"];
        std::string common_column_name = intersection_names[0];
        extractColumn(client_plain_data_csv, common_column_path, common_column_name);

        net.write_uint32(NET_MAGIC_HAS_JOIN);
        net.send_string(intersection_names[1]);

        assert(net.read_uint32() == NET_MAGIC_RUN_APSI);
        sleep(0.5); // 必须等APSI服务端先开
        cout << "--running apsi" << endl;
        APSIClient apsiClient;
        apsiClient.run_apsi_client();
        net.write_uint32(NET_MAGIC_STOP_APSI);

        cout << "--sending intersection csv" << endl;
        net.scp_transfer_file(client_ssh_private_key_path, client_save_intersection_path, server_get_intersection_path, server_user_name, server_ip);;
        net.write_uint32(NET_MAGIC_TRANS_INTERSECTION);

        find_intersection_table(client_save_intersection_path, client_plain_data_csv, client_plain_intersection_csv, common_column_name);
        client_csv_path = client_plain_intersection_csv;

    } else {
        net.write_uint32(NET_MAGIC_NO_JOIN);
        client_csv_path = client_plain_data_csv;
    }
    
    cout << "--encrypting inputs" << endl;
    vector<string> client_column_names = client.get_client_column_names(client_csv_path);
    vector<Ciphertext> encrypted_inputs = client.encrypt_csv(client_csv_path);

    cout << "--sending encrypted inputs" << endl;
    net.save_ckks_ciphertexts(client_ciphertexts_save_path, encrypted_inputs, client_column_names); 
    net.scp_transfer_directory(client_ssh_private_key_path, client_ciphertexts_save_path, server_ciphertexts_load_path, server_user_name, server_ip);
    net.write_uint32(NET_MAGIC_VECTOR_CIPHERTEXT);
    
    cout << "--waiting for column names of the results" << endl;
    vector<string> server_column_names = net.load_vector(client_vector_load_path);
    size_t server_column_number = server_column_names.size();

    cout << "--waiting for encrypted server results" << endl;
    vector<Ciphertext> server_results;
    server_results.resize(server_column_number);
    net.load_ckks_ciphertexts(client_ciphertexts_load_path, server_results, server_column_names, params.context());

    cout << endl << "--decrypting server_results" << endl;
    for(int i = 0; i < server_column_number; i++){
        cout << "--show 5 decrypt results of '" << server_column_names[i] << "': " << endl;
        vector<double> plain_res = client.decrypt_results(server_results[i]);
        for(int j = 0; j < 5; j++){
            cout << plain_res[j] << " ";
        }cout << endl;
    }

    std::vector<std::string> loan_amount = readCsvColumn(client_csv_path, 2);
    std::vector<std::string> frozen_amount = readCsvColumn(client_csv_path, 3);
    std::vector<std::string> loan_interest_rate = readCsvColumn(client_csv_path, 4);

    std::vector<double> loan_amount_pt = convertToDouble(loan_amount);
    std::vector<double> frozen_amount_pt = convertToDouble(frozen_amount);
    std::vector<double> loan_interest_rate_pt = convertToDouble(loan_interest_rate);

    cout << endl << "--plain select results" << endl;
    cout << "client.loan_amount: " << endl;
    for(int i = 0; i < 5; i++){
        cout << loan_amount_pt[i] << " ";
    }cout << endl;

    // server.loan_amount + 4 * (client.frozen_amount - 20000)
    cout << "test_calc: " << endl;
    for(int i = 0; i < 5; i++){
        cout << loan_amount_pt[i] + 4 * (frozen_amount_pt[i] - 20000) << " ";
    }cout << endl;
}
