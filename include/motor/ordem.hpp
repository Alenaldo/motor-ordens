#pragma once

#include <cstdint>

namespace motor {

// Preço em centavos. Inteiro evita erro de arredondamento de ponto flutuante.
using Preco = std::int64_t;
using Quantidade = std::int64_t;
using IdOrdem = std::uint64_t;

enum class Lado { Compra, Venda };

// Limitada: só negocia no preço informado ou melhor; a sobra fica no livro.
// Mercado: negocia pelo melhor preço disponível; o que não for executado é cancelado.
enum class Tipo { Limitada, Mercado };

struct Ordem {
    IdOrdem id{};
    Lado lado{};
    Preco preco{};
    Quantidade quantidade{};
    Tipo tipo{Tipo::Limitada};
};

// Um negócio fechado entre uma ordem de compra e uma de venda.
struct Negocio {
    IdOrdem idCompra{};
    IdOrdem idVenda{};
    Preco preco{};
    Quantidade quantidade{};

    friend bool operator==(const Negocio&, const Negocio&) = default;
};

}  // namespace motor
