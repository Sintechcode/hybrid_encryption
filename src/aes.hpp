#ifndef AES_HPP
#define AES_HPP

#include <string>
#include <boost/multiprecision/cpp_int.hpp>

using boost::multiprecision::cpp_int;

cpp_int counter_mode(std::string planetext);

std::string decrypt_message(cpp_int key_int);

void clear_files();

#endif