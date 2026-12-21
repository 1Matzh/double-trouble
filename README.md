# Double Trouble

Mod experimental para o modo história de GTA VI 1.0.2.1 no Windows, com [Vodka](https://github.com/skuza-oss/vodka), [VISE 0.6.2](https://github.com/letilav0/VISE/releases/tag/v0.6.2) e [ViceRPF 0.3.4](https://github.com/0x000NULL/vicerpf).

O script **0.6.0-dev** usa o catálogo 0.5.9. O item do mod fica na mão dominante e a ES9 parceira acompanha a mão livre.

| Opção | Parceira compatível | Slots |
| --- | --- | --- |
| Dual Wield - Curtas | Girardi ES9 | 2 e 3 |
| Dual Wield - Longas | Girardi Super400 | 9 e 10 |

O teste principal é com a ES9. Já foi possível ver as duas pistolas juntas. O complemento experimental espelha a pose da direita para a esquerda em 19 pares do braço e da mão e até 24 pares auxiliares do ombro e das costas durante o Dual Wield de curtas com a ES9. O script suspende o espelhamento ao detectar a mão ocupada ou a troca de lado. A segunda arma não dispara de forma independente. Há falhas conhecidas de visibilidade, seleção e ícone. Consulte o [registro dos testes](docs/TESTES.md) antes de jogar.

**Faça backup dos saves antes de instalar.** A inclusão é manual. Depois de escolher **Adicionar opções ao armeiro** no menu **F3**, o próximo salvamento da história pode registrar o desbloqueio pelo VISE. O jogo também pode salvar itens no inventário. Desativar o mod não apaga esses dados.

## Preparar o ambiente

O repositório contém código, testes e documentação. Os arquivos do jogo, os programas externos e as imagens do catálogo são preparados localmente.

Use MSVC x64 com suporte a C++20, Windows SDK, PowerShell 7 e Python 3.12 na raiz do projeto. Instale o VISE com o plugin Luau no Vodka. Organize as dependências locais da seguinte forma.

| Caminho | Conteúdo |
| --- | --- |
| `.dev/bin/` | `luau.exe` e `luau-compile.exe` |
| `.dev/VISE-HEAD/` | Código-fonte do VISE com o SDK em `sdk/include/vise.hpp`, `scripts/validate-luau-scripts.py` e `docs/luau-cookbook.md` |
| `.dev/openrage-0.2.0-windows-x64/` | OpenRage CLI 0.2.0 |
| `.dev/vr/` | Pacote Windows x64 do ViceRPF, com um único `vicerpf.exe` e o carregador |

Ajuste os caminhos para a instalação local.

```powershell
$game = 'D:\Jogos\GTA6'
$env:VODKA_DIR = 'D:\Jogos\Vodka'
./build.ps1
```

O build compila o script, verifica as chamadas ao VISE usando o perfil `profiles/natives.1.0.2.1.json` do Vodka e executa os testes simulados. Os testes nativos verificam a reflexão antes de gerar `dist/double_trouble_pose.asi`. O ZIP em `dist/` contém os fontes. Ele não é um pacote pronto para arrastar para o jogo.

## Gerar e instalar os recursos

Feche o jogo. Use uma pasta de mods dedicada ao Double Trouble. A reconstrução local dos arquivos requer espaço adicional em disco. Verifique o resultado de cada comando antes de continuar.

```powershell
python tools/build_catalog.py $game
./tools/build_icons.ps1 -Game $game

$vr = (Get-ChildItem .dev/vr -Filter vicerpf.exe -Recurse).FullName
$mods = Join-Path $PWD 'runtime-vodka/mods'
$src = '.dev/armory-059/double-trouble'
& $vr mod install $game $src --mods $mods
& $vr mod loader --mods $mods
./tools/verify_armory.ps1 -Game $game -Mods $mods
```

Após a verificação dos cinco arquivos, copie o complemento, o script e os dois ícones. Esses comandos atualizam os arquivos do Double Trouble na instalação indicada.

```powershell
$scripts = Join-Path $env:VODKA_DIR 'scripts'
$icons = Join-Path $scripts 'double_trouble_icons'
New-Item -ItemType Directory -Force $icons | Out-Null
Copy-Item .dev/icons059/362C337E.png,.dev/icons059/A4C51AAE.png $icons
Copy-Item dist/double_trouble_pose.asi (Join-Path $env:VODKA_DIR 'plugins')
Copy-Item scripts/double_trouble.luau $scripts
```

Configure a pasta adicional de mods do Vodka com o caminho absoluto de `runtime-vodka/mods`. O Vodka 0.7.7 rejeita caminhos que contenham uma pasta chamada exatamente `runtime`.

1. Abra o jogo pelo botão **Jogar** e carregue o save de teste.
2. Com o personagem livre e os menus fechados, abra **F3** e escolha **Adicionar opções ao armeiro**. Use as setas e Enter, ou o direcional e X no DualSense. O pedido inclui curtas e longas sem equipá-las.
3. Abra o armeiro, escolha a ES9 em um slot de curtas e Dual Wield no outro. Salve no espaço de teste para guardar a alteração.

O mod não entrega itens automaticamente após morte ou carregamento. Se uma opção sumir, use novamente a opção de inclusão do menu **F3**. Uma entrega aceita fica bloqueada contra repetição para aquele inventário até morrer ou recarregar. Itens guardados podem aparecer com quantidade zero, então evite pedir de novo quando as duas opções já estiverem disponíveis.
Use a roda normal para alternar. O arquivo `vise.log` do Vodka registra os eventos com a marca `[Double Trouble]`.

A dupla de ES9 usa a pose direita de cada avaliação. O complemento C++ segue a ordem do VI Emotes e aplica a reflexão aos canais exclusivos da esquerda na avaliação normal, na avaliação rápida, após a árvore de animação e antes e depois da simulação de roupa. O log `DTpasses` mostra quais etapas receberam a pose. Use o menu **F3** para comparar com o espelhamento desligado, exibir o esqueleto e os dedos, medir os braços em centímetros ou gravar 12 segundos de diagnóstico. Consulte os [testes do espelhamento em cada etapa](docs/TESTES.md#espelhamento-nas-etapas-de-pose-e-roupa).

### Iniciar diretamente pelo executável

Se o VISE registrar `missing in catalog_sp` após a atualização, confira `runtime-vodka/mods/vicerpf_mods.log`. A data deve corresponder à partida e os redirecionamentos devem abrir sem erro. No PowerShell 7, use `./double-trouble.ps1 jogar` para passar o caminho absoluto do catálogo diretamente ao processo do Vodka. O comando usa os caminhos de jogo, dados e cache e o modelo de console do launcher. Outras preferências exclusivas da interface podem diferir. Evite uma pasta de mods na unidade G: quando o jogo também usar essa letra internamente.

## Desativar e reativar

Com o jogo fechado e a variável `VODKA_DIR` configurada, use `./double-trouble.ps1 status`, `./double-trouble.ps1 desativar` ou `./double-trouble.ps1 ativar`. O utilitário alterna o script, o complemento de pose e o carregador da pasta dedicada. Se a pasta for compartilhada, gerencie os pacotes pelo ViceRPF.

## Licença

[GPL-3.0-or-later](LICENSE). O VISE e os trechos de integração de pose adaptados do VI Emotes têm licença MIT. [VISE](LICENSE-VISE.txt) · [VI Emotes](LICENSE-VI-Emotes.txt).
