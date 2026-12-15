// GraphIO.cpp - реализация ввода/вывода графа.
#include "GraphIO.h"

#include <fstream>
#include <istream>
#include <ostream>
#include <sstream>
#include <vector>
#include <algorithm>

namespace kruskal {

    namespace {

        // Токенизатор: снимает комментарии '#', пропускает пустые строки,
        // помнит номер строки каждого токена для диагностики.
        struct Token {
            std::string text;
            int line;
        };

        std::vector<Token> tokenize(std::istream& is) {
            std::vector<Token> tokens;
            std::string raw;
            int lineNo = 0;
            while (std::getline(is, raw)) {
                ++lineNo;
                const auto hash = raw.find('#');
                if (hash != std::string::npos) raw.erase(hash);
                std::istringstream ls(raw);
                std::string tok;
                while (ls >> tok) tokens.push_back(Token{ tok, lineNo });
            }
            return tokens;
        }

        [[noreturn]] void fail(const Token& t, const std::string& what) {
            throw GraphFormatError("line " + std::to_string(t.line) + ": " + what +
                " ('" + t.text + "')");
        }

        int parseInt(const Token& t) {
            try {
                std::size_t pos = 0;
                const int val = std::stoi(t.text, &pos);
                if (pos != t.text.size()) fail(t, "bad integer");
                return val;
            }
            catch (const std::exception&) {
                fail(t, "bad integer");
            }
        }

        double parseDouble(const Token& t) {
            try {
                std::size_t pos = 0;
                const double val = std::stod(t.text, &pos);
                if (pos != t.text.size()) fail(t, "bad weight");
                return val;
            }
            catch (const std::exception&) {
                fail(t, "bad weight");
            }
        }

    } // анонимный namespace

    Graph readFromStream(std::istream& is) {
        const std::vector<Token> tokens = tokenize(is);
        std::size_t i = 0;

        auto take = [&](const char* what) -> const Token& {
            if (i >= tokens.size())
                throw GraphFormatError(std::string("unexpected end of file, expected ") + what);
            return tokens[i++];
            };

        const int n = parseInt(take("n"));
        const int m = parseInt(take("m"));
        if (n < 0 || m < 0)
            throw GraphFormatError("negative n or m");

        std::vector<Edge> edges;
        edges.reserve(static_cast<std::size_t>(m));
        for (int k = 0; k < m; ++k) {
            const Token& tu = take("u");
            const int u = parseInt(tu);
            const int v = parseInt(take("v"));
            const double w = parseDouble(take("weight"));
            if (u == v)
                throw GraphFormatError("line " + std::to_string(tu.line) +
                    ": loop {" + std::to_string(u) + "," + std::to_string(v) + "}");
            if (u < 0 || u >= n || v < 0 || v >= n)
                throw GraphFormatError("line " + std::to_string(tu.line) +
                    ": endpoint out of range [0," + std::to_string(n) + ")");
            edges.push_back(Edge(u, v, w));
        }

        if (i != tokens.size())
            throw GraphFormatError("line " + std::to_string(tokens[i].line) +
                ": extra data after declared m=" + std::to_string(m) + " edges");

        return Graph(n, std::move(edges));   // конструктор проверит кратные рёбра
    }

    Graph readFromFile(const std::string& path) {
        std::ifstream f(path);
        if (!f)
            throw GraphFormatError("cannot open file: " + path);
        return readFromStream(f);
    }

    void writeToStream(const Graph& g, std::ostream& os) {
        os << g.vertexCount() << " " << g.edgeCount() << "\n";
        for (const auto& e : g.edges())
            os << e.u << " " << e.v << " " << e.weight << "\n";
    }

    void writeToFile(const Graph& g, const std::string& path) {
        std::ofstream f(path);
        if (!f)
            throw GraphFormatError("cannot open file for writing: " + path);
        writeToStream(g, f);
        if (!f)
            throw GraphFormatError("write failed: " + path);
    }

    void writeDot(const Graph& g, const std::string& path,
              const std::vector<Edge>* highlight) {
    std::ofstream f(path);
    if (!f) throw std::runtime_error("Cannot open: " + path);

    f << "graph G {\n";
    f << "  layout=sfdp;\n";             
    f << "  size=\"50,50!\";\n";         
    f << "  dpi=250;\n";
    f << "  overlap=false;\n";
    f << "  splines=true;\n";
    f << "  node [shape=circle, style=filled, fillcolor=lightblue, "
         "width=1.2, fontsize=18, fixedsize=true];\n";
    f << "  edge [fontsize=14, penwidth=1.2];\n";

    for (const auto& e : g.edges()) {
        bool isMST = highlight && std::find_if(highlight->begin(),
                                               highlight->end(),
                                               [&e](const Edge& h) { return h == e; })
                                   != highlight->end();
        f << "  " << e.u << " -- " << e.v
          << " [label=\"" << e.weight << "\""
          << (isMST ? ", color=red, penwidth=4.0, fontcolor=red, fontsize=16" : "")
          << "];\n";
    }
    f << "}\n";
}

} // namespace kruskal