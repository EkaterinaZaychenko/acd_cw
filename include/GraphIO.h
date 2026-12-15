// GraphIO.h - ввод/вывод графа. Единый парсер для файла и клавиатуры.
#ifndef KRUSKAL_GRAPHIO_H
#define KRUSKAL_GRAPHIO_H

#include "Graph.h"

#include <iosfwd>
#include <stdexcept>
#include <string>

namespace kruskal {

    // Ошибка формата с номером строки.
    class GraphFormatError : public std::runtime_error {
    public:
        explicit GraphFormatError(const std::string& msg)
            : std::runtime_error(msg) {}
    };

    // Чтение из любого потока по одной логике.
    // Бросает GraphFormatError при нарушении формата,
    // invalid_argument/out_of_range - при нарушении инвариантов графа.
    Graph readFromStream(std::istream& is);

    // Экспорт графа в DOT-формат (для Graphviz)
    void writeDot(const Graph& g, const std::string& path,
                  const std::vector<Edge>* highlight = nullptr);

    Graph readFromFile(const std::string& path);   // открывает файл и вызывает readFromStream
    void  writeToFile(const Graph& g, const std::string& path);
    void  writeToStream(const Graph& g, std::ostream& os);

} // namespace kruskal

#endif // KRUSKAL_GRAPHIO_H