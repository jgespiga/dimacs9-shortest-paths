#include "../include/engine.hpp"
#include "../include/open.hpp"
#include "../include/closed.hpp"
#include <iostream>
#include <future>

// Documentación en engine.hpp
std::vector<std::vector<std::uint32_t>> dist_from_landmark;

// Documentación en engine.hpp
EngineResult find_shortest_path(const Graph& g, std::uint32_t origin, std::uint32_t target) {
    const std::uint32_t total_nodes = static_cast<std::uint32_t>(g.n_vertex);

    // Creamos la lista de distancias, inicializada a INF para todos los nodos, excepto para el origen.
    std::vector<std::uint32_t> dist(total_nodes, INF);
    dist[origin] = 0;

    // Lista de padres para recordar el camino. inicializada a INF para todos los nodos.
    std::vector<std::uint32_t> parent(total_nodes, INF);

    // Creamos las listas cerradas y abierta.
    Closed closed(total_nodes); 
    Open open; 

    // Empezamos a recorrer desde el origen.
    open.push(origin, 0);

    EngineResult res{};

    // Tenemos que recorrer todos los nodos que estén en abierta
    while (!open.is_empty()) {
        // Sacamos el nodo más cercano.
        const std::uint32_t current_node = open.pop();

        // Si ya hemos procesado este nodo antes, lo ignoramos.
        if (!closed.try_close(current_node)) continue;

        // Si llegamos al destino, paramos
        if (current_node == target) break;

        // Contabilizamos las expanisones
        ++res.expansions;

        // Miramos todos los arcos que salen del nodo actual.
        const std::uint32_t neighbor_start = g.row_ptr[current_node];
        const std::uint32_t neighbor_end = g.row_ptr[current_node + 1];

        for (std::uint32_t i = neighbor_start; i < neighbor_end; ++i) {
            const auto& edge = g.edges[i];
            const std::uint32_t neighbor = edge.to;
            const std::uint32_t weight = edge.weight;

            // Si ya hemos visitado el vecino antes, lo ignoramos.
            if (closed.contains(neighbor)) continue;

            // Si la distancia para llegar al nodo actual + lo que cuesta el camino hasta el vevino
            // es menor que la distancia que conocíamos para el vecino originalmente...
            if (dist[current_node] != INF && dist[current_node] + weight < dist[neighbor]) {

                // Actualizamos con la nueva mejor distancia.
                dist[neighbor] = dist[current_node] + weight;

                // El camino más corto para llegar al vecino es desde el nodo actual.
                parent[neighbor] = current_node;

                // Añadimos al vecino en abierta para explorarlo más tarde.
                open.push(neighbor, dist[neighbor]);
            }
        }
    }

    res.cost = dist[target];

    // Si encontramos un camino, guardamos la lista de padres para poder reconstruirlo.
    if (res.cost != INF) {
        res.parent = std::move(parent);
    }

    return res;
}

// Documentación en engine.hpp
void runDijkstra(const Graph& g, std::uint32_t start_node, std::vector<std::uint32_t>& distances) {
    // Inicializamos los valores para iniciar la búsqueda
    // Ponemos todas las distancias a INF (desconocidas)
    distances.assign(g.n_vertex, INF);
    // Distancia del origen = 0
    distances[start_node] = 0;

    // Creamos la lista abierta (Dial's Bucketing) y la lista cerrada
    Open open; 
    Closed closed(g.n_vertex);

    // Insertamos el nodo inicial en la lista abierta
    open.push(start_node, 0);

    while (!open.is_empty()) {
        std::uint32_t u = open.pop();
        // Si `try_close` devuelve false, significa que el nodo ya estaba cerrado.
        // Si esto es así, no tenemos que procesarlo.
        if (!closed.try_close(u)) continue;

        // Cacheamos la distancia actual para evitar accesos repetidos dentro del bucle
        const std::uint32_t du = distances[u];

        // Iteramos sobre los vecinos de `u` usando la estructura del grafo CSR
        for (std::uint32_t i = g.row_ptr[u]; i < g.row_ptr[u + 1]; ++i) {
            const auto& e = g.edges[i];
            const std::uint32_t v = e.to;

            // Si el vecino `v` ya tiene su camino óptimo cerrado, no hay que re-evaluarlo.
            if (closed.contains(v)) continue;

            // Evitamos posible Overflow de enteros
            if (e.weight > (INF - du)) continue;

            // Calculamos la nueva distancia candidata
            const std::uint32_t cand = du + e.weight;

            if (cand < distances[v]) {
                // Actualizamos la mejor distancia conocida hasta el momento
                distances[v] = cand;
                // Insertamos `v` en la cola con su nueva distancia.
                open.push(v, cand);
            }
        }
    }
}

// Documentación en engine.hpp
void precomputeLandmarks(const Graph& g, const std::vector<std::uint32_t>& landmark_ids) {
    // Preparación: 
    // Redimensionamos la matriz global `dist_from_landmark` para que pueda
    // almacenar cada hito en un hueco. Esto se realiza antes de crear los hilos
    // para evitar condiciones de carrera
    dist_from_landmark.resize(landmark_ids.size());

    // Vector para guardar los "futuros". Un std::future es un objeto que nos permite
    // esperar a que una tarea asíncrona termine y obtener su resultado.
    // Es una tarea asíncrona ya que no sabemos exactamente cuando terminará.
    std::vector<std::future<void>> workers;
    
    // Lanzamos las tareas en paralelo
    for (size_t i = 0; i < landmark_ids.size(); ++i) {
        // std::async lanza una función para que se ejecute en segundo plano.
        // Con std::launch::async forzamos la creación de un nuevo hilo
        workers.push_back(std::async(std::launch::async, [&g, &landmark_ids, i]() {
            // Variable local de cada hilo con su propio vector de distancias
            std::vector<std::uint32_t> dists;
            // Ejecutamos Dijkstra completo desde el hito `landmark_ids[i]`
            runDijkstra(g, landmark_ids[i], dists);
            
            // Guardamos el resultado en la matriz global.
            // Usamos `move` para evitar copiar los datos, lo cual es más eficiente y rápido.
            dist_from_landmark[i] = std::move(dists);
        }));
    }

    // Esperamos a que todos los hilos terminen
    for (auto& w : workers) w.get(); 
}

// Documentación en engine.hpp
std::vector<std::uint32_t> selectFarthestLandmarks(const Graph& g, size_t num_landmarks) {
    std::vector<std::uint32_t> selected;

    // Comenzamos la búsqueda desde el nodo 0 de forma arbitraria.
    std::uint32_t current = 0; 

    for (size_t i = 0; i < num_landmarks; ++i) {
        std::vector<std::uint32_t> dists;
        // Ejecutamos Dijkstra completo desde el último punto seleccionado.
        // Esto rellena el vector dists con la distancia real a todos los nodos del grafo.
        // Se trata de una operación costosa, pero solo se hace en el preprocesamiento.
        runDijkstra(g, current, dists);


        std::uint32_t farthest = current;
        std::uint32_t max_d = 0;

        // Recorremos todos los nodos para encontrar cuál es el que está a mayor distancia del nodo `current`
        for (std::uint32_t j = 0; j < static_cast<std::uint32_t>(g.n_vertex); ++j) {
            // Ignoramos nodos inalcanzables y buscamos y maximizar la distancia
            if (dists[j] != INF && dists[j] > max_d) {
                max_d = dists[j];
                farthest = j;
            }
        }

        // Añadimos el nodo más lejano encontrado a la lista de hitos
        selected.push_back(farthest);

        // Actualizamos `current`. En la siguiente iteración buscaremos el nodo
        // más lejano con respecto a este nuevo hito.
        current = farthest;
    }

    return selected;
}

// Documentación en engine.hpp
EngineResult astar(const Graph& g, std::uint32_t origin, std::uint32_t target) {
    // Configuración inicial
    const std::uint32_t n = g.n_vertex;

    // Inicializamos el coste a INF (desconocido) salvo en el origen que es 0.
    std::vector<std::uint32_t> g_score(n, INF);
    g_score[origin] = 0;

    // Vector para reconstruir el camino
    std::vector<std::uint32_t> parent(n, INF);
    
    // Creamos la lista abierta y cerrada
    Closed closed(n);
    Open open_list;

    // Contador usado para las estadísticas
    std::uint64_t expansions = 0;
    
    // Comenzamos el algoritmo calculando f(origin) = 0 + h(origin) y
    // lo metemos en la cola.
    open_list.push(origin, 0 + heuristic(origin, target));

    while (!open_list.is_empty()) {
        // Extraemos el nodo más prometedor (con menor f(n))
        std::uint32_t u = open_list.pop();


        // Si extraemos el nodo objetivo ya hemos encontrado la solución óptima (si usamos h(n) admisible)
        // Podemos devolver el resultado
        if (u == target) return {g_score[u], expansions, std::move(parent)};

        // Intentamos cerrar el nodo. Si devuelve `false` significa que el nodo `u` ya había sido
        // procesado por otro camino igual de bueno así que simplemente saltamos.
        if (!closed.try_close(u)) continue;

        // Contabilizamos la expansión para las estadísticas
        expansions++;

        // Iteramos sobre todos los vecinos de `u` usando la estructura CSR del grafo
        for (std::uint32_t i = g.row_ptr[u]; i < g.row_ptr[u + 1]; ++i) {
            const auto& edge = g.edges[i];
            std::uint32_t v = edge.to;

            // Si el vecino ya está cerrado, ya hemos encontrado su camino óptimo
            if (closed.contains(v)) continue;

            // Calculo del coste real candidato
            std::uint32_t new_g = g_score[u] + edge.weight;
            
            // Si encontramos una forma de llegar a `v` más barata que la anterior
            if (new_g < g_score[v]) {
                // Actualizamos datos del camino
                g_score[v] = new_g;
                parent[v] = u;

                // Calculamos f(n) = g(n) + h(n)
                std::uint32_t h = heuristic(v, target);
                
                // Prevenimos posible overflow de enteros al sumar h (si h fuese demasiado grande)
                std::uint32_t f = (h > (INF - new_g)) ? INF : (new_g + h);

                // Insertamos en la cola
                open_list.push(v, f);
            }
        }
    }
    // En este caso, el destino es inalcanzable => devolvemos coste = INF.
    return {INF, expansions, std::move(parent)};
}

