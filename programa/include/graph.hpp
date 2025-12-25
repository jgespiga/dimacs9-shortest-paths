#ifndef GRAPH_HPP
#define GRAPH_HPP

#include <vector>
#include <utility>
#include <cstdint>
#include <string>


/**
 * @brief Implementacion de un Grafo dirigido y ponderado CSR (Compressed Sparse Row)
 * 
 * La estructura CSR almacena un grafo disperso de forma muy compacta en memoria lo que 
 * hace muy eficientes los recorridos de los vecinos de un nodo (esencial en los algoritmos
 * de búsqueda).
 * 
 * Además reduce considerablemente el número de estructuras que necesitamos para construirlo.
 * En una implementación normal de un grafo solemos encontrar un vector por cada nodo que almacena
 * la lista de adyacencia de dicho nodo, sin embargo, gracias a la estructura CSR, logramos hacer esto
 * con solo dos vectores.
 * 
 * Esto se hace a coste de un algo más de complejidad a la hora de construir el grafo y de comprender
 * la estructura de datos, no obstante, dada la envergadura de los mapas que pretendemos resolver, nos 
 * parece un coste asumible.
 * 
 * El grafo se modela con con el numero de vectores `n_vertex` y el numero de aristas `n_edges`.
 * 
 * Como hemos mencionado, solo necesitamos dos vectores:
 * 
 * - edges: vector de tamaño n_edges que contiene todas las aristas (vecinos) del grafo.
 *          hemos decidido utilizar este vector en vez de el que se suele usar col_idx puesto
 *          que, al ser un grafo ponderado, nos parece más cómodo almacenar todo junto:
 *          [nodo de destino(vecino) y peso de esta arista].
 *          Además, como el propósito de la práctica es ejecutar algoritmos de búsqueda sobre este
 *          grafo, prácticamente siempre nos va a interesar leer los vecinos junto con el peso de la 
 *          arista que nos lleva hasta ellos. Así, esta implementación mejora la localidad de caché 
 *          en estas lecturas al almacenar ambos datos en el mismo sitio.
 * 
 * - row_ptr: Vector que define para cada vértice u, el rango de aristas salientes (vecinos) que le 
 *            corresponden. Así, para un vértice u, sabemos que sus vecinos comienzan en la posición
 *            row_ptr[u] y terminan en row_ptr[u + 1] dentro del vector de aristas
 * 
 * Esta estructura se entiende de la siguiente forma
 * 
 * ```text
 *    
 *    row_ptr
 *      +---------+
 * 0 -> |    0    | 
 *      +---------+
 * 1 -> |    2    | -> El nodo 0 tiene 2 vecinos (0 + 2 = 2)
 *      +---------+    
 * 2 -> |    5    | -> El nodo 1 tiene 3 vecinos (2 + 3 = 5)
 *      +---------+
 * 
 * Por tanto, dentro del vector de aristas tendríamos
 * 
 *      +---------+ <--------+
 * 0 -> |    v    |          |
 *      +---------+          |---> Vecinos del nodo 0 
 * 1 -> |    v    |          |
 *      +---------+ <--------+
 * 2 -> |    v    |          |
 *      +---------+          |
 * 3 -> |    v    |          |---> Vecinos del nodo 1
 *      +---------+          |
 * 4 -> |    v    |          |
 *      +---------+ <--------+         
 * ```
 * 
 */
class Graph {
public:
    // Número de vértices
    int n_vertex;
    // Número de aristas
    int n_edges;

    // Peso máximo de la arista usado para construir la lista `Open`
    std::uint32_t max_edge_weight = 0;

    /**
     * @brief Arista del grafo CSR
     * 
     */
    struct Edge {
        // Indice del vértice de destino
        std::uint32_t to;
        // Peso de la arista
        std::uint32_t weight;
    };

    struct Coord {
        int lon{};
        int lat{};
    };

    // Vector que almacena los vértices del grafo.
    // Lo llamamos `row_ptr` por convención para grafos CSR.
    std::vector<std::uint32_t> row_ptr;

    // Vector de vecinos / aristas.
    std::vector<Edge> edges;

    std::vector<Coord> coords;

    /**
     * @brief Constructor de la clase Graph
     * 
     */
    Graph(): n_vertex(0), n_edges(0), max_edge_weight(0) {}

    Graph(int v, int e): n_vertex(v), n_edges(e), max_edge_weight(0) {
        row_ptr.resize(n_vertex + 1);
        edges.resize(n_edges);
        coords.resize(n_vertex);
    }
    
    /**
     * @brief Lee los archivos .gr y .co y construye el grafo
     * 
     * @param gr_path 
     * @param co_path 
     * @return Graph 
     */
    static Graph build_from_files(const std::string& gr_path, const std::string& co_path);
    
};

#endif