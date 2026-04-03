#include "data_structure.h"
#include <tfhe++.hpp>

using namespace std;

using TFHESecretKey = TFHEpp::SecretKey;

// The client encrypts a plain table
void encrypt_table(CipherTable &cipher_table, PlainTable &plain_table, TFHESecretKey &sk);