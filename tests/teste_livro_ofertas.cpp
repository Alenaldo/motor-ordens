#include <random>
#include <vector>

#include "motor/livro_ofertas.hpp"
#include "teste.hpp"

using motor::Lado;
using motor::LivroOfertas;
using motor::Negocio;
using motor::Ordem;
using motor::OrdemInvalida;

namespace {
Ordem compra(motor::IdOrdem id, motor::Preco preco, motor::Quantidade qtd) { return {id, Lado::Compra, preco, qtd}; }
Ordem venda(motor::IdOrdem id, motor::Preco preco, motor::Quantidade qtd) { return {id, Lado::Venda, preco, qtd}; }
}  // namespace

TESTE("ordens que não cruzam ficam no livro") {
    LivroOfertas livro;
    VERIFICA(livro.enviar(compra(1, 1000, 10)).empty());
    VERIFICA(livro.enviar(venda(2, 1010, 5)).empty());

    VERIFICA_IGUAL(livro.melhorCompra().value(), 1000);
    VERIFICA_IGUAL(livro.melhorVenda().value(), 1010);
    VERIFICA_IGUAL(livro.ordensAbertas(), 2u);
}

TESTE("negócio sai pelo preço da ordem que já estava no livro") {
    LivroOfertas livro;
    livro.enviar(venda(1, 1000, 10));

    auto negocios = livro.enviar(compra(2, 1050, 10));

    VERIFICA_IGUAL(negocios.size(), 1u);
    VERIFICA_IGUAL(negocios[0], (Negocio{2, 1, 1000, 10}));
    VERIFICA_IGUAL(livro.ordensAbertas(), 0u);
}

TESTE("melhor preço é atendido primeiro") {
    LivroOfertas livro;
    livro.enviar(venda(1, 1020, 5));
    livro.enviar(venda(2, 1000, 5));
    livro.enviar(venda(3, 1010, 5));

    auto negocios = livro.enviar(compra(4, 1020, 12));

    VERIFICA_IGUAL(negocios, (std::vector<Negocio>{{4, 2, 1000, 5}, {4, 3, 1010, 5}, {4, 1, 1020, 2}}));
    VERIFICA_IGUAL(livro.quantidadeNoPreco(Lado::Venda, 1020), 3);
}

TESTE("no mesmo preço, a ordem mais antiga é atendida primeiro") {
    LivroOfertas livro;
    livro.enviar(compra(1, 1000, 5));
    livro.enviar(compra(2, 1000, 5));

    auto negocios = livro.enviar(venda(3, 1000, 7));

    VERIFICA_IGUAL(negocios, (std::vector<Negocio>{{1, 3, 1000, 5}, {2, 3, 1000, 2}}));
    VERIFICA_IGUAL(livro.quantidadeNoPreco(Lado::Compra, 1000), 3);
}

TESTE("sobra de ordem agressora entra no livro") {
    LivroOfertas livro;
    livro.enviar(venda(1, 1000, 4));

    livro.enviar(compra(2, 1000, 10));

    VERIFICA(!livro.melhorVenda().has_value());
    VERIFICA_IGUAL(livro.melhorCompra().value(), 1000);
    VERIFICA_IGUAL(livro.quantidadeNoPreco(Lado::Compra, 1000), 6);
}

TESTE("cancelar remove a ordem e limpa o nível vazio") {
    LivroOfertas livro;
    livro.enviar(compra(1, 1000, 5));
    livro.enviar(compra(2, 990, 5));

    VERIFICA(livro.cancelar(1));
    VERIFICA(!livro.cancelar(1));
    VERIFICA_IGUAL(livro.melhorCompra().value(), 990);

    // a ordem cancelada não pode mais ser executada
    auto negocios = livro.enviar(venda(3, 990, 10));
    VERIFICA_IGUAL(negocios, (std::vector<Negocio>{{2, 3, 990, 5}}));
}

TESTE("cancelar no meio da fila mantém a ordem das outras") {
    LivroOfertas livro;
    livro.enviar(venda(1, 1000, 1));
    livro.enviar(venda(2, 1000, 1));
    livro.enviar(venda(3, 1000, 1));
    livro.cancelar(2);

    auto negocios = livro.enviar(compra(4, 1000, 2));

    VERIFICA_IGUAL(negocios, (std::vector<Negocio>{{4, 1, 1000, 1}, {4, 3, 1000, 1}}));
}

TESTE("ordem executada por completo não pode ser cancelada") {
    LivroOfertas livro;
    livro.enviar(venda(1, 1000, 5));
    livro.enviar(compra(2, 1000, 5));

    VERIFICA(!livro.cancelar(1));
}

TESTE("recusa ordem inválida") {
    LivroOfertas livro;
    VERIFICA_LANCA(livro.enviar(compra(1, 1000, 0)), OrdemInvalida);
    VERIFICA_LANCA(livro.enviar(compra(1, 0, 10)), OrdemInvalida);
    livro.enviar(compra(1, 1000, 10));
    VERIFICA_LANCA(livro.enviar(venda(1, 2000, 10)), OrdemInvalida);
}

TESTE("ordem a mercado varre os melhores preços") {
    LivroOfertas livro;
    livro.enviar(venda(1, 1000, 5));
    livro.enviar(venda(2, 1020, 5));
    livro.enviar(venda(3, 1050, 5));

    auto negocios = livro.enviar({4, Lado::Compra, 0, 8, motor::Tipo::Mercado});

    VERIFICA_IGUAL(negocios.size(), 2u);
    VERIFICA_IGUAL(negocios[0], (Negocio{4, 1, 1000, 5}));
    VERIFICA_IGUAL(negocios[1], (Negocio{4, 2, 1020, 3}));
    VERIFICA_IGUAL(livro.quantidadeNoPreco(Lado::Venda, 1020), 2);
}

TESTE("sobra de ordem a mercado é cancelada, não entra no livro") {
    LivroOfertas livro;
    livro.enviar(compra(1, 990, 4));

    auto negocios = livro.enviar({2, Lado::Venda, 0, 10, motor::Tipo::Mercado});

    VERIFICA_IGUAL(negocios.size(), 1u);
    VERIFICA_IGUAL(negocios[0].quantidade, 4);
    VERIFICA_IGUAL(livro.ordensAbertas(), 0u);
    VERIFICA(!livro.melhorVenda().has_value());
}

TESTE("ordem a mercado com livro vazio não gera negócio") {
    LivroOfertas livro;
    VERIFICA(livro.enviar({1, Lado::Compra, 0, 10, motor::Tipo::Mercado}).empty());
    VERIFICA_IGUAL(livro.ordensAbertas(), 0u);
}

TESTE("quantidade é conservada em 100 mil ordens aleatórias") {
    LivroOfertas livro;
    std::mt19937_64 rng(42);
    std::uniform_int_distribution<motor::Preco> preco(990, 1010);
    std::uniform_int_distribution<motor::Quantidade> qtd(1, 100);

    motor::Quantidade enviada = 0;
    motor::Quantidade negociada = 0;
    for (motor::IdOrdem id = 1; id <= 100'000; ++id) {
        Ordem o{id, (rng() & 1) ? Lado::Compra : Lado::Venda, preco(rng), qtd(rng)};
        enviada += o.quantidade;
        for (const Negocio& n : livro.enviar(o)) negociada += n.quantidade;

        // o livro nunca pode ficar cruzado
        if (livro.melhorCompra() && livro.melhorVenda()) {
            VERIFICA(*livro.melhorCompra() < *livro.melhorVenda());
        }
    }

    motor::Quantidade aberta = 0;
    for (motor::Preco p = 990; p <= 1010; ++p) {
        aberta += livro.quantidadeNoPreco(Lado::Compra, p) + livro.quantidadeNoPreco(Lado::Venda, p);
    }
    // cada negócio consome a mesma quantidade dos dois lados
    VERIFICA_IGUAL(enviada, aberta + 2 * negociada);
}

int main() { return teste::rodarTodos(); }
