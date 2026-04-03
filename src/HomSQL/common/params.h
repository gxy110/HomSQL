#pragma once
#include "seal/seal.h"
#include <cassert>
using namespace seal;

// 参数先随便设置下，以后再想想怎么自动化适应吧
// 示例详见ckks_test.cpp
class SQLParams
{
public:
    inline SQLParams(size_t poly_modulus_degree);
    double scale;
    inline SEALContext& context();

private:
    size_t poly_modulus_degree_;
    EncryptionParameters parms;
    SEALContext context_;
};

// 暂时默认16384，乘法深度7。一般来说够了，就是密文会大。
// 我觉得还需要写个SQL语句过滤类，一来将语句过滤成符合本系统要求的样子，二来看乘法深度做参数协商。
// coeff_modulus和scale应该也是用于初始化的参数，暂时先写死。
inline SQLParams::SQLParams(size_t poly_modulus_degree)
    : scale(pow(2.0, 40)),
      poly_modulus_degree_(poly_modulus_degree),
      parms(scheme_type::ckks),
      context_(parms)
{
    assert(poly_modulus_degree_ == 16384);

    parms.set_poly_modulus_degree(poly_modulus_degree_);
    parms.set_coeff_modulus(CoeffModulus::Create(poly_modulus_degree, { 60, 40, 40, 40, 40, 40, 40, 40, 60})); 
    SEALContext context(parms);
    context_ = context;  //这时候parms才设置好，得重新赋值下context_
}

inline SEALContext& SQLParams::context()
{
    return context_;
}
