**DISCLAIMER: THE ENCRYPTION IMPLEMENTATION IS NOT SECURE FOR REAL USE**  
The data encryption method does not provide authentication or tampering protection.  
The key protection is deterministic and malleable.  
There are no guarantees against side-channel vulnerabilities.  

# Description

## Project info  
This project is meant to imitate a real-world implementation of message encryption.  
It is educational only and is not meant to be used to protect real data.  
The program is designed to work cross-platform, however, builds are platform-specific.  
The intended use case involves two parties: the sender and the recipient.  
They would need to exchange the program's outputs so the recipient can decrypt the sender's encrypted message.

## Practical use  
- The recipient starts by creating a public and private key (Task 1).  
- They then share `public_key.json`, so the sender can update the contents of their file.  
- The sender then encrypts their message (Task 2).  
- They then share `encrypted_message.json`, so the recipient can update the contents of their file.  
- The recipient then decrypts the message (Task 3).  

Both the sender and recipient need to have the program installed and the build compiled.  

# Installation
    
## Precompiled binaries
The project provides ready-to-run executables for some operating systems.  
Check out https://github.com/Sintechcode/hybrid_encryption/releases to see if any match your OS and workflow.  
Download and extract the archive that matches your setup.  
See the attached README.txt file for instructions on running the executable.  
If none of the precompiled binaries works with your operating system or architecture,  
you will have to compile the build manually from the source code.  
	
## Build from source code
    
### Requirements
- A C++17-compatible compiler (for example, GCC, Clang, or MSVC)  
- CMake 3.24 or newer  
- A build tool supported by CMake (for example, Ninja, GNU Make, or Visual Studio)  
    
### Setup
- Download this source code.
- Set up a compatible toolchain.
    - Install the packages for your system.
    - Recommended: `GCC` (compiler), `CMake` (required build system), and `Ninja` (build tool).
    - The installation process is highly depended on your operating system and workflow.
    - Some installation examples:
        - Fedora 45 Linux:
        ```bash
        sudo dnf install cmake ninja-build gcc-c++ gdb clang-tools-extra
        ```
        - Windows 11:
            - Download and run the MSYS2 installer from https://www.msys2.org.  
            - Install the required packages from the MSYS2 UCRT64 terminal:  
            ```bash
            pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
            ```
            - Running outside the MSYS2 UCRT64 terminal requires you to add the MSYS2 `bin` folder to PATH.
- Compile the build.
    - In your terminal of choice, run:
    ```bash
    cd path/to/hybrid_encryption
    cmake -S . -B build -G Ninja
    cmake --build build
    ```
    - Replace `path/to/hybrid_encryption` with the path to your `hybrid_encryption` directory, and
    - Replace `Ninja` with your build tool.
- Launch the executable.
    - This is usually done by running `./build/HybridEncryption.exe` from the project's root directory (`~/hybrid_encryption`).
    
# Implementation
    
## Functionality  
The project uses a hybrid encryption scheme to encrypt data.  
The plaintext is encrypted with the Advanced Encryption Standard (AES).  
This is a block encryption algorithm that uses a series of substitutions, rearrangements, mixing, and key additions, in multiple rounds, to encrypt a segment of the plaintext message, represented as a block of bytes.  
AES is a symmetric encryption method, meaning the same key is used for encryption and decryption.  
That means the symmetric key needs to be protected during transmission.  
That's why the symmetric key is encrypted separately with RSA.  
RSA is an asymmetric encryption method, meaning separate keys are used for encryption and decryption.  
The encryption key is public, so anyone can encrypt data with it, while the decryption key is private, meaning only the recipient can decrypt the ciphertext.  
    
In short: AES handles the data, and RSA handles the key.  

The encryption scheme is applied in the following way:  
- Task 1:  
    - Create a private key (p, q, d) and a public key (n, e) (textbook RSA).  
- Task 2:  
    - Take the plaintext message as input.
    - Generate an initial key (k) and a nonce to encrypt the message (AES-128-CTR).  
    - Then encrypt the initial key using the public key (n, e) (textbook RSA).  
- Task 3:  
    - Decrypt the initial key (k') with the decryption constant (d) (textbook RSA).  
    - Decrypt the ciphertext using the initial key (k) and nonce (AES-128-CTR).  

## Technical details
    
### AES-128-CTR (symmetric encryption)  
`aes.cpp` contains the functionality to encrypt the plaintext message with AES.  
This implementation uses a 128-bit key to encrypt the blocks.  
The algorithm uses CTR mode to process data of arbitrary length.  
    
AES implementation:  
- AES-128 block encryption (128-bit key, 11 round keys, 10 rounds):  
    - Generate a key (16 bytes).  
    - Expand the key (11 round keys).  
    - Add the initial key.  
    - Perform the rounds:
        - SubBytes  
        - ShiftRows  
        - MixColumns (skipped in the last round)  
        - Add the round key  
        - Continue to the next round.  
- CTR mode data processing:  
    - Generate a nonce (12 bytes).  
    - Generate counter blocks (12-byte nonce + 4-byte counter).  
    - Separate the plaintext into 16-byte blocks and encrypt them individually.  
        - Encrypt the counter with AES-128 (using the same key for every counter).  
        - XOR the plaintext block with the encrypted counter (XOR only the existing bytes in the last block).  
- Decryption:  
    - Perform the same operation, XORing the ciphertext blocks with the same keystream.  
    
### Textbook RSA-2048 (asymmetric public key encryption)  
`rsa.cpp` contains the functionality to encrypt the symmetric AES key.  
This implementation uses standard textbook RSA with a 2048-bit/617-digit modulus (n).  
    
RSA implementation:  
- Encryption:  
    - Generate two large prime factors (p and q).  
    - Use n = p × q and e = 65537 as the public key.  
    - Use p, q, and d = e inverse mod phi(n) as the private key.  
    - Ciphertext = m^e mod n.  
- Decryption:  
    - Plaintext = ciphertext^d mod n.  
    
### Project structure  
The tasks performed by the encryption scheme are managed in `main.cpp`.  
The project uses multiple helper files to define the functions used for the different tasks.  
The external functions used to perform these tasks are declared in header files for use by other parts of the program.  
The build is managed by CMake and specified in `CMakeLists.txt`.  
The encryption and decryption of the plaintext and the symmetric key are implemented in `aes.cpp` and `rsa.cpp`, respectively.  
The keys and ciphertext are written to and read from JSON files (`private_key.json`, `public_key.json`, and `encrypted_message.json`).  
When a task writes to these files, the new contents of the files under `public/` should be shared with the other party.  
They would then need to update the contents of their corresponding file. The contents should never be modified directly.  
For message encryption in general, the encrypted message and public key will be shared, but the private key should never be shared.
