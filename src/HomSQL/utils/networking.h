#pragma once

#include <cstdint>
#include <cstdlib>
#include <vector>
#include <fstream> 
#include <boost/asio.hpp>
#include "seal/seal.h"

using namespace std;
using namespace boost::asio;
using namespace seal;

// ASCII
const uint64_t NET_MAGIC_HELLO = 0x5052495643415453ull; // 'PRIVCATS'
const uint32_t NET_MAGIC_VECTOR_UINT64 = 0x76756938ul; // 'vui8'
const uint32_t NET_MAGIC_VECTOR_UINT32 = 0x76756934ul; // 'vui4'
const uint32_t NET_MAGIC_CIPHERTEXT = 0x63697074ul; // 'cipt'
const uint32_t NET_MAGIC_VECTOR_CIPHERTEXT = 0x76636970ul; // 'vcip'
const uint32_t NET_MAGIC_RELIN_KEYS = 0x72656c6eul; // 'reln'
const uint32_t NET_MAGIC_VECTOR_STRING = 0x76737472ul; // 'vstr'
const uint32_t NET_MAGIC_HAS_JOIN = 0x6a6f696eul; // 'join'
const uint32_t NET_MAGIC_TRANS_INTERSECTION = 0x696e7465ul; // 'inte'
const uint32_t NET_MAGIC_NO_JOIN = 0x6e6f6a6ful; // 'nojo'
const uint32_t NET_MAGIC_RUN_APSI = 0x61707369ul; // 'apsi'
const uint32_t NET_MAGIC_STOP_APSI = 0x73746f70ul; // 'stop'

class Networking
{
public:
    Networking(ip::tcp::socket &socket);

    uint32_t read_uint32();
    void write_uint32(uint32_t value);

    uint64_t read_uint64();
    void write_uint64(uint64_t value);

    void read_hello();
    void write_hello();

    void read_uint64s(vector<uint64_t> &values);
    void write_uint64s(vector<uint64_t> &values);

    void read_uint32s(vector<uint32_t> &values);
    void write_uint32s(vector<uint32_t> &values);

    void save_relin_keys(std::string &file_name, RelinKeys &relin_keys);
    void load_relin_keys(std::string &file_name, RelinKeys &relin_keys, SEALContext &context);

    void save_ckks_ciphertext(std::string &file_name, Ciphertext &ciphertext);
    void load_ckks_ciphertext(std::string &file_name, Ciphertext &ciphertext, SEALContext &context);

    void save_ckks_ciphertexts(std::string &file_path, vector<Ciphertext> &ciphertexts, vector<string> &column_names);
    void load_ckks_ciphertexts(std::string &file_path, vector<Ciphertext> &ciphertexts, vector<string> &column_names, SEALContext &context);

    void save_vector(std::string& file_name, const std::vector<std::string>& data);
    std::vector<std::string> load_vector(std::string& file_name);

    void scp_transfer_directory(const std::string& ssh_private_key_path, 
                                const std::string& from_path, const std::string& to_path, 
                                const std::string& user_name, const std::string& ip_address);
    void scp_transfer_file(const std::string& ssh_private_key_path, 
                           const std::string& from_path, const std::string& to_path, 
                           const std::string& user_name, const std::string& ip_address);

    void send_string(const std::string& str);
    std::string receive_string();

private:
    ip::tcp::socket &socket;
};
