#ifndef FORMATING_HPP
#define FORMATING_HPP

#include <vector>
#include <sodium.h>
#include <string>
#include <boost/multiprecision/cpp_int.hpp>
#include <nlohmann/json.hpp>
#include <fstream>

using bytes = std::vector<unsigned char>;
using state = std::array<unsigned char, 16>;
using boost::multiprecision::cpp_int;

extern std::string private_key_json;
extern std::string public_key_json;
extern std::string encrypted_message_json;

bytes combine_vector(std::vector<bytes> vector);

std::vector<bytes> reconstruct_vector(bytes vector);

std::string to_base64(bytes cipher);

bytes from_base64(std::string encoded);

cpp_int as_number(const state& bytes);

state as_array(cpp_int value);

std::vector<bytes> string_to_blocks(std::string planetext);

std::string blocks_to_string(std::vector<bytes> plainetext_blocks);

nlohmann::json read_from_json(std::string path);

void write_to_json(std::string path, nlohmann::json data);

#endif