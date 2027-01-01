#include "aes.hpp"
#include "rsa.hpp"

#include <iostream>
#include <string>
#include <boost/multiprecision/cpp_int.hpp>

using boost::multiprecision::cpp_int;

int main() {
    /* task selection */
    std::string task = "1";

    std::cout << "Select task:\n"
              << "    [1] Generate RSA keys\n"
              << "    [2] Encrypt message\n"
              << "    [3] Decrypt message\n";

    std::string input;
    std::getline(std::cin, input);

    if (input == "1" || input == "2" || input == "3") {
        task = input;
    }

    /* tasks */
    if (task == "1") { // generate RSA keys
        std::cout << "Generating RSA keys...\n";

        generate_rsa_keys();

        std::cout << "Generation complete\n"
                  << "See `private_key.json` and `public_key.json`";
    }

    else if (task == "2") { // encrypt message
        std::cout << "Type/paste message\n"
                  << "signal end-of-input: Ctrl+D on macOS/Linux, Ctrl+Z then Enter on Windows\n";

        std::string message;
        std::string line;

        while (std::getline(std::cin, line)) { // allows multible lines of input
            message += line + '\n';
        }

        std::cout << "\nEncrypting message...\n";
        cpp_int symetric_key = counter_mode(message); // writes to encrypted_message.json

        std::cout << "Encrypting key...\n";
        rsa_encryption(symetric_key); // adds symetric key encrypted with recipients private key

        std::cout << "Encryption complete\n"
                  << "See `encrypted_message.json`";
    }

    else if (task == "3") { // decrypt message
        std::cout << "Decrypting key...\n";

        cpp_int key = rsa_decryption(); // uses private key to decrypt symetric key

        std::cout << "Decrypting message...\n";

        std::string plaintext = decrypt_message(key); // decrypts the cipher with symetric key

        std::cout << "_____Plain_text_____\n"
                  << plaintext << "\n"
                  << "____________________\n";
        
        clear_files(); // doesnt allow RAS keys to be reused
    }

    return 0;
}