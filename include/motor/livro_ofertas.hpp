#pragma once

#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "motor/ordem.hpp"

namespace motor {

class OrdemInvalida : public std::invalid_argument {
public:
    using std::invalid_argument::invalid_argument;
};

// Livro de ofertas com casamento por prioridade de preço e tempo.
//
// - Uma compra casa com a venda de menor preço; uma venda, com a compra de maior preço.
// - No mesmo preço, a ordem mais antiga é atendida primeiro (fila FIFO).
// - O negócio sai pelo preço da ordem que já estava no livro.
// - O que sobra de uma ordem limitada entra no livro; a sobra de uma ordem a mercado é cancelada.
//
// Cada nível de preço é uma std::list, então cancelar uma ordem é O(1) depois de achá-la
// no índice por id, sem mover as outras ordens da fila.
class LivroOfertas {
public:
    // Envia uma ordem (limitada ou a mercado) e devolve os negócios fechados, na ordem em que aconteceram.
    std::vector<Negocio> enviar(const Ordem& ordem);

    // Cancela uma ordem que ainda está no livro. Devolve false se ela não existe mais.
    bool cancelar(IdOrdem id);

    std::optional<Preco> melhorCompra() const;
    std::optional<Preco> melhorVenda() const;

    // Quantidade total aberta em um nível de preço.
    Quantidade quantidadeNoPreco(Lado lado, Preco preco) const;

    std::size_t ordensAbertas() const { return indice_.size(); }

private:
    using Fila = std::list<Ordem>;
    using LadoCompra = std::map<Preco, Fila, std::greater<>>;  // maior preço primeiro
    using LadoVenda = std::map<Preco, Fila, std::less<>>;      // menor preço primeiro

    struct Posicao {
        Lado lado;
        Preco preco;
        Fila::iterator iterador;
    };

    template <typename LadoContrario>
    void casar(Ordem& entrada, LadoContrario& contrario, std::vector<Negocio>& negocios);

    template <typename MesmoLado>
    void guardar(const Ordem& ordem, MesmoLado& lado);

    LadoCompra compras_;
    LadoVenda vendas_;
    std::unordered_map<IdOrdem, Posicao> indice_;
};

}  // namespace motor
