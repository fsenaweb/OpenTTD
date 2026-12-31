# Identidade do jogo

Decisão (30/12/2026): o jogo continua se chamando OpenTTD. Título,
letreiro, ícones e textos ficam como no original.

Mesmo com o nome igual, é um jogo modificado. Estes pontos continuam valendo.

## Feito na etapa 1 da Sprint 1
| Item | Onde | Motivo |
|---|---|---|
| Desligar a pesquisa automatizada | src/network/network_survey.h, network_gui.cpp | não enviar dados do nosso jogo à equipe do OpenTTD |
| Relato de erros apontar para o fork | src/os/windows/crashlog_win.cpp, src/os/macosx/crashlog_osx.cpp, src/help_gui.cpp | os erros das nossas mudanças são nossos |
| Separar a pasta de saves e configurações | cmake/Options.cmake | não misturar com o OpenTTD original instalado |

Pastas do jogador: `~/.config/openttd-recovery` e
`~/.local/share/openttd-recovery` no Linux; `Documentos\OpenTTD-Recovery` no
Windows.

## Se um dia for distribuído
- Deixar claro que é uma versão modificada e não oficial.
- Publicar o código-fonte (GPL v2).
- Reavaliar o nome, para ninguém confundir com o jogo oficial.

## Não mudar
- Avisos de licença e de direitos autorais, COPYING.md e créditos.
- Nomes internos e tags do savegame: mudar criaria conflitos com o upstream.
