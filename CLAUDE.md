# CLAUDE.md

Fork do OpenTTD (C++20, GPL v2) que amplia a simulação empresarial, com
foco em recuperar empresas de transporte quebradas. O nome continua OpenTTD.

## Leia antes de agir
- docs/jogo/visao.md: o que o jogo é
- docs/jogo/sprints.md: ordem das entregas
- docs/jogo/mapa-codigo.md: onde mexer
- COMPILING.md e CODINGSTYLE.md: regras do projeto original

## Como trabalhar comigo
- Sou programador PHP/JavaScript. Explique as decisões de C++.
- Responda em português. Código e comentários em inglês, como o original.
- Antes de codar: apresente o plano e aguarde aprovação.
- Procure o que já existe antes de criar.
- Discorde do que for inviável ou mal desenhado.
- Mudanças pequenas, um assunto por commit.
- NUNCA trabalhe direto na `master`: crie um branch e abra PR dentro do fork
  (`fsenaweb/OpenTTD`), nunca para o upstream.
- NUNCA coloque assinatura do Claude Code em commits ou PRs: nada de
  `Co-Authored-By: Claude`, "Generated with Claude Code" ou similar.

## Regras técnicas
- Windows e Linux precisam compilar. Nada específico de um só sistema.
- Siga o CODINGSTYLE.md.
- Toda ação que altera o estado do jogo passa pelo sistema de comandos.
- Todo dado novo entra no save/load, em campo com nome próprio e sem criar
  número de versão (evita colisão com o upstream). Saves antigos têm de abrir.
- Regra nova vem com teste.
- Texto visível vai para src/lang (english.txt e brazilian_portuguese.txt).
- Gráficos e sons: só OpenGFX, OpenSFX, OpenMSX ou material próprio.

## Upstream
- Este é um fork independente. NUNCA abra PR ou issue em OpenTTD/OpenTTD:
  o AGENTS.md deles recusa contribuições geradas por IA.
- Mantenha as mudanças isoladas para facilitar trazer atualizações.
