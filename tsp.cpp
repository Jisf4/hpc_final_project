#include<bits/stdc++.h>  
#include <omp.h>  
#include "reader.h"  
#include <ctime>
#include <chrono>  
/*  Inclusión de las librerías estándar de C++
    Incluir librería de paralelización OpenMP
    Header para datos del archivo de prueba
    Librería para tiempos
    Librería para medición de tiempos
*/
template <typename T> // Plantilla para la función;
void print(std::vector<std::vector<T>> graph) { // Mostrar el grafo del problema 
    for(const auto& i: graph){  // Recorrer fila
        for(const auto& j: i){  // Recorrer columna
            if(j == INF) std::cout << "INF        "; // Reemplazar INF
            else std::cout << j << "        ";
        }
        std::cout << std::endl; // Espacio entre líneas
    }
    std::cout << std::endl; // Espacio al final del recorrido
}

template <typename T>
struct Node // Nodo para B&B
{
    std::vector<std::pair<T, T>> path; // Almacenamiento de ruta parcial
    std::vector<std::vector<T>> matrix_reduced; // Almacenamiento de matriz de costo reducida para lower bound
    T cost;// Costo del nodo
    int vertex; // última ciudad visitada en este nodo
    int level; // Nivel del nodo

};

template <typename T> 
Node<T>* newNode(std::vector<std::vector<T>> matrix_parent, std::vector<std::pair<T, T>> const &path, int level, int i, int j, int N)
{ // Función para creación de nuevo nodo
    auto node = new Node<T>; // Creación de nuevo nodo

    // Obtener el camino parcial del nodo padre
    node->path = path;
    if (level != 0)
        node->path.push_back(std::make_pair(i, j));

    
    node->matrix_reduced = matrix_parent; // Obtener matriz reducida del nodo padre

    for (int k = 0; level != 0 && k < N; k++) // Aplicar las restricciones de reingreso al nodo
    {
        node->matrix_reduced[i][k] = INF;
        node->matrix_reduced[k][j] = INF;
    }

    node->matrix_reduced[j][0] = INF; // Evita que se regrese al primer nodo
    node->level = level; // Inidica cuantas ciudades se han ingresado
    node->vertex = j; // Almacena la última ciudad visitada
    return node; // Devuelve el nodo creado
}

template <typename T>
void reduce_row(std::vector<std::vector<T>> &matrix_reduced, std::vector<T> &row, int N) 
{ // Reducción por filas

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (matrix_reduced[i][j] < row[i])
                row[i] = matrix_reduced[i][j]; // Revisa cada fila para encontrar el costo mínimo y lo almacena

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (matrix_reduced[i][j] != INF && row[i] != INF)
                matrix_reduced[i][j] -= row[i]; // Resta el valor mínimo a cada fila
}


template <typename T>
void reduce_column(std::vector<std::vector<T>> &matrix_reduced, std::vector<T> &col, int N)
{// Reducción por columnas

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (matrix_reduced[i][j] < col[j])
                col[j] = matrix_reduced[i][j]; // Revisa cada columna para encontrar el costo mínimo y lo almacena

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (matrix_reduced[i][j] != INF && col[j] != INF)
                matrix_reduced[i][j] -= col[j]; // Resta el valor mínimo a cada columna
}


template <typename T>
T cost_calculation(std::vector<std::vector<T>> &matrix_reduced, int N)
{ // Cálculo del costo total
    T cost = 0; // Inicializar el costo
    std::vector<T> row(N, INF); // Creación de un vector de fila para N ciudades con valor INF
    reduce_row(matrix_reduced, row, N); // Reducción de filas
    std::vector<T> col(N, INF); // Creación de un vector de columna para N ciudades con valor INF
    reduce_column(matrix_reduced, col, N); // Reducción de columnas

    for (int i = 0; i < N; i++)
        cost += (row[i] != INF) ? row[i] : 0,
            cost += (col[i] != INF) ? col[i] : 0; // Sumar el valor del costo si es diferente de INF

    return cost; // Regresar el costo
}

template <typename T>
void printPath(std::vector<std::pair<T, T>> const &list)
{ // Visualización del camino obtenido
    for (int i = 0; i < list.size(); i++)
        std::cout << list[i].first + 1 << " -> " << list[i].second + 1 << std::endl;
}

template <typename T>
class comp { // Clase comparadora para verificar que nodo es más prioritario
public:
    bool operator()(const Node<T>* lhs, const Node<T>* rhs) const
    {
        return lhs->cost > rhs->cost; // Verifica el nodo de menor costo
    }
};



template <typename T>
Node<T>* TSPbranchandbound(std::vector<std::vector<T>> &adjacensyMatrix)
{ // Función B&B. Recibe matriz de distancias entre ciudades

    // Crea la lista de prioridad utilizando la clase comp para ordenar por menor costo
    std::priority_queue<Node<T>*, std::vector<Node<T>*>, comp<T>> pq;

    // Inicialización de variables
    std::vector<std::pair<T, T>> v; // vector para el camino
    int N = adjacensyMatrix[0].size(); // Número de ciudades
    
    auto root = newNode<T>(adjacensyMatrix, v, 0, -1, 0, N); // Creación de nodo raíz 
    root->cost = cost_calculation(root->matrix_reduced, N); //Calcula el costo inicial    
    pq.push(root); // Insertar en la cola
    
    while (!pq.empty()) // Bucle principal
    {
        auto min = pq.top(); // Extracción de nodo con menor costo
        pq.pop();


        int i = min->vertex; // Verifica si se recorrieron todas las ciudades y regresa a la ciudad inicial
        if (min->level == N - 1)
        {          
            min->path.push_back(std::make_pair(i, 0));
            return min;
        }


        // Expansión de hijos con paralelización
        #pragma omp parallel for shared(min) schedule(dynamic)
        // Visitar todas las ciudades posibles a partir de la ciudad actual
        for (int j = 0; j < N; j++)
        {
            if (min->matrix_reduced[i][j] != INF)
            { // Verificación ingnorando las ciudades que no puede visitar
                Node<T>* child = newNode<T>(min->matrix_reduced, min->path, min->level + 1, i, j, N); // Creación de nuevo nodo
                child->cost = min->cost + min->matrix_reduced[i][j] + cost_calculation<T>(child->matrix_reduced, N); // Cálculo del costo del hijo
                #pragma omp critical
                // Inserta el hijo en la lista de prioridad
                pq.push(child);
            }
        }
        // Liberar memoria
        delete min;
    }

    // Si no se encuentra solución retorna 0
    return 0;
}

// Función principal
int main(int argc, char *argv[]) {

    // Nombre del archivo, primer argumento
    std::string nodes = argv[1];
    std::string formato = "nodos.txt";
    std::string nombreArchivo = nodes + formato;
    // Nombre de archivo de salida
    std::string outputFile = "output.csv";
    // Número de hilos, segundo argumento
    int threads = std::stoi(argv[2]);
    // Establecer número de hilos para OpenMP
    omp_set_num_threads(threads);
    // Obtener la matriz de ciudades
    auto matrix = leerArchivo<int>(nombreArchivo);

    /*Matriz de adyacencia de prueba*/
    /*Resultado esperado: 28*/
    std::vector<std::vector<int>> ad =
    {
        { INF, 20, 30, 10, 11 },
        { 15,  INF, 16,  4,  2 },
        { 3,   5,  INF, 2,  4 },
        { 19,   6,   18,   INF, 3 },
        { 16,   4,   7,   16, INF }
    };

    std::vector<std::vector<int>> test = {
        {INF,  3,  4,  2,  7},
        {3,  INF,  4,  6,  3},
        {4,  4,  INF,  5,  8},
        {2,  6,  5,  INF,  6},
        {7,  3,  8,  6,  INF}
    };
    // Cálculo de tiempo
    auto start = std::chrono::high_resolution_clock::now();	
    // Ejecución de B&B, se almacena el nodo solución
    auto ans = TSPbranchandbound(matrix);
    auto finish = std::chrono::high_resolution_clock::now();
    // Determinar tiempo de ejecución
    std::chrono::duration<double> elapsed = finish - start;
	std::cout << std::fixed << std::setprecision(5) << elapsed.count() << std::endl;
    // Almacenar datos para enviarlos al CSV
    auto data = std::make_tuple(threads, nodes, elapsed.count());
    writeToCSV<int>(outputFile, data);
    writeMinPath<int>(ans->path, ans->cost);
}

//https://people.sc.fsu.edu/~jburkardt/datasets/tsp/tsp.html
