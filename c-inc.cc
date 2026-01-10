#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <curl/curl.h>

std::string logs[] = {"[LOG] creando carpeta", "[LOG] url obtenida", "[LOG] descargando el archivo", "[ERROR] archivo no descargado", "[ERROR] error en curl"};

void log(int n) {
    std::cout << logs[n++] << '\n';
};


namespace fs = std::filesystem;

// Variables por defecto
std::string DEFAULT_URL = "https://ianlangs.github.io/cpkgs";
std::string DEFAULT_DEST = "/usr/local/include";

// Función callback para libcurl
size_t write_data(void* ptr, size_t size, size_t nmemb, void* stream) {
    std::ofstream* out = static_cast<std::ofstream*>(stream);
    size_t total = size * nmemb;
    out->write(static_cast<char*>(ptr), total);
    return total;
}

int main(int argc, char** argv) {
    std::string url = DEFAULT_URL;
    std::string file;
    std::string dest = DEFAULT_DEST;
    // Parseo simple de argumentos

    if (argc == 1 || (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help"))  {
        std::cout << (argc == 1 ? "No diste argumentos. Instrucciones: \n" : "Instrucciones: \n") << R"(c-inc: descarga headers y fuentes C/C++ desde una URL

Uso:
  ./c-inc [archivo]                 # Descarga archivo usando URL y carpeta por defecto
  ./c-inc -f <archivo>              # Especifica archivo a descargar
  ./c-inc -u <url> -f <archivo>     # Cambia URL base
  ./c-inc -f <archivo> -d <carpeta> # Cambia carpeta destino

Opciones:
  -h, --help       Muestra este mensaje de ayuda
  -u, --url URL    URL base para descargar (default: https://ianlangs.github.io/cpkgs)
  -f, --file FILE  Archivo a descargar (obligatorio si no se pasa solo como argumento)
  -d, --dest DIR   Carpeta destino (default: include)

Ejemplos:
  ./c-inc MiClase.hpp
  ./c-inc -f MiClase.hpp -u https://raw.githubusercontent.com/usuario/repo/main/include
  ./c-inc -f MiClase.hpp -d src/vendor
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

    // Crear carpeta destino si no existe
    fs::create_directories(dest);
    log(1);

    // URL completa
    std::string full_url = url;
    if(full_url.back() != '/') full_url += "/";
    full_url += file;
    log(2);

    // Archivo local
    std::string local_path = dest + "/" + file;

    CURL* curl = curl_easy_init();
    if(!curl) {
        std::cerr << "Error inicializando curl\n";
        log(3);
        return 1;
    }

    std::ofstream ofs(local_path, std::ios::binary);
    if(!ofs.is_open()) {
        std::cerr << "No se pudo crear archivo local: " << local_path << "\n";
        log(2);
        return 1;
    }

    curl_easy_setopt(curl, CURLOPT_URL, full_url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ofs);
    CURLcode res = curl_easy_perform(curl);

    if(res != CURLE_OK) {
        std::cerr << "Error descargando: " << curl_easy_strerror(res) << "\n";
        ofs.close();
        fs::remove(local_path); // borrar si fallo
        curl_easy_cleanup(curl);
        log(2);
        return 1;
    }

    curl_easy_cleanup(curl);
    ofs.close();
    std::cout << "[+] Archivo descargado en: " << local_path << "\n";

    log(1);
    return 0;
}

