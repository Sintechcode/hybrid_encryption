**DISCLAIMER: THE ENCRYPTION IMPLEMENTATION IS NOT SECURE FOR REAL USE**  
The data encryption method does not provide authentication or tampering protection  
The key protection is deterministic and malleable  
No guarantees against side-channel vulnerabilities  
    
# Practical info  
    
## Requirements
- A C++17-compatible compiler (for example: GCC, Clang, or MSVC)  
- CMake 3.24 or newer  
- A build tool supported by CMake (for example: Ninja, GNU Make, or Visual Studio)  
    
## tested setup  
Tested on Windows in VS Code with the MSYS2 UCRT64 toolchain.  
The source is implemented to work cross-platform, but this is not tested.  
Another operating system will require a different setup than the example. See [Requirements](#requirements)
    
THE FOLLOWING SETUP GUIDE ONLY APPLIES TO WINDOWS:  
    
### Replicate build setup: (can use another setup if requirements are met)  
- Download this source code  
- Download and run the MSYS2 installer from https://www.msys2.org  
- Install the required packages from the MSYS2 UCRT64 terminal:  
	- pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-make  
- Compile the build: (can be done in an IDE)  
	- cd /c/path/to/downloaded/source/hybrid_encryption
	- cmake -S . -B build -G "MinGW Makefiles"
	- cmake --build build
    
### Setup for launching outside MSYS2 UCRT64 terminal: (recommended, but not required)  
- Add MSYS2's `bin` folder to PATH:  
	- Open the start menu and type `environment variables` (`edit environment variables`)  
	- Select `environment variables` in the menu  
	- Under `user variables`, edit (or add) the variable `Path`  
	- Add the folder location `C:\msys64\ucrt64\bin`  
- Open your IDE or terminal of choice and check that the tools are found:  
	- g++ --version  
	- cmake --version  
	- mingw32-make --version  
    
### Setup VS Code: (recommended, but not required)  
- Add MSYS2's `bin` folder to PATH first.  
- Install the `Microsoft C/C++ extension` and `CMake Tools extension` in VS Code.  
- Open `hybrid_encryption` in VS Code.  
- You should be prompted to select a `Kit`. If not, open the Command Palette (Ctrl+Shift+P) and type:  
	- CMake: Select a Kit  
		- Select the `GCC` kit  
- VS Code will try to compile the build; wait for it to finish.  
- Open the CMake Tools extension's side panel and look for `project status`  
	- Make sure `Folder` is set to `hybrid_encryption` and that `Launch` is set to `HybridEncryption`.  
    
Other IDEs may require other extensions to process or launch C++ code.  
    
## launching executable  
- Make sure the working directory is set to `/c/path/to/downloaded/source/hybrid_encryption`  
- If not, change the directory in your current terminal:  
	- cd /c/path/to/downloaded/source/hybrid_encryption  
    
- Terminal  
	- ./build/HybridEncryption.exe  
    
Path syntax can vary; a common form is `C:\path\to\target`  
    
- VS Code  
	- In the CMake Tools sidebar, under `Project Status`, select `launch`  
    
If you did not complete [Launching setup](#setup-for-launching-outside-msys2-ucrt64-terminal-recomended-but-not-required), launching in any other terminal or IDE will not work.  
    
## compilation info  
The executable file will be built from the source code and launched by the toolchain the user has configured.  
Installing the necessary packages for compilation, building, and launching must be done manually.  
Beyond that, the project has been implemented to automate the download of external dependencies.  
Specifically, the project uses CMake to manage the build.  
External libraries the source code depends on are specified in CMakeLists.txt and fetched upon first compilation.  
This includes `Libsodium` for random byte generation, `Boost multipresition` for big integer types and primality tests, and `nlohmann` for reading and writing to JSON files.  
That means the project NEEDS INTERNET ACCESS when initially compiling the build.  
The download and compilation process can take some time.  
    
# Description  
The project uses a hybrid encryption scheme to encrypt the data.  
The plaintext is encrypted with the Advanced Encryption Standard (AES).  
This is a block encryption algorithm that uses a series of substitutions, rearrangements, mixing, and adding encryption keys in multiple rounds to encrypt a segment of the plaintext, represented as a block of bytes.  
AES is a symmetric encryption method, meaning the same key is used for encryption and decryption.  
That means the symmetric key needs to be protected during sending.  
That's why the symmetric key is encrypted separately with RSA.  
RSA is an asymmetric encryption method, meaning separate keys are used for encryption and decryption.  
The encryption key is public, so anyone can encrypt data with it, while the decryption key is private, meaning only the recipient can decrypt the cipher.  
    
The encryption scheme is applied in the following way:  
- The recipient creates a private key (p, q, d) and a public key (n, e) ("Textbook-RSA")  
- The sender generates an initial key (k) and a nonce to encrypt the message (AES-128-CTR)  
- The sender encrypts the initial key using the recipient's public key (n, e) ("Textbook-RSA")  
- The sender sends the ciphertext alongside the nonce and encrypted initial key (k')  
- The recipient decrypts the initial key (k') with their decryption key (d) ("Textbook-RSA")  
- The recipient decrypts the ciphertext using the initial key (k) and nonce (AES-128-CTR)  
    
In short: AES handles the data, RSA handles the key.  
    
## AES-128-CTR (symmetric encryption)  
`aes.cpp` contains the functionality to encrypt the plaintext message with AES.  
This implementation uses a 128-bit key to encrypt the blocks.  
The algorithm uses CTR mode to encrypt each block of the plaintext for arbitrary-length data processing.  
    
AES implementation:  
- AES-128 block encryption (128-bit key, 11 round keys, 10 rounds)  
	- Generate key (16 bytes)  
	- Key expansion (11 round keys)  
	- Add initial key  
	- Rounds  
		- SubBytes  
		- ShiftRows  
		- MixColumns (skipped in the last round)  
		- Add round key  
		- Next round  
- CTR mode data processing  
	- Generate nonce (12 bytes)  
	- Generate counter blocks (12B nonce + 4B nr)  
	- Separate the plaintext into 16B blocks and encrypt them individually  
		- Encrypt counter with AES-128 (same key for every counter)  
		- Plaintext block XOR encrypted counter (XOR only existing bytes in the last block)  
- Decryption  
	- Same operation, XOR ciphertext blocks with the same keystream  
    
## Textbook RSA-2048 (asymmetric public key encryption)  
`rsa.cpp` contains the functionality to encrypt the symmetric AES key.  
This implementation uses standard textbook RSA with a 2048-bit/617-digit modulus (n).  
    
RSA implementation:  
- Encryption  
	- Generate two large prime factors (p and q)  
	- Use n = p×q and e = 65537 as the public key  
	- Use p, q, and d = e inverse mod phi(n) as the private key  
	- Cipher = m^e mod n  
- Decryption  
	- Plaintext = cipher^d mod n  
    
## project structure  
The tasks performed in the encryption scheme are managed in `main.cpp`.  
The project uses multiple helper files to define the functions used for the different tasks.  
The external functions used to perform these tasks are declared in header files for use by other parts of the program.  
The build is managed by CMake and specified in `CMakeLists.txt`.  
The encryption/decryption of the plaintext and the symmetric key are implemented in `aes.cpp` and `rsa.cpp`, respectively.  
The encryption keys and the cipher are written to and read from JSON files (`private_key.json`, `public_key.json`, `encrypted_message.json`).  
They are effectively the output of the program and should NOT BE MODIFIED.  
For message encryption in general, the encrypted message and public key will be shared, but a private key should NEVER BE SHARED.  
    
## practical use  
- The recipient would start by creating a public and private key (task 1).  
- They would then share `public_key.json` with the sender.  
- The sender would then encrypt their message (task 2)  
- They would then send `encrypted_message.json` to the recipient.  
- The recipient would then decrypt the message (task 3)  
    
Both the sender and recipient would need to have the program installed and the build compiled.  
    
# Common errors  
A "file not found" runtime error is most likely caused by using the wrong working directory or targeting the wrong file.  
	- In your current terminal, write:  
	cd /c/path/to/downloaded/source/hybrid_encryption (replace with your actual path; it must end with `/hybrid_encryption`)  
	- If you are launching directly through a terminal (not in an IDE), be sure to type:  
	`./build/HybridEncryption.exe`  
	- Path syntax can vary; a common form is `C:\path\to\target`  
	- If you are launching from an IDE, set `Launch target` to `HybridEncryption`  
    
If compilation fails, make sure the required packages are installed. See [Requirements](#requirements)  
If you followed the recommended setup, you can check this by running these commands in your current terminal:  
	- g++ --version  
	- cmake --version  
	- mingw32-make --version  
If any of them fail, run the same tests in the MSYS2 UCRT64 terminal.  
	- If they failed there too, [install the required packages](#replicate-build-setup)  
	- If they succeeded there, redo the [Launching setup](#setup-for-launching-outside-msys2-ucrt64-terminal-recomended-but-not-required)  
    
Issues with compiling the build may be resolved by deleting and reconfiguring the build folder.