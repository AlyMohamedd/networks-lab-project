#include <iostream>
#include <fstream>
#include <cstring>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 8080
#define BUFFER_SIZE 1024

void runServer() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};
    const char *welcome_message = "Welcome to the FTP-like server!\n";

    // Create socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    // Set socket options
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    // Define the server address
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind the socket to the port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    // Start listening for incoming connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen");
        exit(EXIT_FAILURE);
    }

    std::cout << "Server is listening on port " << PORT << std::endl;

    // Accept a connection
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("Accept");
        exit(EXIT_FAILURE);
    }

    // Send welcome message
    send(new_socket, welcome_message, strlen(welcome_message), 0);

    // Handle client communication
    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_read = read(new_socket, buffer, BUFFER_SIZE);
        if (bytes_read <= 0) break;

        std::string command(buffer);

        // Handle file upload
        if (command == "UPLOAD") {
            // Receive file name
            memset(buffer, 0, BUFFER_SIZE);
            read(new_socket, buffer, BUFFER_SIZE);
            std::string filename(buffer);
            std::cout << "Received file name: " << filename << std::endl;

            // Receive file contents
            memset(buffer, 0, BUFFER_SIZE);
            int file_bytes = read(new_socket, buffer, BUFFER_SIZE);
            std::cout << "Received file size: " << file_bytes << " bytes.\n";

            // Save the file
            std::ofstream file(filename, std::ios::binary);
            if (file.is_open()) {
                file.write(buffer, file_bytes);
                file.close();
                std::cout << "File \"" << filename << "\" uploaded successfully.\n";
                send(new_socket, "File uploaded successfully.", 27, 0);
            } else {
                std::cerr << "Error: Failed to create file \"" << filename << "\".\n";
                send(new_socket, "File upload failed.", 19, 0);
            }
        } else {
            std::cout << "Client: " << buffer;
            send(new_socket, buffer, bytes_read, 0);
        }
    }

    // Close the connection
    close(new_socket);
    close(server_fd);
}

void runClient() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};

    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        std::cerr << "Socket creation error" << std::endl;
        return;
    }

    // Define the server address
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // Convert IPv4 and IPv6 addresses from text to binary
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address/Address not supported" << std::endl;
        return;
    }

    // Connect to the server
    while (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        std::cerr << "Trying to connect to server..." << std::endl;
        sleep(1); // Wait for the server to start
    }

    std::cout << "Connected to the server.\n";

    // Communicate with the server
    while (true) {
        std::string input;
        std::cout << "You: ";
        std::getline(std::cin, input);

        if (input == "exit") break;

        if (input.rfind("upload ", 0) == 0) { // Check if the command starts with "upload"
            std::string filepath = input.substr(7);

            // Print the file path for debugging
            std::cout << "File path provided: " << filepath << std::endl;

            // Check if the file exists
            std::ifstream file(filepath, std::ios::binary);
            if (file.is_open()) {
                std::cout << "File opened successfully.\n";

                // Notify the server about the upload operation
                send(sock, "UPLOAD", 6, 0);

                // Extract the file name from the path
                std::string filename = filepath.substr(filepath.find_last_of("/\\") + 1);
                std::cout << "File name extracted: " << filename << std::endl;

                // Send the file name to the server
                send(sock, filename.c_str(), filename.size(), 0);

                // Read the file contents and send to the server
                file.seekg(0, std::ios::end);
                size_t filesize = file.tellg();
                file.seekg(0, std::ios::beg);
                std::cout << "File size: " << filesize << " bytes.\n";

                char *filebuffer = new char[filesize];
                file.read(filebuffer, filesize);
                send(sock, filebuffer, filesize, 0);
                delete[] filebuffer;

                // Receive the server response
                memset(buffer, 0, BUFFER_SIZE);
                read(sock, buffer, BUFFER_SIZE);
                std::cout << "Server: " << buffer << std::endl;

                file.close();
            } else {
                std::cerr << "Error: Failed to open file at \"" << filepath << "\". Please check the file path.\n";
            }
        } else {
            send(sock, input.c_str(), input.length(), 0);
            memset(buffer, 0, BUFFER_SIZE);
            int bytes_read = read(sock, buffer, BUFFER_SIZE);
            if (bytes_read > 0) {
                std::cout << "Server: " << buffer;
            }
        }
    }

    // Close the connection
    close(sock);
}

int main() {
    std::cout << "Running server and client in the same program...\n";

    // Create threads for server and client
    std::thread serverThread(runServer);
    std::thread clientThread(runClient);

    // Wait for both threads to finish
    serverThread.join();
    clientThread.join();

    return 0;
}
