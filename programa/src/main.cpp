#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include "../include/graph.hpp"
#include "../include/engine.hpp"

/**
 * @brief Imprime por pantalla las estadísticas solicitadas por la práctica
 * 
 * @param res 
 * @param seconds 
 */
void print_stats(const EngineResult& res, double seconds) {
    // Calcula los nodos expandidos por segundo
    const double rate = (seconds > 0.0) ? (static_cast<double>(res.expansions) / seconds) : 0.0;

    if (res.cost != INF) {
        std::cout << "Solución óptima encontrada con coste: " << res.cost << "\n";
    } else {
        std::cout << "No se encontró solución (destino inalcanzable)\n";
    }

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "\nTiempo de ejecución: " << seconds << " s\n";
    std::cout << "# expansiones: " << res.expansions << " (" << rate << " nodes/sec)\n";
}


/**
 * @brief Guarda la solución en el archivo de salida
 * 
 * @param out_path 
 * @param g 
 * @param res 
 * @param origin 
 * @param target 
 */
void save_solution(
    const std::string& out_path, 
    const Graph& g, 
    const EngineResult& res, 
    std::uint32_t origin, 
    std::uint32_t target
) {
    
    // No se ha encontrado solución
    if (res.cost == INF) return;

   
    std::vector<std::uint32_t> path;
    std::uint32_t curr = target;

    // Recorremos de atrás a alante.
    while (curr != INF) {
        path.push_back(curr);
        if (curr == origin) break;
        curr = res.parent[curr];
    }

    // Invertimos el vector para tener el camino en el orden correcto
    std::reverse(path.begin(), path.end());

    // Archivo para la solución final.
    std::ofstream out_file(out_path);
    if (!out_file.is_open()) {
        std::cerr << "Error: No se pudo crear el archivo " << out_path << "\n";
        return;
    }

    for (size_t i = 0; i < path.size(); ++i) {
        std::uint32_t u = path[i];
        
        // Convertimos de 0-based a 1-based
        out_file << (u + 1);

        // Si no es el último nodo, buscamos el peso de la arista al siguiente
        if (i < path.size() - 1) {
            std::uint32_t v = path[i+1];
            std::uint32_t weight = 0;
            
            // Acceso a la estructura interna del grafo (usamos 0-based)
            for (std::uint32_t k = g.row_ptr[u]; k < g.row_ptr[u+1]; ++k) {
                if (g.edges[k].to == v) {
                    weight = g.edges[k].weight;
                    break;
                }
            }

            // Escribimos con el formato pedido
            out_file << " - (" << weight << ") - ";
        }
    }
    out_file << "\n";
    out_file.close();
    std::cout << "\nCamino guardado correctamente en: " << out_path << "\n";
}

/**
 * @brief Gestiona la configuración inicial, lee los archivos del mapa y ejecuta la
 * búsqueda del camino más corto entre dos puntos tras haber procesado los
 * argumentos de entrada.
 *
 * @param argc (int): El número de argumentos pasados por línea de comandos.
 * @param argv (char*[]): Vector de cadenas de texto que contiene:
 * 
 * - [0]: Nombre del ejecutable.
 * - [1]: ID del nodo de origen (empezando en 1).
 * - [2]: ID del nodo de destino (empezando en 1).
 * - [3]: Nombre base del mapa (el programa buscará archivos .gr y .co).
 * - [4]: Ruta del archivo donde se guardará la solución.
 * 
 * @return int: Código de salida (0 si tiene éxito, 1 si hay errores).
 */
int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Uso: " << argv[0] << " <org> <dest> <mapa> <out>\n";
        return 1;
    }

    // Nombre del mapa
    const std::string map = argv[3];
    // Fichero de salida
    const std::string out_path = argv[4];

    // Leemos el origen y el destino pasando a 0-based que es lo que usa nuestra
    // implementación.
    std::uint32_t origin = static_cast<std::uint32_t>(std::stoul(argv[1]));
    std::uint32_t target = static_cast<std::uint32_t>(std::stoul(argv[2]));

    try {
        // Generamos el grafo a partir del mapa y las coordenadas
        Graph g = Graph::build_from_files(map + ".gr", map + ".co");

        // Verificamos que los nodos solicitados existan en el mapa
        const std::uint32_t total_nodes= static_cast<std::uint32_t>(g.n_vertex);
        if (origin < 1 || origin > total_nodes || target < 1 || target > total_nodes) {
            std::cerr << "Error: origen/destino fuera de rango (1 - " << total_nodes << ").\n";
            return 1;
        }

        // Convertimos a indices 0-based para usarlos con nuestras estructuras internas
        --origin;
        --target;

        // Estadísticas iniciales tras la creación del grafo.
        std::cout << "\n# vertices: " << g.n_vertex << "\n";
        std::cout << "# arcos: " << g.n_edges << "\n";

        // // Ejecución con el algoritmo A*.
        //
        // auto hitos = selectFarthestLandmarks(g, 3);
        // precomputeLandmarks(g, hitos);
        // // Solo contamos el tiempo del propio algoritmo, no de la precomputación.
        // auto t0 = std::chrono::steady_clock::now();
        // EngineResult res = astar(g, origin, target);
        // auto t1 = std::chrono::steady_clock::now();
        
        // Ejecución con el algoritmo de Dijkstra.
        auto t0 = std::chrono::steady_clock::now();
        EngineResult res = find_shortest_path(g, origin, target);
        auto t1 = std::chrono::steady_clock::now();

        // Informamos del resultado de la búsqueda
        print_stats(res, std::chrono::duration<double>(t1 - t0).count());
        // Guardamos la solución en el archivo de salida.
        save_solution(out_path, g, res, origin, target);
    } catch (const std::exception& e) {
        // Ha ocurrido un error, lo informamos por la salida de estándar de error.
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    // La ejecución ha finalizado correctamente.
    return 0;
}