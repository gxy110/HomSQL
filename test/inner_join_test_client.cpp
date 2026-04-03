/*
    // Note that using APSI to implement INNER JOIN only makes sence when intersection_size << receiver_size << sender_size.
    // Steps of realizing INNER JOIN:
    1. The client gets intersection of 1 common column using APSI.
        C->S : A CSV file which contains 1 line.
        S->C : A CSV file of encrypted intersection(client will decrypt it automatically).
    2. The client sends plain intersection I and encrypts table corresponding to I to the server.
        C->S : A CSV file of plain intersection
               A JSON which contains CipherTable
    3. The server find its plain table corresponding to I and combines it with CipherTable.

    PS: IP and port of the server: "192.168.3.32", "12345"

    Test data is described as follows:
        Server: all columns, 500 rows
        Client: all columns, 50  rows
        Intersection: 5 rows
    PS: Execute 'cli_test_server' to open an apsi server.
*/

#include "HomSQL/client/apsi_client.h"
#include "HomSQL/utils/data_structure.h"
#include "HomSQL/utils/crypto_utils.h"
#include "HomSQL/utils/file_utils.h"

using namespace std;

int main()
{
    // Implement APSI
    //start_client(); 

    // Get PlainTable corresponding to the intersection
    cout << "Get plain table corresponding to the intersection:" << endl;

    string intersection_csv;
    cout << "Input the path of intersection_csv: ";
    //cin >> intersection_csv;
    cout << endl;
    intersection_csv = "../../test/data/csv/intersection_5.csv";
    check_file(intersection_csv);

    string origin_csv;
    cout << "Input the path of origin_csv: ";
    //cin >> origin_csv;
    cout << endl;
    origin_csv = "../../test/data/csv/client_50.csv";
    check_file(origin_csv);

    string output_csv;
    cout << "Input the path of output_csv: ";
    //cin >> output_csv;
    cout << endl;
    output_csv = "../../test/data/csv/client_output.csv";
    check_file(output_csv);

    string col_name;
    cout << "Input the name of common column: ";
    //cin >> col_name;
    cout << endl;
    col_name = "id";

    find_intersection_table(intersection_csv, origin_csv, output_csv, col_name);
    cout << "find_intersection_table---done" << endl;

    PlainTable client_plain_table;
    //convertCSVToFixedPoint(output_csv,output_csv);
    //cout << "convertCSVToFixedPoint---done" << endl;
    csv_to_plain_table(output_csv, client_plain_table, "client_table"); // 这个函数里我硬转uint64_t了，其实不该这样
    // cout << "csv_to_plain_table---done" << endl;
    // cout << "--------test plain table (name): " << client_plain_table.columns[2].column_name << endl;
    // cout << "--------test plain table (bits): " << client_plain_table.columns[2].plain_bits << endl;
    // cout << "--------test plain table (data): " << client_plain_table.columns[2].data[0] << endl;
    // cout << "--------test plain table (size): " << client_plain_table.columns[2].data.size() << " rows, "
    //                                             << client_plain_table.columns.size() << " colums" << endl;

    // Encrypt PlainTable
    CipherTable client_cipher_table;
    TFHESecretKey sk;
    encrypt_table(client_cipher_table, client_plain_table, sk);
    // cout << "--------test cipher table (name): " << client_cipher_table.columns[2].column_name << endl;
    // cout << "--------test cipher table (bits): " << client_cipher_table.columns[2].plain_bits << endl;
    // cout << "--------test cipher table (size): " << client_cipher_table.columns[2].data.size() << " rows, "
    //                                              << client_cipher_table.columns.size() << " colums" << endl;
    // cout << "encrypt_table---done" << endl;

    // Send the plain intersection and CipherTable to the server
    boost::asio::io_context io_context;
    boost::system::error_code ec;
    std::string serverIp = "127.0.0.1";
    tcp::socket socket1(io_context);
    int serverPort1 = 12345;
    tcp::socket socket2(io_context);
    int serverPort2 = 12346;
    
    socket1.connect(tcp::endpoint(boost::asio::ip::address::from_string(serverIp), serverPort1),ec); 
    socket2.connect(tcp::endpoint(boost::asio::ip::address::from_string(serverIp), serverPort2),ec); 
    if (ec)
    {
        std::cerr << "Failed to connect to server: " << ec.message() << std::endl;
    }
    else
    {
        send_csv_file_to_server(socket1, intersection_csv);
        cout << "send_csv_file_to_server---done" << endl;
        
        send_cipher_columns_to_server(socket2, client_cipher_table.columns);

        // send_cipher_table_to_server(socket2, client_cipher_table);
        // cout << "send_cipher_table_to_server---done" << endl;

    }

    return 0;
}



