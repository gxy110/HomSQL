#include "file_utils.h"

using namespace std;

#define SCALE_NUM 1 << 14

// 此文件中带socket的以后都转到networking类里去

// Get plain table corresponding to the intersection with given column_name
void find_intersection_table(const string &intersection_csv, const string &target_csv, const string &output_csv, const string &column_name)
{
    ifstream intersection_file(intersection_csv), target_file(target_csv);
    ofstream output_file(output_csv);
    string line, value;

    // Check if the files are opened successfully
    if (!intersection_file.is_open() || !target_file.is_open() || !output_file.is_open())
    {
        cout << "Error opening file!" << endl;
        return;
    }

    // Read the intersection_csv file and store the data in a vector
    vector<string> intersection_data;
    while (getline(intersection_file, line))
    {
        intersection_data.push_back(line);
    }

    // Read the first line of target_csv to find the index of the target column
    getline(target_file, line);
    vector<string> column_names;
    stringstream ss(line);
    int target_index = -1;
    // Columns should be devided by ','
    for (int i = 0; getline(ss, value, ','); ++i)
    {
        column_names.push_back(value);
        if (value == column_name)
        {
            target_index = i;
        }
    }

    // Write the first line (column names) to output_csv
    output_file << line << endl;

    // Read the rest of target_csv and write the matching rows to output_csv
    while (getline(target_file, line))
    {
        stringstream ss(line);
        for (int i = 0; getline(ss, value, ','); ++i)
        {
            if (i == target_index && find(intersection_data.begin(), intersection_data.end(), value) != intersection_data.end())
            {
                output_file << line << endl;
                break;
            }
        }
    }

    // Close the files
    intersection_file.close();
    target_file.close();
    output_file.close();
}

// Convert a csv file to PlainTable
void csv_to_plain_table(const string &csv_path, PlainTable &table, const string& table_name)
{
    ifstream file(csv_path);
    string line;
    vector<string> column_names;
    table.table_name = table_name;

    // Read the first line to get column names
    if (getline(file, line))
    {
        stringstream ss(line);
        string column_name;
        while (getline(ss, column_name, ','))
        {
            column_names.push_back(column_name);
            PlainColumn column;
            column.column_name = column_name;
            table.columns.push_back(column);
        }
    }

    // Read the rest of the lines to get data
    while (getline(file, line))
    {
        stringstream ss(line);
        string cell;
        int col_idx = 0;
        while (getline(ss, cell, ','))
        {
            uint64_t value = stoull(cell); // Assuming that data in the csv file is integer.
            table.columns[col_idx].data.push_back(value);
            col_idx++;
        }
    }

    // Get plain_bits of each column
    for (auto &column : table.columns)
    {
        uint64_t max_value = 0;
        for (const auto &value : column.data)
        {
            if (value > max_value)
            {
                max_value = value;
            }
        }
        column.plain_bits = 0;
        while (max_value != 0)
        {
            max_value >>= 1;
            column.plain_bits++;
        }
    }
}

// Convert CipherTable to JSON
void cipher_table_to_json(const CipherTable &cipher_table, json &output_json)
{
    output_json = json::object();
    output_json["table_name"] = cipher_table.table_name; 
    output_json["columns"] = json::array();
    for (const CipherColumn &column : cipher_table.columns)
    {
        json jsonColumn;
        jsonColumn["column_name"] = column.column_name;
        jsonColumn["plain_bits"] = column.plain_bits;
        jsonColumn["data"] = column.data;
        output_json.push_back(jsonColumn);
    }
}

void send_cipher_table_to_server(tcp::socket& socket, const CipherTable &cipher_table)
{
    // Convert CipherTable to JSON
    json jsonCipherTable;
    cipher_table_to_json(cipher_table, jsonCipherTable);

    // Send JSON data to the server
    std::string jsonStr = jsonCipherTable.dump();
    boost::asio::write(socket, boost::asio::buffer(jsonStr));
}

void send_cipher_columns_to_server(tcp::socket& socket, const std::vector<CipherColumn> &cipher_columns) 
{
    int num_columns = cipher_columns.size();
    
    // 发送要发送的CipherColumn数量
    boost::asio::write(socket, boost::asio::buffer(&num_columns, sizeof(int)));
    std::cout << "num_columns: " << num_columns << endl;
    
    for (const CipherColumn &cipher_column : cipher_columns) {
        // 发送单个CipherColumn JSON
        json json_data;
        // 填充json_data与cipher_column的代码
        cipher_column_to_json(cipher_column, json_data);
        std::string json_str = json_data.dump();
        int json_size = json_str.size();
        std::cout << "json size: " << json_size << endl;
        //std::cout << "json data: " << json_str << endl;
        
        // 发送JSON数据大小
        boost::asio::write(socket, boost::asio::buffer(&json_size, sizeof(int)));
        
        // 发送JSON数据本身
        boost::asio::write(socket, boost::asio::buffer(json_str.c_str(), json_size));
        
        // 等待服务器的确认标志
        // std::cout << "Waiting for confirmation........" << endl;
        // char confirmation;
        // boost::asio::read(socket, boost::asio::buffer(&confirmation, 1));
    }
}

// Convert CipherColumn to JSON
void cipher_column_to_json(const CipherColumn &cipher_column, json &output_json)
{
    output_json["column_name"] = cipher_column.column_name;
    output_json["plain_bits"] = cipher_column.plain_bits;
    output_json["data"] = cipher_column.data;
}


// Convert JSON to CipherTable
void json_to_cipher_table(CipherTable &cipher_table, const json &input_json)
{
    if (input_json.is_object())
    {
        if (input_json.contains("table_name"))
        {
            cipher_table.table_name = input_json["table_name"];
        }

        if (input_json.contains("columns") && input_json["columns"].is_array())
        {
            for (const auto &jsonColumn : input_json["columns"])
            {
                CipherColumn column;
                if (jsonColumn.contains("column_name"))
                {
                    column.column_name = jsonColumn["column_name"];
                }
                if (jsonColumn.contains("plain_bits"))
                {
                    column.plain_bits = jsonColumn["plain_bits"];
                }
                if (jsonColumn.contains("data"))
                {
                    column.data = jsonColumn["data"].get<std::vector<TLWELvl2>>();
                }
                cipher_table.columns.push_back(column);
            }
        }
    }
}


// Convert JSON to CipherColumn
void json_to_cipher_column(CipherColumn &cipher_column, const json &input_json)
{
    if (input_json.contains("column_name"))
    {
        cipher_column.column_name = input_json["column_name"];
    }
    if (input_json.contains("plain_bits"))
    {
        cipher_column.plain_bits = input_json["plain_bits"];
    }
    if (input_json.contains("data"))
    {
        cipher_column.data = input_json["data"].get<std::vector<TLWELvl2>>();
    }
}

void receive_cipher_table_from_client(tcp::socket& socket, CipherTable &cipher_table)
{
    try {
        boost::asio::streambuf buffer;
        boost::asio::read(socket, buffer);

        std::string jsonStr(boost::asio::buffers_begin(buffer.data()), boost::asio::buffers_begin(buffer.data()) + buffer.size());

        // Parse JSON data into CipherTable
        json jsonCipherTable = json::parse(jsonStr);
        json_to_cipher_table(cipher_table, jsonCipherTable);

        // Handle the received CipherTable
        std::cout << "Received CipherTable: " << cipher_table.table_name <<std::endl;
        for (const auto &column : cipher_table.columns)
        {
            std::cout << "Column Name: " << column.column_name << std::endl;
        }
    } catch (const boost::system::system_error& error) {
        std::cerr << "Error in read: " << error.what() << std::endl;
    }
}

void receive_cipher_columns_from_client(tcp::socket& socket, std::vector<CipherColumn> &cipher_columns) 
{
    int num_columns;
    
    // 接收要接收的CipherColumn数量
    boost::system::error_code ec;
    boost::asio::read(socket, boost::asio::buffer(&num_columns, sizeof(int)), ec);
    if (ec)
    {
        std::cerr << "Error in read num_columns: " << ec.message() << std::endl;
    }else{
        std::cout << "num_columns: " << num_columns << endl;
    }

    for (int i = 0; i < num_columns; ++i) {
        // 接收JSON数据大小
        int json_size;
        boost::asio::read(socket, boost::asio::buffer(&json_size, sizeof(int)));
        std::cout << "json size: " << json_size << endl;

        // 接收JSON数据本身
        std::vector<char> json_buffer(json_size);
        boost::asio::read(socket, boost::asio::buffer(json_buffer));
        std::string json_str(json_buffer.begin(), json_buffer.end());
        //std::cout << "json data: " << json_str << endl;
        
        // 创建并填充CipherColumn
        CipherColumn cipher_column;
        json json_data = json::parse(json_str);
        json_to_cipher_column(cipher_column, json_data);
        cipher_columns.push_back(cipher_column);
        
        // 发送确认标志给客户端
        // std::cout << "Sending confirmation....." << endl;
        // char confirmation = 'A'; 
        // boost::asio::write(socket, boost::asio::buffer(&confirmation, 1));
    }
}

void check_file(const string &file_name)
{
    struct stat buffer;

    if (!stat(file_name.c_str(), &buffer) == 0)
    {
        cout << "File `" << file_name << "` does not exist" << endl;
        throw logic_error("file does not exist");
    }
}

PlainTable get_intersection_plain_table()
{
    cout << "Get plain table corresponding to the intersection:" << endl;

    string intersection_csv;
    cout << "Input the path of intersection_csv: ";
    //cin >> intersection_csv;
    cout << endl;
    intersection_csv = "../../test/data/csv/received_plain_intersection.csv";
    check_file(intersection_csv);

    string origin_csv;
    cout << "Input the path of origin_csv: ";
    //cin >> origin_csv;
    cout << endl;
    origin_csv = "../../test/data/csv/server_500.csv";
    check_file(origin_csv);

    string output_csv;
    cout << "Input the path of output_csv: ";
    //cin >> output_csv;
    cout << endl;
    output_csv = "../../test/data/csv/server_output.csv";
    check_file(output_csv);

    string col_name;
    cout << "Input the name of common column: ";
    //cin >> col_name;
    cout << endl;
    col_name = "id";

    string table_name;
    cout << "Input the name of plain table: ";
    //cin >> table_name;
    cout << endl;
    table_name = "server_table";

    find_intersection_table(intersection_csv, origin_csv, output_csv, col_name);
    cout << "find_intersection_table---done" << endl;

    // PlainTable plain_table;
    PlainTable plain_table;
    csv_to_plain_table(output_csv, plain_table, table_name);
    cout << "csv_to_plain_table---done" << endl;
    return plain_table;
}

void send_csv_file_to_server(tcp::socket& socket, const std::string &csvFilePath)
{
    try
    {
        // if(socket.is_open()){
        //     std::cout << "Successfully connect to server." << std::endl;
        // }
        std::ifstream csv_file(csvFilePath);
        if (!csv_file.is_open())
        {
            std::cerr << "Failed to open CSV file." << std::endl;
            return;
        }
        std::string csv_data((std::istreambuf_iterator<char>(csv_file)), std::istreambuf_iterator<char>());
        //std::cout << "CSV data read from file: " << std::endl << csv_data << std::endl;
        boost::asio::write(socket, boost::asio::buffer(csv_data));
        std::cout << "CSV data has been sent to server." << std::endl;     
    }
    catch (std::exception &e)
    {
        std::cerr << "Error in send csv: " << e.what() << std::endl;
    }
}

void receive_csv_file_from_client(tcp::socket& socket, const std::string &outputFilePath)
{
    try
    {
        boost::asio::streambuf buffer;
        boost::system::error_code ec2;
        size_t bytes_transferred;

        if (socket.is_open()) {
            bytes_transferred = boost::asio::read(socket, buffer, ec2);
        if (ec2) {
            std::cerr << "Error during read: " << ec2.message() << std::endl;
            std::cout << "bytes transferred: " << bytes_transferred << std::endl;
        } else {
            std::cout << "Bytes transferred: " << bytes_transferred << std::endl;
        }
        } else {
            std::cerr << "Socket is not open. Cannot read data." << std::endl;
        }

        // Receive CSV data from client
        
        std::string csv_data;
        
        if (bytes_transferred > 0) {
            csv_data = std::string(boost::asio::buffer_cast<const char *>(buffer.data()), bytes_transferred);
            //std::cout << "CSV data read from client: " << std::endl << csv_data << std::endl;
        } else {
            std::cerr << "No data received from client." << std::endl;
            return;
        }

        std::ofstream csv_file(outputFilePath);
        if (!csv_file.is_open())
        {
            std::cerr << "Failed to create CSV file." << std::endl;
            return;
        }

        csv_file << csv_data;
        csv_file.close();

        std::cout << "CSV data has been received and saved to " << outputFilePath << std::endl;
    }
        
    catch (std::exception &e)
    {
        std::cerr << "Error in read csv: " << e.what() << std::endl;
    }
}

// Convert JoinedTable to JSON
void joined_table_to_json(const JoinedTable &joined_table, const std::string &output_json_path)
{
    json output_json = json::object();  

    output_json["table_name"] = joined_table.table_name; 

    // 添加 PlainColumn 到 JSON
    json server_plain_columns = json::array();
    for (const PlainColumn &column : joined_table.server_plain_table.columns)
    {
        json jsonColumn;
        jsonColumn["column_name"] = column.column_name;
        jsonColumn["plain_bits"] = column.plain_bits;
        jsonColumn["data"] = column.data;
        server_plain_columns.push_back(jsonColumn);
    }
    output_json["server_plain_table"] = server_plain_columns;

    // 添加 CipherColumn 到 JSON
    json client_cipher_columns = json::array();
    for (const CipherColumn &column : joined_table.client_cipher_table.columns)
    {
        json jsonColumn;
        jsonColumn["column_name"] = column.column_name;
        jsonColumn["plain_bits"] = column.plain_bits;
        jsonColumn["data"] = column.data;
        client_cipher_columns.push_back(jsonColumn);
    }
    output_json["client_cipher_table"] = client_cipher_columns;

    std::ofstream outputFile(output_json_path);
    outputFile << output_json.dump(4);
    outputFile.close();
}


bool containsAlphabet(const std::string& str) {
    for (char c : str) {
        if (std::isalpha(static_cast<unsigned char>(c))) {
            return true;
        }
    }
    return false;
}

// 从CSV文件中读取指定列的数据
std::vector<std::string> readCsvColumn(const std::string& filename, int columnNumber) {
    std::vector<std::string> columnData;

    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return columnData;
    }

    std::string line;
    std::getline(file, line);  // 读取第一行，包含列名

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string data;
        int currentColumn = 0;

        while (std::getline(iss, data, ',')) {
            if (currentColumn == columnNumber) {
                columnData.push_back(data);
                break;  // 已经找到所需列的数据，可以终止内部循环
            }
            currentColumn++;
        }
    }

    file.close();
    return columnData;
}

// 将 vector<string> 转换为 vector<double>
std::vector<double> convertToDouble(const std::vector<std::string>& input) {
    std::vector<double> result;
    for (const auto& str : input) {
        try {
            double value = std::stod(str);
            result.push_back(value);
        } catch (const std::invalid_argument& e) {
            // 处理转换失败的情况
            std::cerr << "Error converting string to double: " << e.what() << std::endl;
        }
    }
    return result;
}

// 将 vector<string> 转换为 vector<uint64_t>
std::vector<uint64_t> convertToUint64(const std::vector<std::string>& input) {
    std::vector<uint64_t> result;
    for (const auto& str : input) {
        try {
            uint64_t value = std::stoull(str);
            result.push_back(value);
        } catch (const std::invalid_argument& e) {
            // 处理转换失败的情况
            std::cerr << "Error converting string to uint64_t: " << e.what() << std::endl;
        }
    }
    return result;
}

void extractColumn(const std::string& inputFilePath, const std::string& outputFilePath, const std::string& targetColumn) {
    std::ifstream inputFile(inputFilePath);
    if (!inputFile.is_open()) {
        std::cerr << "Error opening input CSV file: " << inputFilePath << std::endl;
        return;
    }

    std::ofstream outputFile(outputFilePath, std::ios::out | std::ios::trunc); // 使用覆盖模式，如果文件存在则覆盖
    if (!outputFile.is_open()) {
        std::cerr << "Error opening output CSV file: " << outputFilePath << std::endl;
        inputFile.close();
        return;
    }

    std::string line;
    getline(inputFile, line);  // Read the header line

    // Find the target column index
    std::istringstream headerStream(line);
    std::vector<std::string> headers;
    std::string header;
    while (getline(headerStream, header, ',')) {
        headers.push_back(header);
    }

    auto it = std::find(headers.begin(), headers.end(), targetColumn);
    if (it == headers.end()) {
        std::cerr << "Target column not found: " << targetColumn << std::endl;
        inputFile.close();
        outputFile.close();
        return;
    }

    size_t targetIndex = std::distance(headers.begin(), it);

    // Process the remaining lines
    while (getline(inputFile, line)) {
        std::istringstream lineStream(line);
        std::vector<std::string> columns;
        std::string column;
        size_t currentIndex = 0;

        // Extract the target column value
        while (getline(lineStream, column, ',')) {
            if (currentIndex == targetIndex) {
                outputFile << column << std::endl;  // 一行存一个数据，不要逗号
                break;
            }
            currentIndex++;
        }
    }

    // Close the files
    inputFile.close();
    outputFile.close();

    //std::cout << "Extraction complete. Output saved to: " << outputFilePath << std::endl;
}