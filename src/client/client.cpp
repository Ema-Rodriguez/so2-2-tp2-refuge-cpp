#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <sqlite3.h>
#include <bcrypt.h>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <zlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include "cppSocket.hpp"

using json = nlohmann::json;

#define DEFAULT_DB_NAME "user.db"
#define SERVER_HTTP_IP "127.0.0.1"
#define SERVER_HTTP_PORT 60060
#define SERVER_SOCKET_IP "127.0.0.1"
#define SERVER_SOCKET_PORT "50050"

static std::string g_current_user = "";
static std::string g_db_path = DEFAULT_DB_NAME;

static int callback(void *NotUsed, int argc, char **argv, char **azColName) {
    (void)NotUsed;
    (void)argc;
    (void)argv;
    (void)azColName;
    return 0;
}

void perform_get_request(const std::string& endpoint) {
    httplib::Client cli(SERVER_HTTP_IP, SERVER_HTTP_PORT);
    cli.set_connection_timeout(3);
    cli.set_read_timeout(3);

    std::cout << "\n[REST HTTP] Sending GET " << endpoint << " to " 
              << SERVER_HTTP_IP << ":" << SERVER_HTTP_PORT << "...\n";
    if (auto res = cli.Get(endpoint.c_str())) {
        std::cout << "Status: " << res->status << "\n";
        try {
            json parsed = json::parse(res->body);
            std::cout << "Payload:\n" << parsed.dump(4) << "\n";
        } catch (...) {
            std::cout << "Body: " << res->body << "\n";
        }
    } else {
        std::cerr << "❌ Error: HTTP request failed (Is Server running on port " << SERVER_HTTP_PORT << "?)\n";
    }
}

bool authenticate_user(const std::string& db_path) {
    sqlite3 *user_db = nullptr;
    char *zErrMsg = nullptr;
    
    if (sqlite3_open(db_path.c_str(), &user_db)) {
        std::cerr << "❌ Error opening database '" << db_path << "': " 
                  << sqlite3_errmsg(user_db) << "\n";
        return false;
    }
    
    int tableExists = 0;
    const char *sql_check = "SELECT name FROM sqlite_master WHERE type='table' AND name='USER';";
    sqlite3_exec(user_db, sql_check, [](void *data, int, char **, char **) -> int {
        *static_cast<int*>(data) = 1;
        return 0;
    }, &tableExists, &zErrMsg);
    
    if (zErrMsg) {
        sqlite3_free(zErrMsg);
        zErrMsg = nullptr;
    }
    
    if (!tableExists) {
        std::cout << "\n============================================\n";
        std::cout << "  🔐 Initial Setup: New Survivor Profile\n";
        std::cout << "  Database: " << db_path << "\n";
        std::cout << "============================================\n";
        
        const char *sql_create = "CREATE TABLE USER(username TEXT NOT NULL, password TEXT NOT NULL);";
        sqlite3_exec(user_db, sql_create, callback, nullptr, &zErrMsg);
        if (zErrMsg) {
            std::cerr << "SQL error creating table: " << zErrMsg << "\n";
            sqlite3_free(zErrMsg);
            sqlite3_close(user_db);
            return false;
        }
        
        std::string username, password;
        std::cout << "Enter new username: ";
        std::cin >> username;
        std::cout << "Enter new password: ";
        std::cin >> password;
        
        char salt[BCRYPT_HASHSIZE];
        char hash[BCRYPT_HASHSIZE];
        bcrypt_gensalt(12, salt);
        bcrypt_hashpw(password.c_str(), salt, hash);
        
        std::string sql_insert = "INSERT INTO USER (username, password) VALUES ('" + username + "', '" + std::string(hash) + "');";
        sqlite3_exec(user_db, sql_insert.c_str(), callback, nullptr, &zErrMsg);
        if (zErrMsg) {
            std::cerr << "SQL error inserting credentials: " << zErrMsg << "\n";
            sqlite3_free(zErrMsg);
            sqlite3_close(user_db);
            return false;
        }
        
        g_current_user = username;
        g_db_path = db_path;
        std::cout << "✅ Profile registered successfully with bcrypt encrypted credentials!\n";
    } else {
        std::string loaded_user;
        const char *sql_select = "SELECT username FROM USER LIMIT 1;";
        sqlite3_exec(user_db, sql_select, [](void *data, int, char **argv, char **) -> int {
            if (argv && argv[0]) {
                *static_cast<std::string*>(data) = argv[0];
            }
            return 0;
        }, &loaded_user, &zErrMsg);
        
        if (zErrMsg) {
            sqlite3_free(zErrMsg);
        }
        
        if (loaded_user.empty()) {
            loaded_user = "Survivor";
        }
        g_current_user = loaded_user;
        g_db_path = db_path;
        std::cout << "\n🔓 [SQLite3 Auth] Loaded credentials from '" << db_path << "'.\n";
        std::cout << "👋 Welcome back, " << g_current_user << "!\n";
    }
    
    sqlite3_close(user_db);
    return true;
}

void request_satellite_image() {
    std::cout << "\n[Socket] Connecting to Refuge Server on " << SERVER_SOCKET_IP << ":" << SERVER_SOCKET_PORT << "...\n";
    try {
        TCPv4Connection conn(SERVER_SOCKET_IP, SERVER_SOCKET_PORT, true);
        conn.connect();
        
        conn.send("/image");
        std::string options_str = conn.receive();
        
        if (options_str.find("no images") != std::string::npos || options_str.find("[ERROR]") != std::string::npos) {
            std::cout << "⚠️  Server notice: " << options_str << "\n";
            conn.send("/exit");
            return;
        }
        
        json options = json::parse(options_str);
        if (options.empty()) {
            std::cout << "⚠️  No satellite images available on server.\n";
            conn.send("/exit");
            return;
        }
        
        std::cout << "\n--- Available Satellite Images ---\n";
        std::vector<std::string> file_list;
        int idx = 1;
        for (auto& [key, val] : options.items()) {
            std::string filename = val.get<std::string>();
            file_list.push_back(filename);
            std::cout << idx << ". " << filename << "\n";
            idx++;
        }
        
        std::cout << "Select image number to process with Canny Edge (0 to cancel): ";
        int choice;
        if (!(std::cin >> choice) || choice <= 0 || choice > static_cast<int>(file_list.size())) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "Operation cancelled.\n";
            conn.send("/exit");
            return;
        }
        
        std::string selected_image = file_list[choice - 1];
        std::cout << "\n🛰️  Requesting processing for: " << selected_image << " (OpenMP accelerated)...\n";
        conn.send(selected_image);
        
        // Receive size of compressed image (and potentially initial bytes of image data)
        std::string initial_chunk = conn.receive();
        size_t pos = 0;
        while (pos < initial_chunk.size() && std::isdigit(static_cast<unsigned char>(initial_chunk[pos]))) {
            pos++;
        }
        
        if (pos == 0) {
            std::cerr << "❌ Error receiving image size from server: " << initial_chunk << "\n";
            conn.send("/exit");
            return;
        }
        
        size_t total_size = std::stoull(initial_chunk.substr(0, pos));
        std::cout << "📥 Receiving compressed edge-detected image (" << total_size << " bytes)...\n";
        
        std::vector<char> image_bytes;
        image_bytes.reserve(total_size);
        
        // If image payload bytes were already received in initial_chunk, preserve them!
        if (pos < initial_chunk.size()) {
            image_bytes.insert(image_bytes.end(), initial_chunk.begin() + pos, initial_chunk.end());
        }
        
        char chunk[8192];
        int client_sock = conn.getSocket();
        
        // Set a socket receive timeout to prevent infinite blocking
        struct timeval tv;
        tv.tv_sec = 10;
        tv.tv_usec = 0;
        setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
        
        while (image_bytes.size() < total_size) {
            size_t to_read = std::min(sizeof(chunk), total_size - image_bytes.size());
            int n = ::recv(client_sock, chunk, to_read, 0);
            if (n <= 0) break;
            image_bytes.insert(image_bytes.end(), chunk, chunk + n);
        }
        
        if (image_bytes.size() != total_size) {
            std::cerr << "⚠️  Warning: Received " << image_bytes.size() << " of " << total_size << " bytes.\n";
        }
        
        std::string gz_filename = "downloaded_" + selected_image + ".gz";
        std::string tif_filename = "downloaded_" + selected_image;
        
        // Write compressed archive
        std::ofstream gz_out(gz_filename, std::ios::binary);
        gz_out.write(image_bytes.data(), image_bytes.size());
        gz_out.close();
        
        // Decompress with zlib to produce final tif
        gzFile gz = gzopen(gz_filename.c_str(), "rb");
        if (gz) {
            std::ofstream tif_out(tif_filename, std::ios::binary);
            char dec_buffer[4096];
            int num_read = 0;
            while ((num_read = gzread(gz, dec_buffer, sizeof(dec_buffer))) > 0) {
                tif_out.write(dec_buffer, num_read);
            }
            gzclose(gz);
            tif_out.close();
            std::cout << "✅ Canny Edge detection completed and image downloaded successfully!\n";
            std::cout << "   📦 Compressed file: " << gz_filename << "\n";
            std::cout << "   🖼️  Decompressed TIFF: " << tif_filename << "\n";
        } else {
            std::cout << "✅ Saved compressed image: " << gz_filename << "\n";
        }
        
        conn.send("/exit");
    } catch (const std::exception& e) {
        std::cerr << "❌ Socket error: " << e.what() << "\n";
    }
}

void request_supplies_update() {
    std::cout << "\n[Socket] Connecting to Refuge Server on " << SERVER_SOCKET_IP << ":" << SERVER_SOCKET_PORT << "...\n";
    try {
        TCPv4Connection conn(SERVER_SOCKET_IP, SERVER_SOCKET_PORT, true);
        conn.connect();
        
        conn.send("/update");
        
        std::cout << "\n--- Update Supplies Transaction ---\n";
        std::cout << "1. Food (meat, vegetables, fruits, water)\n";
        std::cout << "2. Medicine (antibiotics, analgesics, bandages)\n";
        std::cout << "3. Ammo (pistol ammo, rifle ammo, shotgun ammo)\n";
        std::cout << "Select category: ";
        
        int category_choice;
        if (!(std::cin >> category_choice)) {
            std::cin.clear(); std::cin.ignore(10000, '\n');
            conn.send("/return");
            return;
        }
        
        std::string category_key;
        std::vector<std::string> item_options;
        if (category_choice == 1) {
            category_key = "food";
            item_options = {"meat", "vegetables", "fruits", "water"};
        } else if (category_choice == 2) {
            category_key = "medicine";
            item_options = {"antibiotics", "analgesics", "bandages"};
        } else if (category_choice == 3) {
            category_key = "ammo";
            item_options = {"pistol ammo", "rifle ammo", "shotgun ammo"};
        } else {
            std::cout << "Invalid category.\n";
            conn.send("/return");
            return;
        }
        
        std::cout << "\nItems in " << category_key << ":\n";
        for (size_t i = 0; i < item_options.size(); ++i) {
            std::cout << (i + 1) << ". " << item_options[i] << "\n";
        }
        std::cout << "Select item: ";
        int item_idx;
        if (!(std::cin >> item_idx) || item_idx <= 0 || item_idx > static_cast<int>(item_options.size())) {
            std::cin.clear(); std::cin.ignore(10000, '\n');
            conn.send("/return");
            return;
        }
        std::string chosen_item = item_options[item_idx - 1];
        
        std::cout << "Enter new quantity: ";
        int new_quantity;
        if (!(std::cin >> new_quantity) || new_quantity < 0) {
            std::cin.clear(); std::cin.ignore(10000, '\n');
            conn.send("/return");
            return;
        }
        
        std::cout << "\nAuthority Identity (Current user: '" << g_current_user << "'):\n";
        std::cout << "Press [Enter] to send as '" << g_current_user << "', or type 'ubuntu' to test Admin access: ";
        std::string identity;
        std::cin.ignore(10000, '\n');
        std::getline(std::cin, identity);
        if (identity.empty()) {
            identity = g_current_user;
        }
        
        json update_payload;
        update_payload["hostname"] = identity;
        update_payload["supplies"][category_key][chosen_item] = new_quantity;
        
        std::cout << "\nSending payload: " << update_payload.dump() << "\n";
        conn.send(update_payload.dump());
        
        std::string reply = conn.receive();
        if (reply.find("successful") != std::string::npos) {
            std::cout << "✅ " << reply << "\n";
        } else {
            std::cout << "❌ " << reply << "\n";
        }
        
        conn.send("/exit");
    } catch (const std::exception& e) {
        std::cerr << "❌ Socket error: " << e.what() << "\n";
    }
}

void show_menu() {
    int choice = 0;
    do {
        std::cout << "\n============================================\n";
        std::cout << "   Refuge Management System (C++ Client)\n";
        std::cout << "   Active Profile: [" << g_current_user << "] (" << g_db_path << ")\n";
        std::cout << "============================================\n";
        std::cout << "1. Check Supplies (REST HTTP)\n";
        std::cout << "2. Check Alerts (REST HTTP)\n";
        std::cout << "3. Process & Download Satellite Image (Socket + OpenMP Canny Edge)\n";
        std::cout << "4. Update Supplies (Socket - Admin Authorization)\n";
        std::cout << "5. Register New User / Switch Profile\n";
        std::cout << "6. Exit\n";
        std::cout << "Choice: ";
        
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            continue;
        }
        
        if (choice == 1) {
            perform_get_request("/supplies");
        } else if (choice == 2) {
            perform_get_request("/alerts");
        } else if (choice == 3) {
            request_satellite_image();
        } else if (choice == 4) {
            request_supplies_update();
        } else if (choice == 5) {
            std::cout << "\nEnter profile/database name (e.g. 'alice', 'bob.db'): ";
            std::string new_profile;
            std::cin >> new_profile;
            if (!new_profile.empty()) {
                if (new_profile.find(".db") == std::string::npos) {
                    new_profile += ".db";
                }
                authenticate_user(new_profile);
            }
        }
    } while (choice != 6);
    
    std::cout << "\nSurvivor logged out. Stay safe!\n";
}

int main(int argc, char* argv[]) {
    std::string db_file = DEFAULT_DB_NAME;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--reset" || arg == "-r" || arg == "--new") {
            std::remove(DEFAULT_DB_NAME);
            std::cout << "🗑️  Existing " << DEFAULT_DB_NAME << " removed to start fresh registration.\n";
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [options] [profile/database_name]\n\n"
                      << "Options:\n"
                      << "  --reset, -r, --new     Reset default database and trigger new registration\n"
                      << "  <profile_name>         Use a specific profile database (e.g., 'alice', 'bob.db')\n\n"
                      << "Examples:\n"
                      << "  " << argv[0] << "              # Run standard client (user.db)\n"
                      << "  " << argv[0] << " --reset      # Test registration from scratch\n"
                      << "  " << argv[0] << " joel         # Run client with 'joel.db'\n";
            return 0;
        } else {
            db_file = arg;
            if (db_file.find(".db") == std::string::npos) {
                db_file += ".db";
            }
        }
    }
    
    if (!authenticate_user(db_file)) {
        return 1;
    }
    
    show_menu();
    return 0;
}
