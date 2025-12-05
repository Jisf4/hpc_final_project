#pragma once
#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>


// Designación de valor de INF
const int INF = std::numeric_limits<int>::max();

// Función para leer archivo
template <typename T>
std::vector<std::vector<T>> leerArchivo(const std::string& nombreArchivo) {
    std::vector<std::vector<T>> matriz; // Creación de matriz para almacenar datos
    std::ifstream archivo(nombreArchivo); // Archivo de donde se obtienen los valores

    // Verificar existencia del archivo
    if (!archivo) {
        std::cout << "No se pudo abrir el archivo: " << nombreArchivo << std::endl;
        return matriz;
    }

    // Función para armar la matriz
    std::string linea;
    while (getline(archivo, linea)) {
        std::vector<T> fila;
        std::istringstream iss(linea);
        T valor;

        // Verficar rutas imposibles (0) y reemplazarlas por INF
        while (iss >> valor) {
            if(valor == 0)
                fila.push_back(INF);
            else
                fila.push_back(valor);
        }

        matriz.push_back(fila);
    }
    // Cerrar archivo y regresar la matriz
    archivo.close();
    return matriz;
}

// Función de salida de datos a CSV
template <typename T1, typename T2, typename T3>
void writeToCSV(const std::string& filename, const std::tuple<T1, T2, T3>& data) {
    std::ofstream file(filename, std::ios::app);

    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }
    
    // Escribir los resultados en el csv
    file << std::get<0>(data) << ","
         << std::get<1>(data) << ","
         << std::get<2>(data)
         << std::endl;

    file.close();
    std::cout << "Data written to " << filename << std::endl;
}


// Mostrar resultado
template <typename T>
void writeMinPath(std::vector<std::pair<T, T>> const &list, T cost) {
    // Archivo para almacenar los resultados
    std::ofstream file("minPath.txt");
    
    // Revisión de archivo de salida
    if (!file.is_open()) {
        std::cerr << "Failed to open file " << std::endl;
        return;
    }

    // Escribir los resultados
    for (int i = 0; i < list.size(); i++)
        file << list[i].first + 1 << " -> " << list[i].second + 1 << std::endl;

    // Mostrar costo total
    file << "cost: " << cost << std::endl;

    // Cerrar el archivo y mostrar confirmación
    file.close();
    std::cout << "Data written " << std::endl;
}