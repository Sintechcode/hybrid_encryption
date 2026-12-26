**DISCLAIMER: THE ENCRYPTION IMPLEMENTATION IS NOT SECURE FOR REAL USE**  
The data encryption method does not provide authentication or tampering protection  
The key protection is deterministic and malleable  
No guarantees against side-channel vulnerabilities  
    
# Practical info  
    
##Requirements
- A C++17-compatible compiler (for example: GCC, Clang, or MSVC)  
- CMake 3.24 or newer  
- A build tool supported by CMake (for example: Ninja, GNU Make, or Visual Studio)  
    
## tested setup  
Tested on Windows in VS Code with the MSYS2 UCRT64 toolchain.  
The source is implemented to work cross-platform, but this is not tested.  
Another opperationg system will require a different setup than the example. See [Requirements](#requirements)
    
THE FOLLOWING SETUP GUIDE ONLY APPLYS TO WINDOWS:  
    
### Replicate build setup: (can use another setup if requirements are met)  
- Download this source code  
- Download and run the MSYS2 installer from https://www.msys2.org  
- Install the required packages from the MSYS2 UCRT64 terminal:  
	- pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-make  
- Compile the build: (can be done in IDE)  
	- cd /c/path/to/downloaded/source/hybrid_encryption
	- cmake -S . -B build -G "MinGW Makefiles"
	- cmake --build build
    
### Setup for launching outside MSYS2 UCRT64 terminal: (recomended, but not required)  
- Add MSYS2's `bin` folder to PATH:  
	- Open the start menu and type `environment variables` (`edit environment variables`)  
	- Select `environment variables` in the menu  
	- Under `user variables` eddit (or add) the variable `Path`  
	- Add the folder location `C:\msys64\ucrt64\bin`  
- Open your IDE/terminal of choise and check that the tools are found:  
	- g++ --version  
	- cmake --version  
	- mingw32-make --version  
    
### Setup VS code: (recomended, but not required)  
- Add MSYS2's `bin` folder to PATH first.  
- Install the `Microsoft C/C++ extension` and `CMake Tools extension` in VS Code.  
- Open `hybrid_encryption` in VS Code.  
- You should get prompted to select a `Kit`, if not, open the Command Palette (Ctrl+Shift+P) and write:  
	- CMake: Select a Kit  
		- select the `GCC` kit  
- VS code will try to compile the build, wait for it to finish.  
- Open the CMake Tools extention's sidepanel and look for `project status`  
	- make shure `Folder` is set to `hybrid_encryption` and that `Launch` is set to `HybridEncryption`.  
    
Other IDEs may require other extentions to prossess or launch c++ code.  
    
## launching executable  
- make sure the working directory is set to `/c/path/to/downloded/source/hybrid_encryption`  
- If not, change the directory in your current terminal:  
	- cd /c/path/to/downloded/source/hybrid_encryption  
    
- Terminal  
	- ./build/HybridEncryption.exe  
    
Path syntax can varry, a common one is `C:\path\to\target`  
    
- VS code  
	- In the CMake Tools sidebar, under `Project Status` select `launch`  
    
If you did not complete [Launching setup](#setup-for-launching-outside-msys2-ucrt64-terminal-recomended-but-not-required), launching in any other terminals or IDEs will not work.  
    
## compilation info  
The executable file will be build from the sorce code, and launched, by the toolchain the user has configured.  
Instaling the nessesary packages for compilation, build and launch must be done manualy.  
Beond that, the projcet have been implemented to automate the download of external dependencies.  
Spesifcly, the project uses CMake to manage the build.  
External librarys the sorsce code depeds on is spesifyed in CMakeLists.txt, and is fetched uppon first compilation.  
This includes `Libsodium` for random byte generation, `Boost multipresition` for big integer types and primality tests, and `nlohmann` for reading and writing to json files.  
That means the project NEEDS INTERNETTACCESS when initialy compiling the build.  
The download and compilation prosess can take some time.  
    
# Description  
The project uses a hybrid encryption scheme to encrypt the data.  
The plaintext is encrypted with the Advanced Encryption Standard (AES).  
This is a block encryption algorithm that uses a series of substitutions, rearangements, mixing and adding encryption keys in multible rounds, to encrypt a segment from the plaintext, represented as a block of bytes.  
AES ia a symetric encryotion method, meaning the same key is used for encryotion and decryption.  
That means the symetric key needs to be protected during sending.  
That's why the symetric key is encrypted separatly with RSA.  
RSA is a asymetric encryption method, meaning seperate keys are used for encryotion and decryption.  
The encryption key is public, so anyone can encrypt data with it, while the decryption key is private, meaning only the recipient can decryption the cipher.  
    
The encryption scheme is applyed in the following way:  
- The recipient creaes a private key (p, q, d), and a public key (n, e) ("Textbook-RSA")  
- The sender generates a initial key, (k) and a nonce to encrypt the message (AES-128-CTR)  
- The sender encrypts the initial key using the recipients public key (n, e) ("Textbook-RSA")  
- The sender sends the chiper text alongside the nonce and encrypted initial key (k')  
- The recipient decrypts the initial key (k') with their decryption key (d) ("Textbook-RSA")  
- The recipient decrypts the chiper text using the initial key (k) and nonce (AES-128-CTR)  
    
In short: AES handles the data, RSA handles the key.  
    
## AES-128-CTR (symetric encryption)  
`aes.cpp` contains the functionality to encrypt the plaintext message with AES.  
This implementation uses a 128 bit key to encrypt the blocks.  
The algorithm uses CTR mode to encrypt each block from the plaintext for arbitrary length data processing.  
    
AES implementation:  
- AES-128 block encryption (128 bit key, 11 round keys, 10 rounds)  
	- generate key (16 Bytes)  
	- key expantion (11 round keys)  
	- add initial key  
	- rounds  
		- sub bytes  
		- shift rows  
		- mix collumns (skipped in last round)  
		- add round key  
		- next round  
- CTR mode data processing  
	- generate nonce (12 Bytes)  
	- generate counter blocks (12B nonce + 4B nr)  
	- separate the planetext into 16B blocks and encrypt them individualy  
		- encrypt counter with AES-128 (same key for every counter)  
		- planetext block XOR encrypted counter (XOR only existing bytes in last block)  
- decryption  
	- same opperation, XOR ciphertext blocks with the same keystream  
    
## Textbook RSA-2048 (asymetric public key encryotion)  
`rsa.cpp` contains the functionality to encrypt the symetric AES key.  
This implementation uses standard textbook rsa with a 2048 bit/617 digit modulus (n).  
    
RSA implementation:  
- encryption  
	- generate two large prime factors (p and q)  
	- use n = p×q and e = 65537, as the publick key  
	- uses p, q and d = e inverse mod phi(n), as private key  
	- cipher = m^e mod n  
- decryption  
	- plaintext = cipher^d mod n  
    
## project structure  
The tasks preformmed in the encryotion scheme is managed in `main.cpp`.  
The project uses multible helper files to deffine the functions used for the different tasks.  
The external functions used to perform these tasks are declared in header files for use by other parts of the program.  
The build is managed by CMake, and is spesified in `CMakeLists.txt`.  
The encryotion/decryption of the planetext and the symetric key is implemented in `aes.cpp` and `rsa.cpp` respectively.  
The encryption keys and the cipher is writen to, and read from json files,(`private_key.json`, `public_key.json`, `encrypted_message.json`).  
They are effectively the output of the program and should NOT BE MODIFYED.  
For message encryption in general, the encrypted message and public key will be shared, but a private key should NEVER BE SHARED.  
    
## practical use  
- The recipient would start with creating a publick and private key (task 1).  
- They would then share `public_key.json` to the sender.  
- The sender would then encrypt their message (task 2)  
- They would then send `encrypted_message.json` to the recipient.  
- The recipient would then decrypt the message (task 3)  
    
Both the sender and recipient would need to have the program installed, and compiled the build.  
    
# Common errors  
A "file not found" runtime error is most likely caused by using the wrong working directory or targeting the wrong file.  
	- In your current terminal, write:  
	cd /c/path/to/downloded/source/hybrid_encryption (replace with your actual path, must end with `/hybrid_encryption`)  
	- If your launching directly throug a terminal (not in a IDE), be shoure to type:  
	`./build/HybridEncryption.exe`  
	- Path syntax can varry, a common one is `C:\path\to\target`   
	- If your launching from a IDE, set `Launch target` to `HybridEncryption`  
    
If the compilation fails, make shoure the required packages are installed. See [Requirements](#requirements)  
If you followed the recomended setup, you can check this by writing these commands in your current terminal:  
	- g++ --version  
	- cmake --version  
	- mingw32-make --version  
If any of them fail, do the same test in the MSYS2 UCRT64 terminal.  
	- If they failed there too, [install the required packages](#replicate-build-setup)  
	- If they succseeded there, redo the [Launching setup](#setup-for-launching-outside-msys2-ucrt64-terminal-recomended-but-not-required)  
    
Issues with compiling the build may be resolved with deleating and reconfiguring the build folder.  