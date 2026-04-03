#include "seal/seal.h"
#include "../thirdparty/HE3DB/thirdparty/SEAL/native/examples/examples.h"
/*
	详细说明见SEAL/native/example/5_ckks_basics.cpp
*/
#include <vector>
using namespace std;
using namespace seal;
#define N 3
//本例的目的是计算x，y，z的乘积

int main(){
	//客户端的视角： 要进行计算的数据
	vector<double> x, y, z;
		x = { 1.0, 2.0, 3.0 };
		y = { 2.0, 3.0, 4.0 };
		z = { 3.0, 4.0, 5.0 };

	//构建参数容器 parms
	EncryptionParameters parms(scheme_type::ckks);
	/*CKKS有三个重要参数：
	1.poly_module_degree(多项式模数)
	2.coeff_modulus（参数模数）  素数的数量限制了可以进行的重缩放次数，从而限制了计算的乘法深度。
	3.scale（规模）
	下一小节会详细解释*/

	size_t poly_modulus_degree = 16384;
	cout << "poly_modulus_degree: " << poly_modulus_degree << endl;
	/**
	 * 更大的系数模数意味着更大的噪声预算，因此可以执行更多的加密计算。
	 * 系数模数的总位长上限由poly_modulus_degree决定。
	 * +----------------------------------------------------+
        | poly_modulus_degree | max coeff_modulus bit-length |
        +---------------------+------------------------------+
        | 1024                | 27                           |
        | 2048                | 54                           |
        | 4096                | 109                          |
        | 8192                | 218                          |
        | 16384               | 438                          |
        | 32768               | 881                          |
        +---------------------+------------------------------+
	*/
	parms.set_poly_modulus_degree(poly_modulus_degree);
	parms.set_coeff_modulus(CoeffModulus::Create(poly_modulus_degree, { 60, 40, 40, 40, 40, 60 }));
	/**
	 * 选参数建议：
	 * (1) 选择一个60位的素数作为系数模数的第一个素数。这将为解密时提供最高的精度；
	 * (2) 选择另一个60位的素数作为系数模数的最后一个元素，因为这将被用作特殊素数，并且应与其他素数中的最大素数一样大（不参与缩放）；
	 * (3) 选择中间素数彼此接近，且接近下面的scale。
	 * 中间素数有几个，就能做几次缩放，也就是能做几次乘法。
	*/

	//选用2^40进行编码
	double scale = pow(2.0, 40);

	//用参数生成CKKS框架context
	SEALContext context(parms);

	//构建各模块
	//首先构建keygenerator，生成公钥、私钥和重线性化密钥
	KeyGenerator keygen(context);
	auto secret_key = keygen.secret_key();
	PublicKey public_key;
	keygen.create_public_key(public_key);
	RelinKeys relin_keys;
	keygen.create_relin_keys(relin_keys);

	//构建编码器，加密模块、运算器和解密模块
	//注意加密需要公钥pk；解密需要私钥sk；编码器需要scale
	Encryptor encryptor(context, public_key);
	Evaluator evaluator(context);
	Decryptor decryptor(context, secret_key);

	CKKSEncoder encoder(context);
	//对向量x、y、z进行编码
	Plaintext xp, yp, zp;
	encoder.encode(x, scale, xp);
	encoder.encode(y, scale, yp);
	encoder.encode(z, scale, zp);

	//对明文xp、yp、zp进行加密
	Ciphertext xc, yc, zc;
	encryptor.encrypt(xp, xc);
	encryptor.encrypt(yp, yc);
	encryptor.encrypt(zp, zc);

	/*对密文进行计算，要说明的原则是：
	1.加法可以连续运算，但乘法不能连续运算
	2.密文乘法后要进行relinearize操作
	3.执行乘法后要进行rescaling操作（即便是明密乘法）
	4.进行运算的密文必需执行过相同次数的rescaling（位于相同level）
	*/

	/**
	 * 加密的加法和减法要求输入的规模相同，并且加密参数（parms_id）也匹配。
	 * 如果运算数level不同，有以下方法改相同：
	 * （1）若scale差不多，可以硬改scale：x.scale() = pow(2.0, 40); 
	 * （2）乘1法。注意给1切合适的parms_id和scale；
	*/

	//基于上述原则进行运算

	//至此，客户端将pk、CKKS参数发送给服务器，服务器开始运算
	//服务器的视角：先设中间变量
	Ciphertext temp;
	Ciphertext result_c;
	//计算x*y，密文相乘，要进行relinearize和rescaling操作
	evaluator.multiply(xc,yc,temp);
	evaluator.relinearize_inplace(temp, relin_keys);
	evaluator.rescale_to_next_inplace(temp);

	//在计算x*y * z之前，z没有进行过rescaling操作，所以需要对z进行一次乘法和rescaling操作，目的是 make x*y and z at the same level
	Plaintext wt;
	encoder.encode(1.0, scale, wt);
	//我们可以查看框架中不同数据的层级：
	cout << "    + Modulus chain index for zc: "
	<< context.get_context_data(zc.parms_id())->chain_index() << endl;
	cout << "    + Modulus chain index for temp(x*y): "
	<< context.get_context_data(temp.parms_id())->chain_index() << endl;
	cout << "    + Modulus chain index for wt: "
	<< context.get_context_data(wt.parms_id())->chain_index() << endl;

	//执行乘法和rescaling操作：
		evaluator.multiply_plain_inplace(zc, wt);
		evaluator.rescale_to_next_inplace(zc);

	//再次查看zc的层级，可以发现zc与temp层级变得相同
	cout << "    + Modulus chain index for zc after zc*wt and rescaling: "
	<< context.get_context_data(zc.parms_id())->chain_index() << endl;

	//最后执行temp（x*y）* zc（z*1.0）
	evaluator.multiply_inplace(temp, zc);
	evaluator.relinearize_inplace(temp,relin_keys);
	evaluator.rescale_to_next(temp, result_c);

	//计算完毕，服务器把结果发回客户端

	//客户端进行解密和解码
	Plaintext result_p;
	decryptor.decrypt(result_c, result_p);

	//注意要解码到一个向量上
	vector<double> result;
	encoder.decode(result_p, result);

	//得到结果 
	//正确的话将输出：{6.000，24.000，60.000，...，0.000，0.000，0.000}
	cout << "结果是：" << endl;
	print_vector(result,3,3);
	// print_vector(result1,3,3);
	return 0;
}
