#include <cassert>
#include <filesystem>
#include "networking.h"

namespace fs = std::filesystem;
Networking::Networking(ip::tcp::socket &socket)
    : socket(socket)
{}

uint32_t Networking::read_uint32() {
    uint8_t bytes[4];
    auto transferred = read(socket, boost::asio::buffer(&bytes, 4));
    assert(transferred == 4);
    return (((uint32_t) bytes[3])
            | ((uint32_t) bytes[2] << 8)
            | ((uint32_t) bytes[1] << 16)
            | ((uint32_t) bytes[0] << 24));  
}

void Networking::write_uint32(uint32_t value) {
    uint8_t bytes[4];
    bytes[0] = value >> 24;
    bytes[1] = (value >> 16) & 0xFF;
    bytes[2] = (value >> 8) & 0xFF;
    bytes[3] = (value) & 0xFF;
    auto transferred = write(socket, boost::asio::buffer(&bytes, 4));
    assert(transferred == 4);
}

uint64_t Networking::read_uint64() {
    uint64_t high = read_uint32();
    uint64_t low = read_uint32();
    return (high << 32) | low;
}

void Networking::write_uint64(uint64_t value) {
    write_uint32(value >> 32);
    write_uint32(value & 0xFFFFFFFFull);
}

void Networking::read_hello() {
    assert(read_uint64() == NET_MAGIC_HELLO);
}

void Networking::write_hello() {
    write_uint64(NET_MAGIC_HELLO);
}

void Networking::read_uint32s(vector<uint32_t> &values) {
    assert(read_uint32() == NET_MAGIC_VECTOR_UINT32);
    uint32_t length = read_uint32();
    values.resize(length);
    for (size_t i = 0; i < length; i++) {
        values[i] = read_uint64();
    }
}

void Networking::write_uint32s(vector<uint32_t> &values) {
    write_uint32(NET_MAGIC_VECTOR_UINT32);
    write_uint32(values.size());
    for (size_t i = 0; i < values.size(); i++) {
        write_uint32(values[i]);
    }
}

void Networking::read_uint64s(vector<uint64_t> &values) {
    assert(read_uint32() == NET_MAGIC_VECTOR_UINT64);
    uint32_t length = read_uint32();
    values.resize(length);
    for (size_t i = 0; i < length; i++) {
        values[i] = read_uint64();
    }
}

void Networking::write_uint64s(vector<uint64_t> &values) {
    write_uint32(NET_MAGIC_VECTOR_UINT64);
    write_uint32(values.size());
    for (size_t i = 0; i < values.size(); i++) {
        write_uint64(values[i]);
    }
}

void Networking::save_relin_keys(std::string &file_name, RelinKeys &relin_keys){
    ofstream ct;
    ct.open(file_name, ios::binary);
    relin_keys.save(ct);
    ct.close();
    //cout << "save relin keys successfully!" << endl;
}

void Networking::load_relin_keys(std::string &file_name, RelinKeys &relin_keys, SEALContext &context){
    assert(read_uint32() == NET_MAGIC_RELIN_KEYS);
    ifstream ct; 
    ct.open(file_name, ios::binary);
    relin_keys.load(context, ct);
    ct.close();
    //cout << "load relin keys successfully!" << endl;
}

void Networking::save_ckks_ciphertext(std::string &file_name, Ciphertext &ciphertext){
    ofstream ct;
    ct.open(file_name, ios::binary);
    ciphertext.save(ct);
    ct.close();
    //cout << "save ciphertext successfully!" << endl;
}

void Networking::load_ckks_ciphertext(std::string &file_name, Ciphertext &ciphertext, SEALContext &context){
    ifstream ct;
    ct.open(file_name, ios::binary);
    ciphertext.load(context, ct);
    ct.close();
    //cout << "load ciphertext successfully!" << endl;
}

/*
    params: file_path(a directory path), 
            ciphertexts(ckks ciphertexts), 
            column_names(plain names of columns)
*/
void Networking::save_ckks_ciphertexts(std::string &file_path, vector<Ciphertext> &ciphertexts, vector<string> &column_names){
    for(int i = 0; i < ciphertexts.size(); i++){
        std::string file_name = file_path + "/" + column_names[i] + ".bin";
        save_ckks_ciphertext(file_name, ciphertexts[i]);
    }
}

// 注意调这个函数之前通信先发一下colums数量，resize下vector大小
void Networking::load_ckks_ciphertexts(std::string &file_path, vector<Ciphertext> &ciphertexts, vector<string> &column_names, SEALContext &context){
    assert(read_uint32() == NET_MAGIC_VECTOR_CIPHERTEXT);
    for(int i = 0; i < ciphertexts.size(); i++){
        std::string file_name = file_path + "/" + column_names[i] + ".bin";
        load_ckks_ciphertext(file_name, ciphertexts[i], context);
    }
}

void Networking::save_vector(std::string& file_name, const std::vector<std::string>& data) {
    std::ofstream file_stream(file_name, std::ios::binary);
    if (file_stream.is_open()) {
        size_t size = data.size();
        file_stream.write(reinterpret_cast<const char*>(&size), sizeof(size));

        for (const auto& str : data) {
            size_t str_size = str.size();
            file_stream.write(reinterpret_cast<const char*>(&str_size), sizeof(str_size));
            file_stream.write(str.c_str(), str_size);
        }
        file_stream.close();
        //std::cout << "Save vector successfully!" << std::endl;
    } else {
        std::cerr << "Unable to open file for writing: " << file_name << std::endl;
    }
}

std::vector<std::string> Networking::load_vector(std::string& file_name) {
    assert(read_uint32() == NET_MAGIC_VECTOR_STRING);
    std::vector<std::string> loaded_vector;

    std::ifstream file_stream(file_name, std::ios::binary);
    if (file_stream.is_open()) {
        size_t size;
        file_stream.read(reinterpret_cast<char*>(&size), sizeof(size));

        for (size_t i = 0; i < size; ++i) {
            size_t str_size;
            file_stream.read(reinterpret_cast<char*>(&str_size), sizeof(str_size));

            std::string str;
            str.resize(str_size);
            file_stream.read(&str[0], str_size);

            loaded_vector.push_back(str);
        }
        file_stream.close();
        //std::cout << "Load vector successfully!" << std::endl;
    } else {
        std::cerr << "Unable to open file for reading: " << file_name << std::endl;
    }

    return loaded_vector;
}
void Networking::scp_transfer_directory(const std::string& ssh_private_key_path, 
                                        const std::string& from_path, const std::string& to_path, 
                                        const std::string& user_name, const std::string& ip_address) {
    for (const auto& entry : fs::directory_iterator(from_path)) {
        if (entry.is_regular_file()) {
            std::string file_scp_command = "scp -i " + ssh_private_key_path + " " + entry.path().string() + " " + user_name + "@" + ip_address + ":" + to_path;
            
            int result = std::system(file_scp_command.c_str());

            if (result == 0) {
                //std::cout << "Transfer file " << entry.path().filename() << " successfully." << std::endl;
            } else {
                std::cerr << "Transfer file " << entry.path().filename() << " failed." << std::endl;
            }
        }
    }

    // std::cout << "Transfer directory successfully." << std::endl;
}

void Networking::scp_transfer_file(const std::string& ssh_private_key_path, 
                                   const std::string& from_path, const std::string& to_path, 
                                   const std::string& user_name, const std::string& ip_address){
    std::string scpCommand = "scp -i " + ssh_private_key_path + " " + from_path + " " + user_name + "@" + ip_address + ":" + to_path;
    //std::cout << scpCommand << std::endl;
    int result = std::system(scpCommand.c_str());
    if (result == 0) {
        //std::cout << "Transfer file successfully." << std::endl;
    } else {
        std::cerr << "Transfer file failed." << std::endl;
    }
}

void Networking::send_string(const std::string& str){
    int str_size = str.size();
    boost::asio::write(socket, boost::asio::buffer(&str_size, sizeof(int)));
    size_t bytes_transferred = boost::asio::write(socket, boost::asio::buffer(str.c_str(), str_size));
    if (bytes_transferred != str.size()) {
        cout << "Error sending string" << endl;
    } else {
        //cout << "Sent: " << str << endl;
    }
}

std::string Networking::receive_string(){
    int str_size;
    boost::asio::read(socket, boost::asio::buffer(&str_size, sizeof(int)));
    std::vector<char> read_buffer(str_size);
    boost::asio::read(socket, boost::asio::buffer(read_buffer));
    std::string str(read_buffer.begin(), read_buffer.end());
    //cout << "Received: " << str << endl;
    return str;
}