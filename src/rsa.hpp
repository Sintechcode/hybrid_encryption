#ifndef RSA_HPP
#define RSA_HPP

#include <boost/multiprecision/cpp_int.hpp>
using boost::multiprecision::cpp_int;

void generate_rsa_keys();

void rsa_encryption(cpp_int m);

cpp_int rsa_decryption();

#endif