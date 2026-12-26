#include <iostream>
#include <array>
#include <stdexcept>
#include <cstdint>
#include <span>
#include <cstddef>
#include <vector>
#include <tuple>
#include <nlohmann/json.hpp>
#include "aes.hpp"
#include <fstream>
#include <sodium.h>
#include "formating.hpp"
#include <boost/multiprecision/cpp_int.hpp>

using word = std::array<unsigned char, 4>;
using state = std::array<unsigned char, 16>;
using key = std::array<unsigned char, 16>;
using bytes = std::vector<unsigned char>;
using boost::multiprecision::cpp_int;

word shift(word w, int n) { //shifts bytes in word n left
    word result{};
    for (int i = 0; i < 4; ++i) {
        result[i] = w[(i + n) % 4];
    }
    return result;
}
/* Multiply bytes in GF(2^8), reducing modulo x^8 + x^4 + x^3 + x + 1. */
uint8_t field_multiplication(uint8_t a, uint8_t b) {
    uint8_t result = 0;
    for (int i = 0; i < 8; ++i) {
        if (b & 1) { //bitwise-AND, (if b[7] is 1, e.g. b is odd)
            result ^= a; //XOR (r[i] = !r[i] if a[i])
        }
        bool first_bit_set = ((a & 0x80) != 0); //is a[0] = 1?
        a = static_cast<uint8_t>(a << 1); //shifts a for next itteration

        if (first_bit_set) {
            a ^= 0x1B; //cancels to produce a mod m if a[0] (if a overflows)
        }
        b >>= 1; //shifts b for next itteration
    }
    return result;
}

/* Raise a byte to a power in GF(2^8), reducing products modulo x^8 + x^4 + x^3 + x + 1. */
uint8_t field_exponentiation(uint8_t base, unsigned exponent) {
    uint8_t result = 1;

    while (exponent > 0) {
        if (exponent & 1) { //is the last bit 1?
            result = field_multiplication(result, base);
        }
        base = field_multiplication(base, base);
        exponent >>= 1;
    }
    return result;
}

uint8_t field_inverse(uint8_t a) { // Find the multiplicative inverse in GF(2^8)
    if (a == 0) {
        return 0;
    }
    uint8_t inverse = field_exponentiation(a, 254); //a^-1 = a^254
    return inverse;
}

/* applies the multiplicative inverse in GF(2^8), then an affine transform. */
unsigned char sbox(unsigned char byte) {
    uint8_t inverse = field_inverse(byte);
    
    auto rotate_byte = [](uint8_t x, unsigned n) { // rotates the bits in a byte left n times
        return static_cast<uint8_t>((x << n) | (x >> (8 - n)));
    };

    /* Apply a fixed bitwise affine transform over GF(2), then XOR with 0x63. */
    auto affine_transform = [rotate_byte](uint8_t b) {
        return static_cast<uint8_t>(b ^ rotate_byte(b, 1) ^ rotate_byte(b, 2) ^ rotate_byte(b, 3) ^ rotate_byte(b, 4) ^ 0x63);
    };

    uint8_t s = affine_transform(inverse);
    return s;    
}

/* g-function changes bytes for key expantion*/
word g(word w, uint8_t rcon) {
    w = shift(w, 1);

    for (int i = 0; i < 4; ++i) {
        w[i] = sbox(w[i]);
    }

    w[0] ^= rcon;

    return w;
}

template <std::size_t N>
using byte_arr = std::array<unsigned char, N>;

/* bitwise-XOR between bytes in 2 arrays */
template <std::size_t N>
byte_arr<N> xor_arrays(byte_arr<N> a, byte_arr<N> b) {
    byte_arr<N> result{}; 
    for (std::size_t i = 0; i < N; ++i) {
        result[i] = a[i] ^ b[i];
    }
    return result;
}

key next_expantion(key rkey, uint8_t rcon) { // round of key expantion
    std::array<word, 4> words{};

    for (int i = 0; i < 4; ++i) { // separates last round key to words
        words[i] = {rkey[i*4], rkey[i*4+1], rkey[i*4+2], rkey[i*4+3]};
    }

    word g_word = g(words[3], rcon);

    std::array<word, 4> expanded_words{};
    expanded_words[0] = xor_arrays(words[0], g_word); // applys g-function

    for (int i = 1; i < 4; i++) { // xor to make new words
        expanded_words[i] = xor_arrays(words[i], expanded_words[i-1]);
    }

    key next_key{};

    for (int i = 0; i < 16; i++) { // combines words to next round key
        next_key[i] = expanded_words[i / 4][i % 4];
    }

    return next_key;
}

/* expand the cipher key into round keys */
std::array<key, 11> key_expantion(key initial_key) { // 10 rounds, initial key + 10 more
    uint8_t rcon = 0x01; // initial round constant

    std::array<key, 11> expanded_key{};
    expanded_key[0] = initial_key;

    for (int i = 1; i < 11; ++i) {
        expanded_key[i] = next_expantion(expanded_key[i-1], rcon);
        rcon = field_multiplication(rcon, 0x02); // updates the round constant
    }

    return expanded_key;
}

state sub_bytes(state block) { // replace each state byte using the AES S-box
    for (int i = 0; i < 16; ++i) {
        block[i] = sbox(block[i]);
    }
    return block;
}

state shift_rows(state block) { // cyclically shift each state row by its row index
    state result{};

    for (std::size_t i = 0; i < 16; ++i) {
        // result[i] = block[(i + 4 * (i % 4)) % 16]; //index relation
        std::size_t row = i % 4;
        std::size_t index = (i + 4 * row) % 16;
        result[i] = block[index];
    }
    return result;
}

state mix_columns(state block) { // mix each state column using AES field arithmetic
    state result{};

    for (std::size_t column = 0; column < 4; ++column) {
        std::size_t a = (column * 4), b = a + 1, c = a + 2, d = a + 3;

        result[a] = field_multiplication(0x02, block[a]) ^ field_multiplication(0x03, block[b]) ^ block[c] ^ block[d];
        result[b] = block[a] ^ field_multiplication(0x02, block[b]) ^ field_multiplication(0x03, block[c]) ^ block[d];
        result[c] = block[a] ^ block[b] ^ field_multiplication(0x02, block[c]) ^ field_multiplication(0x03, block[d]);
        result[d] = field_multiplication(0x03, block[a]) ^ block[b] ^ block[c] ^ field_multiplication(0x02, block[d]);
    }
    return result;
}

state round(state block, key rkey, int r) { // apply a round of the AES encryption scheme
    block = sub_bytes(block); // replace each state byte using the AES S-box
    block = shift_rows(block); // cyclically shift each state row by its row index

    if (r != 10) { // skiped in final round
        block = mix_columns(block); //mix each state column using AES field arithmetic
    }

    block = xor_arrays(block, rkey); // add round key

    return block;
}

/* encrypt a block state */
state block_encryption(state input_state, key initial_key) {
    state result{};

    std::array<key, 11> expanded_key = key_expantion(initial_key); // key expantion

    result = xor_arrays(input_state, expanded_key[0]); // initial step

    for (int r = 1; r < 11; ++r) { // rounds
        result = round(result, expanded_key[r], r);
    }

    return result;
}

std::vector<state> counter_encrypt(std::int32_t blocks, key initial_key, std::array<unsigned char, 12> nonce) {
    std::vector<state> encrypt{};

    for (std::int32_t block_nr = 0; block_nr < blocks; ++block_nr) {
        state counter{};

        std::array<unsigned char, 4> count_bytes = { // 4 byte block count
            static_cast<std::uint8_t>(block_nr >> 24 & 0xFF),
            static_cast<std::uint8_t>(block_nr >> 16 & 0xFF),
            static_cast<std::uint8_t>(block_nr >> 8 & 0xFF),
            static_cast<std::uint8_t>(block_nr & 0xFF),
        };

        for (std::size_t i = 0; i < 16; i++) { // add nonce and block count to counter
            if (i < 12) {
                counter[i] = nonce[i];
            }
            else {
                counter[i] = count_bytes[i - 12];
            }
        }

        /* encrypt counter and add to encrypt vector */
        encrypt.push_back(block_encryption(counter, initial_key)); 
    }
    return encrypt;
}

bytes xor_vectors(bytes a, bytes b) { // bitwise-XOR between bytes in 2 vectors
    bytes result(a.size()); 

    for (std::size_t i = 0; i < a.size(); ++i) {
        result[i] = a[i] ^ b[i];
    }
    return result;
}

/* bitwise-XOR between bytes in 2 block vectors */
std::vector<bytes> xor_counter(std::vector<bytes> plaintext_blocks, std::vector<bytes> encrypt) {
    std::vector<bytes> result;

    for (std::size_t block_nr = 0; block_nr < plaintext_blocks.size(); ++block_nr) {
        bytes matching_encrypt(encrypt[block_nr].begin(), encrypt[block_nr].begin() + plaintext_blocks[block_nr].size());
        result.push_back(xor_vectors(matching_encrypt, plaintext_blocks[block_nr]));
    }
    return result;
}

cpp_int counter_mode(std::string plaintext) { // returns initial key as number

    /* message to blocks */
    std::vector<bytes> plaintext_blocks = string_to_blocks(plaintext);

    /* key generation */
    if (sodium_init() < 0) {
        throw std::runtime_error("key genneration failed");
    }

    key initial_key{};
    randombytes_buf(initial_key.data(), initial_key.size());

    /* encryption */
    std::array<unsigned char, 12> nonce{}; // generate nonce
    randombytes_buf(nonce.data(), nonce.size());
    
    std::int32_t blocks = plaintext_blocks.size(); // create encrypt vector (encrypted counter)
    std::vector<state> encrypt = counter_encrypt(blocks, initial_key, nonce); 

    std::vector<bytes> encrypt_1d; // create a 1d version of encrypt vector
    encrypt_1d.reserve(encrypt.size());
    for (const auto& block : encrypt) {
        encrypt_1d.emplace_back(block.begin(), block.end());
    }

    // plaintext XOR encrypted counter to produce cipher
    std::vector<bytes> cipher_blocks = xor_counter(plaintext_blocks, encrypt_1d);
    
    bytes cipher_bytes = combine_vector(cipher_blocks); // reprecent cipher in base 64
    std::string ciphertext = to_base64(cipher_bytes);

    bytes nonce_v; // make a avector version of nonce
    for (unsigned char byte : nonce) {
        nonce_v.push_back(byte);
    }

    /* write to file */
    nlohmann::json encrypted_message = {
        {"encrypted_key", ""},
        {"nonce_base64", to_base64(nonce_v)},
        {"cipher_base64", ciphertext}
    };

    write_to_json(encrypted_message_json, encrypted_message);

    return as_number(initial_key); // return symetric key for encryption before writing to file
}

std::string decrypt_message(cpp_int key_int) {
    /* read and decode from files */
    nlohmann::json encrypted_message = read_from_json(encrypted_message_json);

    std::string ciphertext = encrypted_message.at("cipher_base64").get<std::string>();
    std::vector<bytes> cipher_blocks = reconstruct_vector(from_base64(ciphertext));

    std::string nonce_str = encrypted_message.at("nonce_base64").get<std::string>();
    bytes nonce_v = from_base64(nonce_str);
    std::array<unsigned char, 12> nonce{};
    for (std::size_t i = 0; i < nonce_v.size(); ++i) {
        nonce[i] = nonce_v[i];
    }

    /* reconstruct encryption components */
    key initial_key = as_array(key_int); // decrypted symetric key

    std::int32_t blocks = cipher_blocks.size();
    std::vector<state> encrypt = counter_encrypt(blocks, initial_key, nonce); // encrypted counter
    std::vector<bytes> encrypt_1d; // 1d coppy of encrypted counter
    encrypt_1d.reserve(encrypt.size());
    for (const auto& block : encrypt) {
        encrypt_1d.emplace_back(block.begin(), block.end());
    }

    /* retreave plaintext */
    std::vector<bytes> plainetext_blocks = xor_counter(cipher_blocks, encrypt_1d);
    std::string plaintext = blocks_to_string(plainetext_blocks);

    return plaintext;
}

void clear_files() {
    nlohmann::json encrypted_message = {
        {"encrypted_key", ""},
        {"nonce_base64", ""},
        {"cipher_base64", ""}
    };

    write_to_json(encrypted_message_json, encrypted_message);

    nlohmann::json public_key = {
        {"exponent_e", ""},
        {"modulus_n", ""}
    };

    write_to_json(public_key_json, public_key);

    nlohmann::json private_key = {
        {"decryption_constant_d", ""},
        {"prime_factor_p", ""},
        {"prime_factor_q", ""}
    };

    write_to_json(private_key_json, private_key);
}