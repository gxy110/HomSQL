#include "HomSQL/server/apsi_server.h"
#include "HomSQL/server/sql_server.h"
#include "HomSQL/utils/data_structure.h"
#include "HomSQL/utils/file_utils.h"

using namespace std;
//本inner join测试默认在合表完成后，已经得到../../test/data/csv/received_plain_intersection.csv后进行
//实际上可以客户端不应该把交集明文发给服务端，本测试其实可以不管，前期没有考虑下面这种方法：
//客户端可把交集加密成tlwe密文发过去，服务器对每个密文跟自己这列（求交主键列）上全部的明文数据做明密比较（where），
//每行的比较都可以得到一个密文形态的[0]或[1]（随机化加密不可区分，1说明比较正确，这行数据属于交集），
//服务器用这行的密文比较结果乘以明文（得到的是密文[0]或者密态数据（因为乘以[1]））（注意这里整行所有数据都乘以[0]或[1]，此时服务器本次业务中持有的数据也是全密文的），
//服务器再将这一列上述所有行的密文相加，就能得到一行密文，
//由于一次比较中只有一行比较结果是[1]（认为主键列无重复），
//因此最后得到的这行密文就是where比较中交集对应的那行
//总结来说，有多少个交集，就做多少次明密where，
//虽然计算量很大，但是保护了交集的隐私，服务器无从得知接下来自己具体在哪些行上做sql。

JoinedTable create_inner_join_table_test(PlainTable &server_plain_table, CipherTable &client_cipher_table, std::string &table_name)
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

int main()
{
    // Implement APSI
    //start_server();  // start_server() should be executed in an independent bash.

    // Connect to the client
    boost::asio::io_context io_context;
    boost::system::error_code ec1;
    tcp::acceptor acceptor1(io_context, tcp::endpoint(tcp::v4(), 12345));
    tcp::socket socket1(io_context);
    acceptor1.accept(socket1, ec1);
    boost::system::error_code ec2;
    tcp::acceptor acceptor2(io_context, tcp::endpoint(tcp::v4(), 12346));
    tcp::socket socket2(io_context);
    acceptor2.accept(socket2, ec2);
    if (ec1)
    {
        std::cerr << "Failed to connect to client (1): " << ec1.message() << std::endl;
    }
    else if(ec2)
    {
        std::cerr << "Failed to connect to client (2): " << ec2.message() << std::endl;
    }
    else
    {
        // Receive the plain intersection from the client
        receive_csv_file_from_client(socket1, "../../test/data/csv/received_plain_intersection.csv");

        // Receive CipherTable from the client
        CipherTable client_cipher_table;
        receive_cipher_columns_from_client(socket2, client_cipher_table.columns);
        //receive_cipher_table_from_client(socket2, client_cipher_table);

         // Get PlainTable corresponding to the intersection
        PlainTable server_plain_table;
        server_plain_table = get_intersection_plain_table();
        std::cout << "get_intersection_plain_table---done" << std::endl;

        // Create INNER JOIN table
        JoinedTable inner_join_table;
        std::string table_name = "joined_table";
        inner_join_table = create_inner_join_table_test(server_plain_table, client_cipher_table, table_name);

        // Print table information for test
        std::cout << "col_names of PlainTable: ";
        for (auto &column : inner_join_table.server_plain_table.columns)
        {
            std::cout << column.column_name << ", ";
        }
        std::cout << endl;

        std::cout << "col_names of CipherTable: ";
        for (auto &column : inner_join_table.client_cipher_table.columns)
        {
            std::cout << column.column_name << ", ";
        }
        std::cout << endl;

        uint32_t c_rows = inner_join_table.client_cipher_table.getRowCountOfTable();
        uint32_t s_rows = inner_join_table.server_plain_table.getRowCountOfTable();
        uint32_t c_cols = inner_join_table.client_cipher_table.getColumnCountOfTable();
        uint32_t s_cols = inner_join_table.server_plain_table.getColumnCountOfTable();

        std::cout << "PlainTable has  " << s_rows << "rows." << endl;
        std::cout << "CipherTable has " << c_rows << "rows." << endl;

        std::cout << "The size of joined table is " << s_rows << " rows and " << c_cols + s_cols << " columns." << endl;

        std::string output_json_path = "../../test/data/joined_table.json";
        joined_table_to_json(inner_join_table, output_json_path);
    }
    return 0;
}




