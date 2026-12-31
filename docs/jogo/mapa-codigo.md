# Mapa do código

Levantado no commit de623c4 (30/12/2026). Confirme no seu fork.

| Assunto | Arquivos |
|---|---|
| Empresa | src/company_base.h, src/company_cmd.cpp, src/company_gui.cpp |
| Finanças, falência, aquisição | src/economy.cpp |
| Veículos | src/vehicle_cmd.cpp, src/engine.cpp |
| Cidade | src/town.h, src/town_cmd.cpp, src/town_gui.cpp |
| Save/load | src/saveload/ (company_sl.cpp, town_sl.cpp, saveload.h) |
| API de scripts | src/script/api/ |
| Testes | src/tests/, regression/ |
| CI | .github/workflows/ |

## Regras que já existem (economy.cpp)
- `CompanyCheckBankrupt`: a empresa está em apuros quando
  dinheiro - empréstimo fica abaixo de -empréstimo máximo.
- Há aviso após 3 meses, oferta de venda após 6 e falência até o 9º.
- O preço da oferta (`bankrupt_value`) não desconta o empréstimo.
- `CmdBuyCompany`: já existe aquisição hostil, só de IA e single player.
- Em single player, a empresa do jogador NÃO é removida ao falir.
  O modo Recuperação precisa criar a própria condição de derrota.

## Cidade (town.h)
- Nota de cada empresa por cidade e direito exclusivo com prazo.
- Ações: propaganda, reforma de ruas, estátua, financiar prédios,
  direitos exclusivos e suborno.
- Não há prefeito, eleições nem Câmara.
