# Plano da Sprint 1

Status: aprovado em 30/12/2026.

## Decisões já tomadas
- Modo Recuperação primeiro (1A); compra de empresas depois (1B).
- A reforma recupera parte da idade do veículo, custa uma fração do preço
  de um novo e tem limite de vezes.
- Quem compra uma empresa assume 100% da dívida, com desconto só no fácil.

## Como fica a partida
1. Ao criar o jogo, escolhe-se "Modo Recuperação": desligado, fácil,
   médio ou difícil. Só vale para um jogador.
2. A empresa começa com dívida, linhas de ônibus urbanas, frota velha,
   parte dela parada, e nota ruim nas cidades onde atua.
3. Há um prazo. Uma janela mostra dívida, prazo e trimestres com lucro.
4. **Vitória:** dívida no alvo, saldo positivo e trimestres seguidos de
   lucro. O jogo continua normalmente.
5. **Derrota:** o prazo acaba antes disso. O jogo pausa e a janela de
   derrota oferece carregar um save ou voltar ao menu.

## Valores iniciais (a ajustar jogando)
| | Fácil | Médio | Difícil |
|---|---|---|---|
| Dívida inicial | 200.000 | 300.000 | 400.000 |
| Dinheiro em caixa | 60.000 | 40.000 | 25.000 |
| Prazo | 6 anos | 5 anos | 4 anos |
| Dívida no fim | até 50% | até 40% | até 25% |
| Trimestres seguidos de lucro | 3 | 4 | 4 |
| Ônibus | 12 | 12 | 12 |
| Ônibus parados | 1/3 | 1/2 | 2/3 |

Valores na moeda interna do jogo, corrigidos pela inflação como o
empréstimo inicial. Todos em uma única tabela no código.

## Vender a frota não resolve
A venda de veículos não entra no lucro trimestral do jogo: só contam
receitas de transporte e custos de operação. Vender tudo abate a dívida,
mas sem receita não há trimestres de lucro.

## Etapas da 1A
Cada etapa é um ou mais commits e termina com o jogo compilando e testado.

1. **Preparação.** Desligar a pesquisa automatizada, apontar o relato de
   erros para o fork e separar a pasta de saves (ver identidade.md).
2. **Regras.** Arquivos novos `src/recovery.h` e `src/recovery.cpp`: tabela
   de valores e a função que decide "em andamento, venceu ou perdeu".
   A função recebe números e devolve o resultado, sem depender do mapa.
   É o que permite testá-la, em `src/tests/recovery.cpp`.
3. **Estado e save.** Opção de dificuldade em `difficulty_settings.ini` e
   dados da recuperação em `CompanyProperties`, com save/load.
4. **Ligação com o jogo.** Avaliação mensal junto de
   `CompaniesGenStatistics`, janela de acompanhamento, notícias e derrota.
5. **Empresa quebrada.** Montagem inicial em `MakeNewGameDone`, logo após
   `DoStartupNewCompany`, usando os comandos de construção que já existem.
6. **Reforma.** Comando novo `CmdRefurbishVehicle`, botão na janela do
   veículo e limite de reformas salvo no veículo.
7. **Equilíbrio.** Partidas de teste nas três dificuldades.

A etapa 5 é a mais arriscada. Dá para jogar a 4 sem ela, começando só com a
dívida.

## Decisões técnicas
**Empresa inicial só com ônibus urbanos.** O jogo não tem rotina pronta para
construir estradas entre cidades. Dentro da cidade as ruas já existem: basta
pôr paradas, garagem e veículos. Linhas entre cidades ficam para depois. Se o
mapa não tiver cidade adequada ou ônibus disponível no ano inicial, a empresa
começa só com a dívida e o jogo avisa.

**Dívida e falência normal.** O empréstimo máximo da empresa (`max_loan`, que
já é salvo) passa a ser a dívida inicial, para a regra original não disparar
o aviso de falência no começo. Ao vencer, volta ao padrão.

**Renovação automática.** Vem ligada no OpenTTD e trocaria a frota velha
sozinha, gastando o caixa. No modo Recuperação ela começa desligada; o
jogador pode ligá-la.

**Dinheiro infinito.** Incompatível: com ele ligado, o modo não é ativado.

**Reforma.** Tira metade da vida útil da idade, custa 40% de um veículo novo
e vale até 2 vezes. Recalcula o desgaste (`reliability_spd_dec`), que dobra
a cada ano vencido. Não aumenta o valor de revenda, para não virar lucro.
Exige veículo parado na garagem.

**Versão do save.** O formato atual identifica cada campo pelo nome e ignora
os desconhecidos. Proposta: campos novos com nome próprio (`recovery_*`), sem
criar número de versão. Assim nunca colidimos com as versões do upstream, e
saves antigos abrem com o modo desligado. A regra do CLAUDE.md foi ajustada.

## Testes
- Unitários: vitória, derrota, limite exato do prazo, trimestre negativo que
  zera a contagem, venda da frota sem receita e cálculo da reforma.
- Save: salvar e carregar no meio da recuperação mantém prazo e contagem;
  um save do OpenTTD atual abre com o modo desligado.
- Partida automática sem janela nas três dificuldades, com várias sementes
  de mapa, para verificar a montagem da empresa.
- CI no Windows e no Linux a cada envio.

## 1B: compra de empresas em crise (plano próprio depois da 1A)
- Lista de empresas em crise, porque a oferta atual pode nem aparecer.
- Dívida transferida ao comprador, em vez de sumir como hoje.
- Exige IAs instaladas, já que são elas que quebram.

## Fora desta sprint
Linhas entre cidades na empresa inicial, trens, multiplayer, participação
societária e impostos.

## Aprovado
1. Empresa inicial só com ônibus urbanos.
2. Derrota definitiva, sem opção de continuar jogando.
3. Campos do save por nome, sem número de versão.
4. Valores da tabela como ponto de partida.
