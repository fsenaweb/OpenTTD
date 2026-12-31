# Mapa do código

Conferido no fork, com base no commit de623c4 do upstream (30/12/2026).

| Assunto | Arquivos |
|---|---|
| Empresa | src/company_base.h, src/company_cmd.cpp, src/company_gui.cpp |
| Finanças, falência, aquisição | src/economy.cpp |
| Oferta de empresa falida | src/company_cmd.cpp |
| Veículos | src/vehicle.cpp, src/vehicle_base.h, src/vehicle_cmd.cpp, src/engine.cpp |
| Configurações | src/table/settings/*.ini, src/settings_type.h |
| Cidade | src/town.h, src/town_cmd.cpp, src/town_gui.cpp |
| Save/load | src/saveload/ (company_sl.cpp, town_sl.cpp, saveload.h) |
| API de scripts | src/script/api/ |
| Testes | src/tests/, regression/ |
| CI | .github/workflows/ |

## Regras que já existem (economy.cpp)
- `CompanyCheckBankrupt`: a empresa está em apuros quando
  dinheiro - empréstimo fica abaixo de -empréstimo máximo.
- Há aviso após 3 meses, oferta de venda após 6 e falência até o 9º.
- `HandleBankruptcyTakeover` (company_cmd.cpp): a oferta vai a uma empresa
  por vez, por cerca de 6 dias, começando pela de melhor desempenho.
  O jogador pode nem chegar a ver a oferta.
- `CmdBuyCompany`: já existe aquisição hostil, só de IA e single player.
  Vale para qualquer empresa de IA, em crise ou não.
- `DoAcquireCompany`: transfere os bens, mas não o dinheiro nem o empréstimo.
- Em single player, a empresa do jogador NÃO é removida ao falir.
  O modo Recuperação precisa criar a própria condição de derrota.

### O que acontece com a dívida na compra
| Compra | Preço | Dívida |
|---|---|---|
| Falência | bens + saldo (mínimo 1) | o empréstimo some, sem desconto no preço |
| Hostil | bens + empréstimo + saldo negativo + 2x o lucro de cada um dos 4 últimos trimestres | paga dentro do preço |

## Idade e confiabilidade dos veículos (vehicle.cpp)
- `VehicleServiceInDepot`: a oficina já devolve a confiabilidade ao máximo
  atual do modelo. Não mexe na idade.
- `AgeVehicle`: ao vencer a idade máxima, e a cada ano nos 4 seguintes,
  dobra a velocidade da perda de confiabilidade (`reliability_spd_dec`).
- `DecreaseVehicleValue`: reduz o valor do veículo aos poucos.
- Uma reforma precisa tratar `age` e `reliability_spd_dec`; só recuperar
  `reliability` seria uma revisão paga.

## Manutenção
- `economy.infrastructure_maintenance` já cobra por trilhos, ruas, sinais
  e outros itens. Vem desligada. Serve de base para a Sprint 6.

## Savegame (saveload.h)
- As versões são um enum sequencial (`SaveLoadVersion`). A última do
  upstream nesta base é 369 (`EngineRenewsOwnership`).
- Risco: uma versão nossa pode receber o mesmo número de uma futura do
  upstream. Decidir a estratégia antes do primeiro dado novo salvo.

## Cidade (town.h)
- Nota de cada empresa por cidade e direito exclusivo com prazo.
- Ações: propaganda, reforma de ruas, estátua, financiar prédios,
  direitos exclusivos e suborno.
- Não há prefeito, eleições nem Câmara.
