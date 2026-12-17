# Double Trouble

Mod experimental para o modo história de GTA VI 1.0.2.1 no Windows, com [Vodka](https://github.com/skuza-oss/vodka), [VISE 0.6.2](https://github.com/letilav0/VISE/releases/tag/v0.6.2) e [ViceRPF 0.3.4](https://github.com/0x000NULL/vicerpf).

A versão **0.5.9-dev** adiciona duas opções ao armeiro. O script usa o item do mod como arma principal e posiciona a arma parceira na mão esquerda.

| Opção | Parceira compatível | Slots |
| --- | --- | --- |
| Dual Wield - Curtas | Girardi ES9 | 2 e 3 |
| Dual Wield - Longas | Girardi Super400 | 9 e 10 |

O teste principal é com a ES9. Já foi possível ver as duas pistolas juntas. A mão esquerda ainda segue a animação original e não dispara de forma independente. Há falhas conhecidas de visibilidade, seleção e ícone. Consulte o [registro dos testes](docs/TESTES.md) antes de jogar.

**Faça backup dos saves antes de instalar.** O VISE registra as duas opções no próximo salvamento da história. O jogo também pode salvar itens no inventário. Desativar o mod não apaga esses dados.

## Preparar o ambiente

O repositório contém código, testes e documentação. Os arquivos do jogo, os programas externos e as imagens do catálogo são preparados localmente.

Use PowerShell 7 e Python 3.12 na raiz do projeto. Instale o VISE com o plugin Luau no Vodka. Organize as dependências locais da seguinte forma.

| Caminho | Conteúdo |
| --- | --- |
| `.dev/bin/` | `luau.exe` e `luau-compile.exe` |
| `.dev/VISE-HEAD/` | Código-fonte do VISE com `scripts/validate-luau-scripts.py` e `docs/luau-cookbook.md` |
| `.dev/openrage-0.2.0-windows-x64/` | OpenRage CLI 0.2.0 |
| `.dev/vr/` | Pacote Windows x64 do ViceRPF, com um único `vicerpf.exe` e o carregador |

Ajuste os caminhos para a instalação local.

```powershell
$game = 'D:\Jogos\GTA6'
$env:VODKA_DIR = 'D:\Jogos\Vodka'
./build.ps1
```

O build compila o script, verifica as chamadas ao VISE usando o perfil `profiles/natives.1.0.2.1.json` do Vodka e executa os testes simulados. O ZIP em `dist/` contém os fontes. Ele não é um pacote pronto para arrastar para o jogo.

## Gerar e instalar os recursos

Feche o jogo. Use uma pasta de mods dedicada ao Double Trouble. A reconstrução local dos arquivos requer espaço adicional em disco. Verifique o resultado de cada comando antes de continuar.

```powershell
python tools/build_catalog.py $game
./tools/build_icons.ps1 -Game $game

$vr = (Get-ChildItem .dev/vr -Filter vicerpf.exe -Recurse).FullName
$mods = Join-Path $PWD 'runtime/mods'
$src = '.dev/armory-059/double-trouble'
& $vr mod install $game $src --mods $mods
& $vr mod loader --mods $mods
./tools/verify_armory.ps1 -Game $game -Mods $mods
```

Após a verificação dos cinco arquivos, copie o script e os dois ícones. Esses comandos atualizam os arquivos do Double Trouble na instalação indicada.

```powershell
$scripts = Join-Path $env:VODKA_DIR 'scripts'
$icons = Join-Path $scripts 'double_trouble_icons'
New-Item -ItemType Directory -Force $icons | Out-Null
Copy-Item .dev/icons059/362C337E.png,.dev/icons059/A4C51AAE.png $icons
Copy-Item scripts/double_trouble.luau $scripts
```

Configure a pasta adicional de mods do Vodka com o caminho absoluto de `runtime/mods`. Abra o modo história, aguarde o carregamento do inventário e escolha a ES9 em um slot de curtas e Dual Wield no outro. Use a roda normal para alternar. O arquivo `vise.log` do Vodka registra os eventos com a marca `[Double Trouble]`.

## Desativar e reativar

Com o jogo fechado e a variável `VODKA_DIR` configurada, use `./double-trouble.ps1 status`, `./double-trouble.ps1 desativar` ou `./double-trouble.ps1 ativar`. O utilitário alterna o script e o carregador da pasta dedicada. Se a pasta for compartilhada, gerencie os pacotes pelo ViceRPF.

## Licença

[GPL-3.0-or-later](LICENSE). O VISE tem [licença MIT](LICENSE-VISE.txt).
