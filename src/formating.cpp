#include <iostream>
#include <vector>
#include <sodium.h>
#include "formating.hpp"
#include <array>
#include <stdexcept>
#include <boost/multiprecision/cpp_int.hpp>
#include <nlohmann/json.hpp>
#include <fstream>

using boost::multiprecision::cpp_int;
using bytes = std::vector<unsigned char>;
using state = std::array<unsigned char, 16>;

std::string private_key_json = "src/private_recipient/private_key.json";
std::string public_key_json = "src/public/public_key.json";
std::string encrypted_message_json = "src/public/encrypted_message.json";

bytes combine_vector(std::vector<bytes> vector) {
    bytes result;
    
    for (std::vector element : vector) {
        for(unsigned char byte : element) {
            result.push_back(byte);
        }
    }
    return result;
}

std::vector<bytes> reconstruct_vector(bytes vector) {
    std::vector<bytes> result;

    for (std::size_t i = 0; i < vector.size(); ++i) {
        if (i % 16 == 0) {
            result.emplace_back();
            result.back().reserve(16);
        }
        result.back().push_back(vector[i]);
    }
    return result;
}

std::string to_base64(bytes cipher) {
    const int variant = sodium_base64_VARIANT_ORIGINAL;
    const size_t capacity = sodium_base64_encoded_len(cipher.size(), variant);

    std::string output(capacity, '\0');

    if (sodium_bin2base64(output.data(), output.size(), cipher.data(), cipher.size(), variant) == nullptr) {
        throw std::runtime_error("Base 64 encoding failed");            
    }

    output.resize(std::char_traits<char>::length(output.c_str()));
    return output;
}

bytes from_base64(std::string encoded) {
    bytes decoded((encoded.size() / 4) * 3);
    size_t decoded_len = 0;

    int result = sodium_base642bin(decoded.data(), decoded.size(), encoded.data(), encoded.size(), nullptr, &decoded_len, nullptr, sodium_base64_VARIANT_ORIGINAL);

    if (result != 0) {
        throw std::runtime_error("Invalid Base64 input");
    }

    decoded.resize(decoded_len);
    return decoded;
}

cpp_int as_number(const state& bytes) {
    cpp_int value = 0;
    for (unsigned char byte : bytes) {
        value <<= 8;
        value |= byte;
    }
    return value;
}

state as_array(cpp_int value) {
    if (value <= 0 || value >= (cpp_int(1) << 128)) {
        throw std::runtime_error("value does not fit in 16 bytes");
    }

    state bytes{};
    for (int i = 15; i >= 0; --i) {
        bytes[i] = static_cast<unsigned char>((value & 0xFF).convert_to<unsigned>());
        value >>= 8;
    }
    return bytes;
}

std::vector<bytes> string_to_blocks(std::string plaintext) {
    std::vector<std::string> string_blocks;

    for (std::size_t i = 0; i < plaintext.size(); i += 16) {
        string_blocks.push_back(plaintext.substr(i, 16));
    }

    std::vector<bytes> state_blocks;
    state_blocks.resize(string_blocks.size());
    
    for (std::size_t string_nr = 0; string_nr < string_blocks.size(); ++string_nr) {
        for (std::size_t char_nr = 0; char_nr < string_blocks[string_nr].size(); ++char_nr) {
            state_blocks[string_nr].push_back(string_blocks[string_nr][char_nr]);
        }
    }
    return state_blocks;
}

std::string blocks_to_string(std::vector<bytes> plainetext_blocks) {
    std::ostringstream plainetext;

    for (bytes block : plainetext_blocks) {
        for (unsigned char byte : block) {
            plainetext << byte;
        }
    }
    return plainetext.str();
}

nlohmann::json read_from_json(std::string path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error(path + " not found");
    }

    nlohmann::json data;
    file >> data;

    return data;
}

void write_to_json(std::string path, nlohmann::json data) {
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error(path + " not found");
    }
    file << data.dump(4) << "\n";
}