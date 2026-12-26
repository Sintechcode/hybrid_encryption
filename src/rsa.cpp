#include <iostream>
#include <random>
#include <boost/multiprecision/cpp_int.hpp>
#include <iomanip>
#include "rsa.hpp"
#include <array>
#include <sodium.h>
#include <boost/multiprecision/miller_rabin.hpp>
#include <boost/multiprecision/integer.hpp>
#include <tuple>
#include <nlohmann/json.hpp>
#include <fstream>
#include "formating.hpp"

using boost::multiprecision::cpp_int;

std::string test = "";

cpp_int modular_inverse(int a, cpp_int b) { // a * a^-1 = 1 (mod b)
    cpp_int r0 = a, r1 = b;
    cpp_int s0 = 1, s1 = 0;

    while (r1 != 0) {
        cpp_int q1 = r0 / r1; // coefficient of r_i (r_(i-1) // r_i)
        cpp_int r2 = r0 % r1; // remainder of r_i (r_(i-1) % r_i)
        cpp_int s2 = s0 - q1 * s1; // coefficient of a (r_i = s_i*a + t_i*b)

        r0 = r1;
        r1 = r2;
        s0 = s1;
        s1 = s2;
    }

    if (r0 != 1) {
        throw std::runtime_error("gcd != 1, reroll p and q");
    }

    cpp_int inverse = s0 % b;
    if (inverse < 0) {
        inverse += b;
    }
    return inverse;
}

cpp_int mod_pow(cpp_int n, cpp_int k, cpp_int m) { // modular exponentiation
    cpp_int result = 1;
    n %= m;

    while (k > 0) {
        if (k % 2 == 1) {
            result *= n;
            result %= m;
        }
        n *= n; 
        n %= m;
        k /= 2;
    }
    return result;
}

/* construct a callable RNG */
struct SodiumRng { // constructs a type
    using result_type = std::uint64_t; // standard alias for identefying output type

    static constexpr result_type min() noexcept { return 0; } // sets the min type value
    static constexpr result_type max() noexcept { return UINT64_MAX; } // sets the max type value

    result_type operator()() const { // defines a callable operation that takes no arguments and returns a result_type
        result_type value;
        randombytes_buf(&value, sizeof value);
        return value;
    }
};

cpp_int odd1024_candidate() { // generate number for primality test
    std::array<unsigned char, 128> bytes;
    randombytes_buf(bytes.data(), bytes.size());

    bytes[0] |= 0x80;
    bytes[127] |= 0x01;

    cpp_int rn = 0;
    for(unsigned char b : bytes) {
        rn = (rn << 8) | b;
    }
    return rn;
}

/* test and return probable prime */
cpp_int probable_prime1024() { // false positive rate: <= 2^-128
    SodiumRng rng; // create the random number generator used by miller_rabin_test
    constexpr unsigned trials = 64;
    cpp_int tests = 0;

    for (;;) { // infinet loop
        std::cout << "\r    [ " << ++tests << " ]" << std::flush;

        cpp_int candidate = odd1024_candidate();
        if (boost::multiprecision::miller_rabin_test(candidate, trials, rng)) {
            std::cout << " found probable prime\n";
            return candidate; // a false positive can go undetected and produce an invalid RSA key
        }
    }
}

std::tuple<cpp_int, cpp_int> prime_factors() { // return compatible prime factors
    for (;;) {
        std::cout << "    Testing prime number 1/2\n";
        cpp_int p = probable_prime1024();
        std::cout << "    Testing prime number 2/2\n";
        cpp_int q = probable_prime1024(); 

        std::cout << "Valedating...\n";

        const int e = 65537;
        if (p == q || (p - 1) % e == 0 || (q - 1) % e == 0) {
            std::cout << "Invalid factors\n";
            continue;
        }

        cpp_int n = p * q;
        if (boost::multiprecision::msb(n) == 2047) {
            std::cout << "Valid factors\n";
            return {p, q};
        }
        std::cout << "Invalid factors\n";
    }
}

void generate_rsa_keys() {
    /* define constants */
    if (sodium_init() < 0) {
        throw std::runtime_error("RNG failed");
    }
    
    const int e = 65537;
    auto [p, q] = prime_factors();

    cpp_int n = p * q;
    cpp_int phi_n = (p - 1) * (q - 1);
    cpp_int d = modular_inverse(e, phi_n);

    /* write to json */
    nlohmann::json public_key {
        {"modulus_n", n.str()},
        {"exponent_e", e}
    };

    write_to_json(public_key_json, public_key);

    nlohmann::json private_key {
        {"prime_factor_p", p.str()},
        {"prime_factor_q", q.str()},
        {"decryption_constant_d", d.str()}
    };

    write_to_json(private_key_json, private_key);
}

void rsa_encryption(cpp_int m) {
    nlohmann::json public_key = read_from_json(public_key_json);
    
    int e = public_key.at("exponent_e").get<int>();
    cpp_int n = static_cast<cpp_int>(public_key.at("modulus_n").get<std::string>());

    cpp_int c = mod_pow(m, e, n); // encryption

    nlohmann::json encrypted_message = read_from_json(encrypted_message_json); // add to json
    encrypted_message["encrypted_key"] = c.str();
    write_to_json(encrypted_message_json, encrypted_message);
}

cpp_int rsa_decryption() {
    nlohmann::json encrypted_message = read_from_json(encrypted_message_json);
    cpp_int c = static_cast<cpp_int>(encrypted_message.at("encrypted_key").get<std::string>());

    nlohmann::json private_key = read_from_json(private_key_json);
    cpp_int d = static_cast<cpp_int>(private_key.at("decryption_constant_d").get<std::string>());

    nlohmann::json public_key = read_from_json(public_key_json);
    cpp_int n = static_cast<cpp_int>(public_key.at("modulus_n").get<std::string>());

    cpp_int m = mod_pow(c, d, n); // decryption

    return m;
}