#ifndef ENGINE_HPP
#define ENGINE_HPP

#include "graph.hpp"
#include <vector>
#include <cstdint>
#include <algorithm>
#include <limits>

// Constante de infinito
constexpr std::uint32_t INF = std::numeric_limits<std::uint32_t>::max();

/**
 * @brief Estructura utilizada para almacenar las estadísticas de la búsqueda
 * 
 */
struct EngineResult {
    // Coste del camino encontrado
    std::uint32_t cost;
    // Número de expansiones realizadas
    std::uint64_t expansions;
    // Vector de padres para reconstruir el camino
    std::vector<std::uint32_t> parent;
};

/**
 * @brief Matriz de distancias precomputadas desde los Hitos
 * 
 * Estructura: dist_from_landmark[id_hito][id_nodo] 
 * 
 * Su proposito es almacenar la distancia real desde un hito específico hacía todos 
 * los nodos del grafo. Se utiliza dentro de la función `heuristic()` para estimar distancias.
 */
extern std::vector<std::vector<std::uint32_t>> dist_from_landmark;

/**
 * @brief Algoritmo de Dijkstra
 *  
 * Se trata de la implementación estándar de un algoritmo de Dijkstra
 * 
 * @param g 
 * @param origin 
 * @param target 
 * @return EngineResult 
 */
EngineResult find_shortest_path(const Graph& g, std::uint32_t origin, std::uint32_t target);

/**
 * @brief Calcula la heurística ALT (A*, Landmarks, Triangle inequality)
 * 
 * Esta funcion estima la distancia mínima desde el nodo `u` hasta `target`
 * 
 * Esta implementación hace uso de distancias precomputadas hacia/desde un conjunto de nodos (Hitos)
 * 
 * La función itera sobre todos los hitos disponibles y devuelve la cota inferior máxima
 * encontrada. Cuanto mayor sea este valor, más "ajustada" es la heurística y más 
 * nodos poda el algoritmo A*, sin perder la garantía de optimalidad.
 * 
 * Esta heurística es especialmente buena cuando se trata de expandir pocos nodos, mostrando
 * grandes diferencias con respecto a una búsqueda no heurística como Dijkstra
 * 
 * @param u 
 * @param target 
 * @return std::uint32_t 
 */
inline std::uint32_t heuristic(std::uint32_t u, std::uint32_t target) noexcept {
    // Si no hemos precomputado los hitos, la heurística no puede estimar nada
    // Esto convertiría a nuestro A* en Dijkstra
    if (dist_from_landmark.empty()) return 0;

    // Mejor estimación encontrada hasta ahora
    std::uint32_t max_h = 0;

    // Iteramos sobre todos los vectores de distancias de los hitos.
    for (const auto& distances : dist_from_landmark) {
        std::uint32_t d_L_target = distances[target];
        std::uint32_t d_L_u = distances[u];

        if (d_L_target != INF && d_L_u != INF) {
            // Desigualdad triangular: h = |dist(L,target) - dist(L,u)|
            std::uint32_t h_val = (d_L_target > d_L_u) ? (d_L_target - d_L_u) : (d_L_u - d_L_target);
            
            // Buscamos la restricción más fuerte. Si un hito dice que estamos "al menos a 10"
            // y otro dice "al menos a 100", sabemos que estamos al menos a 100.
            if (h_val > max_h) max_h = h_val;
        }
    }

    return max_h;
}

/**
 * @brief Ejecuta un Dijkstra completo desde un nodo `start_node` hacia todos los demás
 * 
 * Su objetivo es llenar el vector `distances`. Se usa para calcular las distancias de los hitos.
 * 
 * @param g 
 * @param start_node 
 * @param distances 
 */
void runDijkstra(const Graph& g, std::uint32_t start_node, std::vector<std::uint32_t>& distances);

/**
 * @brief Precomputa las distancias de los hitos en paralelo.
 * 
 * @details Utiliza `std::async` para lanzar un hilo por cada hito.
 * 
 * Rellena la matriz global `dist_from_landmark`.
 * 
 * @param g 
 * @param landmark_ids 
 */
void precomputeLandmarks(const Graph& g, const std::vector<std::uint32_t>& landmark_ids);

/**
 * @brief Selecciona hitos utilizando una estrategia voraz de "punto más lejano".
 * 
 * @details El funcionamiento del algoritmo es el siguiente:
 * 1. Comienza en el nodo 0 (aleatorio)
 * 2. Ejecuta Dijkstra para encontrar el nodo más lejano a este.
 * 3. Añade ese nodo como hito
 * 4. Repite usando el último hito encontrado como origen.
 * 
 * Esta dispersión de los hitos es de gran utilidad para triangular mejor el grafo
 * para la heurística elegida ya que los hitos en los extremos del mapa proporcionan mejores
 * cotas inferiores.
 * 
 * @param g 
 * @param num_landmarks 
 * @return std::vector<std::uint32_t> 
 */
std::vector<std::uint32_t> selectFarthestLandmarks(const Graph& g, size_t num_landmarks);

/**
 * @brief Algoritmo A*
 * 
 * La búsqueda es guiada por la función de evaluación f(n) = g(n) + h(n)
 * - g(n): Coste real desde el origen hasta n
 * - h(n) Estimación heurística desde n hasta el destino (ver `heuristic()`)
 * 
 * @param g 
 * @param origin 
 * @param target 
 * @return EngineResult 
 */
EngineResult astar(const Graph& g, std::uint32_t origin, std::uint32_t target);



#endif