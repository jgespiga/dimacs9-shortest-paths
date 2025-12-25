#include "../include/graph.hpp"

#include <fstream>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <charconv>
#include <iostream>
#include <cctype>


/**
 * @brief Namespace anónimo
 * 
 * Contiene los helpers usados para parsear los archivos y construir el grafo.
 * 
 */
namespace {

/**
 * @brief Estructura auxiliar para almacenar las dimensiones del grafo.
 * 
 */
struct GraphDimensions {
    // Número de vertices
    std::uint32_t n = 0;
    // Número de aristas
    std::uint32_t m = 0;
};

/**
 * @brief Utilidad para leer del archivo.
 * 
 * Carga un número leído en la variable `out` y avanza el puntero `p`.
 * 
 * Gracias a esta función, utilizando std::from_chars, nos ahorramos
 * tener que usar std::istringstream que es mucho más lento. 
 * Esta es la forma más eficiente que hemos encontrado de leer archivos tan grandes.
 * 
 * La decisión de hacer esté helper genérico viene motivada porque en nuestra
 * implementación del grafo tenemos dos tipos de variables para números enteros:
 * Unas sin signo (para más eficiencia en los id de los nodos) y otras con signo
 * (necesarias para la longitud y latitud). Así, haciendo esta función genérica,
 * nos evitamos tener que repetir su implementación dos veces para leer las coordenadas
 * y las ids.
 * 
 * @tparam T 
 * @param p Referencia a nuestro puntero de lectura
 * @param end Final
 * @param out // Referencia a la variable donde queremos almacenar el número leído
 */
template <typename T>
inline void extract_value(const char *& p, const char * end, T& out) {
    // Primero saltamos los espacios en blanco
    while (p < end && *p == ' ') {
        p++;
    }

    // std::from_chars nos devuelve un puntero que apunta justo después
    // del último dígito leído.
    auto res = std::from_chars(p, end, out);

    // Así, solo tenemos que actualizar nuestro puntero (el que estamos usando)
    // para leer) para la siguiente lectura.
    p = res.ptr;
}

GraphDimensions obtain_graph_data(const std::string& gr_path) {
    std::ifstream gr(gr_path);
    if (!gr) {
        throw std::runtime_error("Error al abrir el fichero .gr: " + gr_path);
    }

    std::string line;
    GraphDimensions dimensions;

    while (std::getline(gr, line)) {
        if (line.empty() || line[0] == 'c') continue;
        if (line[0] == 'p') {
            // Hemos encontrado la línea: p sp <n_nodos> <n_arcos>

            // Leemos a través del puntero `p` (lo vamos desplazando).
            const char* p = line.data();
            const char* end = line.data() + line.size();

            while (p < end && !std::isdigit(*p)) {
                p++;
            }

            // Leemos el valor de n y m
            extract_value(p, end, dimensions.n);
            extract_value(p, end, dimensions.m);

            break;
        }
    }

    if (dimensions.n == 0) {
        throw std::runtime_error("Cabecera 'p' no encontrada en .gr");
    }

    // Devolvemos las dimensiones del grafo
    return dimensions;
}


void load_coords(const std::string& co_path, Graph& g) {
    std::ifstream co(co_path);
    if (!co) {
        throw std::runtime_error("Error al abrir el fichero: " + co_path);
    }

    // Leemos cada linea del archivo .co y almacenamos las coordenadas
    std::string line;
    while (std::getline(co, line)) {
        if (line.empty() || line[0] == 'c') continue;
        if (line[0] == 'v') {
            // Formato de la línea: v id lon lat
            
            // Le sumamos `1` ya que debemos ignorar la `v`
            const char* p = line.data() + 1;
            const char* end = line.data() + line.size();

            std::uint32_t id{};
            int lon{};
            int lat{};
            
            extract_value(p, end, id);
            extract_value(p, end, lon);
            extract_value(p, end, lat);

            // Guardamos las coordenadas. Hay que tener en cuenta que estas
            // coordenadas vienen multiplicadas por 1e6 en los grafos DIMACS.
            //
            // En caso de usarlas en un futuro, habría que dividirlas por 1e6 para obtener
            // las coordenadas reales esperadas. 
            g.coords[id - 1].lon = lon;
            g.coords[id - 1].lat = lat;
        }
    }
}

/**
 * @brief Estructura temporal para almacenar las aristas
 * 
 * Es necesaria ya que para construir un CSR necesitamos saber con antelación
 * el grado (numero de aristas) de cada nodo para así reservar el espacio
 * suficiente en el vector de vecinos.
 */
struct TmpEdge {
    std::uint32_t from;
    std::uint32_t to;
    std::uint32_t weight;
};

/**
 * @brief Funcion que lee todas las aristas y las almacena en un vector temporalmente.
 * 
 * ## Nota: 
 * 
 * No podemos añadirlas directamente al grafo ya que, por definición, para construir
 * un grafo de tipo CSR, necesitamos obligatoriamente conocer el grado(número de aristas salientes)
 * de cada nodo antes de añadir ninguna arista al vector de `edges`.
 * 
 * Por ello, volcamos toda la información en un vector temporal, y despues construimos el grafo
 * una vez conocidos los grados (que se almacenan en el vector `degree`)
 * 
 * Adicionalmente, esta función va actualizando el valor max_w, guardando en él el peso máximo encontrado
 * entre las aristas del grafo
 * 
 * @param gr_path 
 * @param degree 
 * @param n 
 * @param m 
 * @param max_w
 * @return std::vector<TmpEdge> 
 */
std::vector<TmpEdge> read_edges_and_degrees(
    const std::string& gr_path,
    std::vector<std::uint32_t>& degree,
    std::uint32_t n,
    std::uint32_t m,
    std::uint32_t & max_w
) {
    std::ifstream gr(gr_path);
    if (!gr) {
        throw std::runtime_error("No se pudo abrir el fichero .gr: " + gr_path);
    }

    std::string line;

    // saltar hasta la linea 'p'
    while (std::getline(gr, line)) {
        if (line.empty() || line[0] == 'c') continue;
        if (line[0] == 'p') break;
    }

    std::vector<TmpEdge> tmp;
    // TODO: revisar esto
    tmp.reserve(m);

    while (std::getline(gr, line)) {
        // Saltamos todas las lineas hasta que comienza la definición de aristas.
        if (line.empty() || line[0] == 'c') {
            continue;
        }

        if (line[0] == 'a') {
            // Formato de la linea: a u v w

            // De nuevo le sumamos `1` para ignorar la `a`
            const char* p = line.data() + 1;
            const char* end = line.data() + line.size();

            std::uint32_t from{}, to{}, w{};

            // Leemos los valores de from, to y weight
            extract_value(p, end, from);
            extract_value(p, end, to);
            extract_value(p, end, w);

            if (from == 0 || from > n || to == 0 || to > n) {
                throw std::runtime_error("Arista con vértice fuera de rango en .gr");
            }

            if (w > max_w) {
                max_w = w;
            }

            // Ajustamos restando 1 ya que nuestro vector empieza en indice 0 y el archivo empieza en 1 (REVISAR)
            TmpEdge e{from - 1, to - 1, w};
            tmp.push_back(e);
            // Sumamos uno al grado del nodo del que sale la arista que acabamos de leer.
            degree[e.from]++;
        }
    }

    return tmp;
}

/**
 * @brief Función que construye el grafo una vez parseado el archivo.
 * 
 * Esta función, toma la información recogida en el vector de estructuras temporal
 * y construye definitivamente una instancia de nuestro grafo.
 * 
 * @param g 
 * @param tmp 
 * @param degree 
 */
void build_csr_from_tmp(
    Graph& g,
    const std::vector<TmpEdge>& tmp,
    const std::vector<std::uint32_t>& degree
) {
    const std::uint32_t n = static_cast<std::uint32_t>(g.n_vertex);

    g.row_ptr[0] = 0;
    for (std::uint32_t i = 0; i < n; ++i) {
        // Construcción del vector de nodos. Cada "salto" de un nodo al siguiente
        // viene dado por el grado del vértice anterior. Ver `class Graph` para más detalles.
        g.row_ptr[i + 1] = g.row_ptr[i] + degree[i];
    }

    g.n_edges = static_cast<int>(g.row_ptr[n]);

    // Reservamos espacio para almacenar las aristas
    g.edges.resize(g.n_edges);

    // TODO: no entiendo esto?
    std::vector<std::uint32_t> next_pos(n);
    std::copy(g.row_ptr.begin(), g.row_ptr.begin() + n, next_pos.begin());

    // Recorremos todas las aristas y las añadimos a nuestro grafo.
    for (const TmpEdge& e : tmp) {
        std::uint32_t idx = next_pos[e.from]++;
        g.edges[idx].to     = e.to;
        g.edges[idx].weight = e.weight;
    }
}

} // namespace

/**
 * @brief Función principal que lee los archivos .gr y .co y construye el grafo.
 * 
 * @param gr_path 
 * @param co_path 
 * @return Graph 
 */
Graph Graph::build_from_files(const std::string& gr_path,
                         const std::string& co_path) {
    // En primer lugar obtenemos las dimensiones del grafo, que vienen dadas
    // en la cabecera del archivo .gr (número de nodos y aristas).
    GraphDimensions h = obtain_graph_data(gr_path);

    // Creamos el grafo con los valores leídos anteriormente
    Graph g(static_cast<int>(h.n), static_cast<int>(h.m));

    // Establecemos las coordenadas de cada nodo leyendo el archivo .co.
    load_coords(co_path, g);

    // Leemos las aristas y construimos el CSR
    std::uint32_t max_w = 0;
    std::vector<std::uint32_t> degree(h.n, 0);
    auto tmp_edges = read_edges_and_degrees(gr_path, degree, h.n, h.m, max_w);
    
    // Guardamos la información sobre la arista de mayor peso
    g.max_edge_weight = max_w;

    // Cargamos todos los valores que hemos leido en el vector de aristas
    // temporales en nuestro grafo `g`
    build_csr_from_tmp(g, tmp_edges, degree);
    // Hemos terminado de construir el grafo
    return g;
}
