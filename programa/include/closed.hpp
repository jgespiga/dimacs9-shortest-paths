#ifndef CLOSED_HPP
#define CLOSED_HPP

#include <vector>
#include <cstdint>

/**
 * @brief Estructura de datos para la lista cerrada
 * 
 * En los algoritmos de búsqueda, la lista cerrada almacena los nodos que ya
 * han sido visitados y expandidos.
 * 
 * Para la implementación se ha decidido usar un vector `std::vector<uint8_t>`en lugar
 * de un set o una función hash ya que, en este caso, al tener nodos perfectamente identificados
 * por un número [0, n) tenemos acceso directo O(1) garantizado, pues el índice del vector
 * corresponde exactamente al id del nodo, y usando esta estructura evitamos complicaciones.
 * 
 * ## Nota
 * Se usa `uint8_t` en lugar de `bool` debido al rendimiento, pues, en principio, de esta
 * manera deberíamos tener una estructura más ótima para las operaciones que queremos realizar.
 * 
 */
class Closed {
    // Vector de nodos: 0 = (No visitado) ; 1 = (Visitado)
    std::vector<uint8_t> closed;

public:
    /**
     * @brief Construye un objeto `Closed` reservando tamaño para todos los nodos
     * 
     * @param n Número total de vértices del grafo
     */
    explicit Closed(std::uint32_t n) : closed(n, 0) {}

    /**
     * @brief Devuelve `true` si el nodo dado `u` está en la lista cerrada
     * 
     * @param u 
     * @return true 
     * @return false 
     */
    inline bool contains(std::uint32_t u) const noexcept {
        // Cualquier cosa distinto de 0 será `true`
        return closed[u] != 0;
    }

    /**
     * @brief Intenta cerrar un nodo
     * - Si el nodo ya estaba cerrado, devuelve false y no hace nada.
     * - En caso de que no estuviese cerrado, lo marca como derrado y devuelve `true`
     * 
     * @param u 
     * @return true 
     * @return false 
     */
    inline bool try_close(std::uint32_t u) noexcept {
        // Comprobamos si ya estaba cerrado
        if (closed[u]) return false;
        // Marcamos como visitado
        closed[u] = 1;
        return true;
    }
};

#endif