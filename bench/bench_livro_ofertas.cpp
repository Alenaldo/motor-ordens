// Mede quantas ordens por segundo o livro processa.
// Uso: bench_livro_ofertas [quantidade_de_ordens]

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

#include "motor/livro_ofertas.hpp"

int main(int argc, char** argv) {
    const std::size_t total = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1'000'000;

    // Gera as ordens antes de medir, para o tempo ser só do livro.
    std::mt19937_64 rng(2026);
    std::uniform_int_distribution<motor::Preco> preco(9'900, 10'100);
    std::uniform_int_distribution<motor::Quantidade> qtd(1, 500);
    std::vector<motor::Ordem> ordens;
    ordens.reserve(total);
    for (std::size_t i = 0; i < total; ++i) {
        ordens.push_back({i + 1, (rng() & 1) ? motor::Lado::Compra : motor::Lado::Venda, preco(rng), qtd(rng)});
    }

    motor::LivroOfertas livro;
    std::size_t negocios = 0;
    std::size_t cancelamentos = 0;

    const auto inicio = std::chrono::steady_clock::now();
    for (const motor::Ordem& o : ordens) {
        negocios += livro.enviar(o).size();
        // 1 em cada 10 ordens cancela uma ordem anterior
        if (o.id % 10 == 0 && livro.cancelar(o.id - 5)) ++cancelamentos;
    }
    const auto fim = std::chrono::steady_clock::now();

    const double segundos = std::chrono::duration<double>(fim - inicio).count();
    std::cout << "ordens:         " << total << "\n"
              << "negócios:       " << negocios << "\n"
              << "cancelamentos:  " << cancelamentos << "\n"
              << "abertas no fim: " << livro.ordensAbertas() << "\n"
              << "tempo:          " << segundos * 1000 << " ms\n"
              << "vazão:          " << static_cast<long long>(total / segundos) << " ordens/s\n";
}
