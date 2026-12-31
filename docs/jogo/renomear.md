# Renomear o jogo

Levantamento, sem nada alterado ainda. "Resgate" é provisório: só executar
depois de escolher o nome definitivo.

## 1. O que o jogador vê
| Item | Onde |
|---|---|
| Título da janela | src/video/video_driver.cpp, src/video/sdl3_v.cpp, src/video/cocoa/cocoa_wnd.mm |
| Título do menu e textos | src/lang/ (43 linhas em english.txt, 44 em brazilian_portuguese.txt) |
| Letreiro do menu | src/main_gui.cpp, sprites `SPR_OTTD_*`: só há as letras O, P, E, N, T e D |
| Ícones | media/openttd.*, os/windows/openttd.ico, os/macosx/openttd.icns |
| Links de ajuda | src/help_gui.cpp, src/misc_gui.cpp |
| Mensagens de erro | src/openttd.cpp, src/bootstrap_gui.cpp, src/os/ |

O letreiro precisa de arte própria ou de texto comum no lugar.

## 2. Pastas e arquivos do jogador
- Hoje o jogo usa as mesmas pastas do OpenTTD (cmake/Options.cmake).
  Quem tem os dois instalados mistura configurações e saves.
- No Linux a pasta segue `BINARY_NAME` (CMakeLists.txt). No Windows e no
  macOS o nome está fixo em cmake/Options.cmake.
- `openttd.cfg` e `openttd.log`: src/fileio.cpp.

## 3. Serviços do OpenTTD
| Serviço | Onde | Proposta |
|---|---|---|
| Pesquisa automatizada | src/network/network_survey.h, network_gui.cpp | desligar |
| Relato de erros | src/os/windows/crashlog_win.cpp, src/os/macosx/crashlog_osx.cpp, help_gui.cpp | apontar para o nosso fork |
| Conteúdo online | src/network/core/config.cpp | decidir: é por ele que se baixam OpenSFX, OpenMSX e IAs |
| Coordenador e STUN | src/network/core/config.cpp | decidir junto com o multiplayer |
| Identificação HTTP | src/network/core/http_curl.cpp, http_winhttp.cpp | usar o nosso nome |

Prioridade: a pesquisa e o relato de erros, para não enviar dados nem
problemas do nosso jogo à equipe do OpenTTD.

## 4. Pacotes e instaladores
- cmake/InstallAndPackage.cmake, PackageNSIS.cmake, PackageBundle.cmake
- media/openttd.desktop, os/macosx/Info.plist.in
- os/windows/winstore/ e os/gog/: sem uso por enquanto

## Não mudar
- Avisos de licença e de direitos autorais nos arquivos, e COPYING.md.
- Créditos da equipe do OpenTTD: manter e acrescentar os nossos.
- Nomes internos (classes, `openttd.grf`, alvo `openttd` do CMake) e tags
  do savegame (`OTTX` etc.): o jogador não vê, e mudar criaria conflitos
  com o upstream.

## Ordem sugerida
1. Desligar a pesquisa e trocar o endereço do relato de erros.
2. Separar as pastas do jogador, antes de existirem saves do nosso jogo.
3. Nome, textos, letreiro e ícones, com o nome definitivo.
4. Instaladores, só perto da primeira distribuição.
