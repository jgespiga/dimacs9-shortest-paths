#ifndef OPEN_HPP
#define OPEN_HPP

#include <cstdint>
#include <vector>
#include <limits>


/**
 * @brief Implementación de una lista abierta optimizada mediante el algoritmo de Dial's bucketing.
 * 
 * Se ha usado esta estrategía ya que es la más eficiente cuando nos encontramos con un criterio de 
 * ordenación discreto (como este caso) obteniendo una complejidad O(1) amortizado.
 * 
 * En lugar de ordenar los nodos de la forma tradicional, utilizamos un vector con `buckets` donde
 * cada uno de estos corresponde a la distancia.
 * 
 * Así, si queremos insertar un nodo con distancia `D` acumulada simplemente lo colocamos en el bucket
 * `buckets[D]`.
 * 
 * Hemos usado una implementación circular para evitar posibles problemas que puedan surgir con distancias
 * extremadamente grandes no contempladas en un inicio. Esto no debería pasar, pero por si acaso cubrimos 
 * este caso mapeando distancias gigantes a buckets "válidos" mediante el uso del operador módulo `%`.
 * 
 * Esta es la estructura del Dial's bucketing
 * 
 * ```text
 * +------------+
 * |     D1     |
 * +------------+       +------------------------+
 * |     D2     | ----> | Nodos con distancia D2 |
 * +------------+       +------------------------+
 * |     D3     |
 * +------------+
 * ```
 * 
 * Para extender esta idea a A* simplemente sustituimos la distancia acumulada `D` por el coste `f(n)`.
 */
class Open {

private:
    // Tamaño del buffer circular.
    std::uint32_t n_buckets;

    // Estructura de buckets.
    std::vector<std::vector<std::uint32_t>> buckets;

    // Número total de elementos en la lista.
    std::uint32_t n_elements;

    // Bucket con la menor distancia actual
    std::uint32_t pos;

public:
    /**
     * @brief Constructor de la lista abierta
     * 
     * @param buffer_size usamos un número teórico muy grande para estar cubiertos
     */
    explicit Open(std::uint32_t buffer_size = 10000000):
        n_buckets(buffer_size),
        buckets(n_buckets),
        n_elements(0),
        pos(0)
    {}

    /**
     * @brief Devuelve `true` si la lista está vacía.
     * 
     * @return true 
     * @return false 
     */
    [[nodiscard]] inline bool is_empty() const noexcept {
        return n_elements == 0;
    }

    /**
     * @brief Inserta el nodo dado en la lista abierta con la prioridad indicada
     * 
     * @param node 
     * @param priority 
     */
    inline void push(std::uint32_t node, std::uint32_t priority) {
        // Usamos % n_buckets.
        // Si priority es 12.000.000 y n_buckets 10.000.000, el nodo irá al bucket 2.000.000.
        //
        // No existen colisiones de datos porque el rango de la 'ventana deslizante' de nodos activos 
        // es menor que n_buckets, asegurando que el bucket destino siempre está libre al reciclarse.
        buckets[priority % n_buckets].push_back(node);
        
        // Incrementamos el contador de elementos
        n_elements++;
        
        // Si insertamos un nodo con mejor prioridad que la actual,
        // retrocedemos 'pos' para no perderlo.
        if (priority < pos) {
            pos = priority; 
        }
    }

    /**
     * @brief Extrae el nodo con menor distancia (Dial Bucket).
     * 
     * ## Nota
     * 
     * Se asume que esta función no será llamada si `is_empty() == true`
     * 
     * @return std::uint32_t 
     */
    inline std::uint32_t pop() {
        // Buscamos el primer bucket que contenga nodos
        while (n_elements > 0 && buckets[pos % n_buckets].empty()) {
            pos++;
        }

        auto &bucket = buckets[pos % n_buckets];

        // Extraemos el ultimo elemento (usamos LIFO dentro del bucket, no importa
        // ya que todos tienen la misma distancia)
        std::uint32_t node = bucket.back();
        bucket.pop_back();

        // Decrementamos el contador de elementos.
        n_elements--;

        // Devolvemos el nodo extraído
        return node;
    }
};

#endif