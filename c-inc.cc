#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <curl/curl.h>
#include <cstdlib>

std::string logs[] = {
    "[LOG] creando carpeta",
    "[LOG] url obtenida",
    "[LOG] descargando el archivo",
    "[ERROR] archivo no descargado",
    "[ERROR] error en curl",
    "[LOG] extrayendo archivo comprimido"
};

void log(int n) {
    std::cout << logs[n] << '\n';
};

namespace fs = std::filesystem;

std::string DEFAULT_URL = "https://ianlangs.github.io/cpkgs";
std::string DEFAULT_DEST = "/usr/local/include";

size_t write_data(void* ptr, size_t size, size_t nmemb, void* stream) {
    std::ofstream* out = static_cast<std::ofstream*>(stream);
    size_t total = size * nmemb;
    out->write(static_cast<char*>(ptr), total);
    return total;
}

bool is_archive(const std::string& name) {
    return name.size() >= 4 &&
           (name.ends_with(".zip") || name.ends_with(".7z"));
}

bool extract_with_7z(const std::string& archive, const std::string& dest) {
    std::string cmd = "7z x \"" + archive + "\" -o\"" + dest + "\" -y";
    return std::system(cmd.c_str()) == 0;
}

int main(int argc, char** argv) {
    std::string url = DEFAULT_URL;
    std::string file;
    std::string dest = DEFAULT_DEST;

    if (argc == 1 || (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help"))  {
        std::cout << (argc == 1 ? "No diste argumentos. Instrucciones: \n" : "Instrucciones: \n") << R"(c-inc: descarga headers y fuentes C/C++ desde una URL

Uso:
  ./c-inc [archivo]                 
  ./c-inc -f <archivo>              
  ./c-inc -u <url> -f <archivo>     
  ./c-inc -f <archivo> -d <carpeta> 

Opciones:
  -h, --help       
  -u, --url URL    
  -f, --file FILE  
  -d, --dest DIR   

Soporta:
  - Extracción automática de .zip y .7z

Ejemplos:
  ./c-inc types.hpp
  ./c-inc utils.zip
  ./c-inc -f libmath.zip -d vendor
)" << '\n';
        return 0;
    }

    if (argc == 2) {
        file = argv[1];
    } else {
        for(int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if((arg == "-u" || arg == "--url") && i + 1 < argc) {
                url = argv[++i];
            } else if((arg == "-f" || arg == "--file") && i + 1 < argc) {
                file = argv[++i];
            } else if((arg == "-d" || arg == "--dest") && i + 1 < argc) {
                dest = argv[++i];
            } else {
                std::cerr << "Argumento desconocido: " << arg << "\n";
            }
        }
    }

    if(file.empty()) {
        std::cerr << "Debes especificar un archivo con -f <file>\n";
        return 1;
    }

    fs::create_directories(dest);
    log(0);

    std::string full_url = url;
    if(full_url.back() != '/') full_url += "/";
    full_url += file;
    log(1);

    std::string local_path = dest + "/" + file;

    CURL* curl = curl_easy_init();
    if(!curl) {
        std::cerr << "Error inicializando curl\n";
        log(4);
        return 1;
    }

    std::ofstream ofs(local_path, std::ios::binary);
    if(!ofs.is_open()) {
        std::cerr << "No se pudo crear archivo local: " << local_path << "\n";
        log(3);
        return 1;
    }

    curl_easy_setopt(curl, CURLOPT_URL, full_url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ofs);

    CURLcode res = curl_easy_perform(curl);

    if(res != CURLE_OK) {
        std::cerr << "Error descargando: " << curl_easy_strerror(res) << "\n";
        ofs.close();
        fs::remove(local_path);
        curl_easy_cleanup(curl);
        log(3);
        return 1;
    }

    curl_easy_cleanup(curl);
    ofs.close();

    std::cout << "[+] Archivo descargado en: " << local_path << "\n";

    if (is_archive(file)) {
        log(5);
        if (!extract_with_7z(local_path, dest)) {
            std::cerr << "Error extrayendo archivo\n";
            return 1;
        }
        fs::remove(local_path);
        std::cout << "[+] Extraído correctamente\n";
    }

    return 0;
}
