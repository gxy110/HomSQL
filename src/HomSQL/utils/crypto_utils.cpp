#include "crypto_utils.h"
#include "data_structure.h"
#include <limits>
#include "HEDB/comparison/tfhepp_utils.h"
#include "seal/seal.h"
using namespace std;
using namespace seal;

void encrypt_table(CipherTable &cipher_table, PlainTable &plain_table, TFHESecretKey &sk)
{
    uint32_t row_size = plain_table.getRowCountOfTable();
    uint32_t col_size = plain_table.getColumnCountOfTable();

    cipher_table.table_name = plain_table.table_name;

    for (size_t col_idx = 0; col_idx < col_size; col_idx++)
    {
        uint32_t key_bits = plain_table.columns[col_idx].plain_bits;
        uint32_t key_scale_bits = std::numeric_limits<Lvl2::T>::digits - key_bits - 1;

        CipherColumn cipher_column;
        cipher_column.column_name = plain_table.columns[col_idx].column_name;
        cipher_column.plain_bits = plain_table.columns[col_idx].plain_bits;

        for (size_t row_idx = 0; row_idx < row_size; row_idx++)
        {
            uint64_t plain_data = plain_table.columns[col_idx].data[row_idx];
            TLWELvl2 cipher_data = TFHEpp::tlweSymInt32Encrypt<Lvl2>(plain_data, Lvl2::α, pow(2., key_scale_bits), sk.key.get<Lvl2>());
            cipher_column.data.push_back(cipher_data);
        }

        cipher_table.columns.push_back(cipher_column);
    }
}
