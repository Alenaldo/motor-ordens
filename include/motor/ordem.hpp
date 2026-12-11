#pragma once

#include <cstdint>

namespace motor {

// Preço em centavos. Inteiro evita erro de arredondamento de ponto flutuante.
using Preco = std::int64_t;
using Quantidade = std::int64_t;
using IdOrdem = std::uint64_t;

enum class Lado { Compra, Venda };

struct Ordem {
    IdOrdem id{};
    Lado lado{};
    Preco preco{};
    Quantidade quantidade{};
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
