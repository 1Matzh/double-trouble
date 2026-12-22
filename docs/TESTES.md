# Registro de testes

O projeto usa o espelhamento direto da ES9. As versões e os diagnósticos experimentais abaixo registram os resultados da época.

## 0.5.9-dev · 16 e 17 de dezembro de 2026

Modo história de GTA VI 1.0.2.1, Vodka no Windows, VISE 0.6.2 e ViceRPF 0.3.4. Os resultados combinam observações em tela e o log final da sessão. Os contadores abaixo representam eventos do script. Um encaixe registrado não comprova que o objeto foi desenhado.

| Teste | Resultado observado | Estado |
| --- | --- | --- |
| Selecionar Dual Wield com ES9 no slot 2 e o mod no 3 | Duas pistolas visualmente iguais. O item do mod permaneceu selecionado. | Confirmado nessa configuração |
| Voltar à ES9 pelo próprio slot | O jogo equipou a ES9 na mão principal. A personagem fez a pose, mas a pistola ficou invisível. | Pendente |
| Guardar e sacar novamente com Tab | A dupla deixou de aparecer. Escolher de novo pelo menu recuperou a exibição. | Pendente |
| Ver o ícone na roda | O nome, a categoria e a munição 15/64 apareceram. A área da imagem ficou vazia. | Pendente |
| Remover a ES9 e tentar equipar a dupla | A opção continuou disponível no armeiro. O script voltou para Desarmado depois da seleção. | Bloqueio parcial |
| Retomar o save | O VISE encontrou o registro do mod. Isso não comprova recuperação após morte. | Registro lido |
| Trocar diretamente da dupla curta para uma longa | Não houve uma longa no ponto 0 durante esta sessão. Há relato de uma curta presa na versão anterior. | Repetir |
| Inverter os slots, carregar uma bag e testar após morrer | Sem confirmação visual nesta versão. | Repetir |

### Evidências para investigar depois

- O log registrou 11 ativações e 11 liberações da dupla curta, 12 retornos a Desarmado sem parceira e nenhuma suspensão do script.
- Na troca para a ES9, `dual released short` ocorreu quando a seleção já apontava para `362C337E`, mas o ponto 0 ainda continha `893068AE`. Verificar a ordem da restauração de visibilidade em `releaseHand` e da transferência para o ponto 0.
- Ao repetir o saque, comparar a visibilidade, o identificador da entidade e o osso de encaixe após a animação. `linked=true` indica vínculo com a personagem, sem identificar a mão.
- O VISE carregou as chaves `CC576A68D33D7E54` e `0F7C9AB52274E539` esperadas pelo catálogo. O PNG já contém duas silhuetas. Investigar o caminho de renderização da roda.
- A ES9 original apresentou nove componentes. Na primeira tentativa, o jogo confirmou dois dos cinco componentes ausentes. As dez tentativas seguintes não confirmaram os três restantes.
- `availability short=false` registrou o pedido de bloqueio. `orphan holstered short` confirmou a proteção posterior à seleção. O objetivo é retirar a opção da lista enquanto faltar a parceira.

### Histórico relevante

Na 0.5.7, a Super400 Bruiser recebeu uma cópia independente com dez de dez componentes confirmados e acabamento igual em tela. O braço esquerdo continuou em posição de apoio. Na 0.5.8, objetos genéricos apareceram sem detalhes na K17, Type 9 e em armas longas. A 0.5.9 retirou esse método e limitou o teste às duas definições nativas.

## 0.6.0-dev · Primeiro teste de IK da ES9

A versão experimental usa o catálogo da 0.5.9. A arma principal é identificada pelo item do mod no ponto 0 ou 1. A consulta de cada mão tem prioridade sobre a estimativa pela distância até o pulso. O alvo da mão livre é refletido no espaço local do personagem. A orientação da segunda pistola é calculada a partir dos eixos da primeira e dos eixos da mão que recebe a cópia.

Os testes simulados cobrem as duas direções, a troca de mão com e sem mudança do ponto de inventário, a ocupação por um objeto e a retomada da dupla. Também cobrem altura agachada com o personagem girado e interrupção ao selecionar a ES9 normal.

Na primeira partida, o VISE registrou a arma na direita e o braço esquerdo levantou separado. A captura mostrou o braço aberto demais e o cano apontado para o antebraço. O desvio do pulso estava perto de 17,5 cm em repouso. A compensação reduziu esse desvio em várias amostras, com picos durante movimentos. A animação de base permanece ativa.

O log usa `side` para o sentido, `via` para o método de detecção e `gap` para a distância em metros entre o pulso livre e o alvo antes do ajuste do quadro. A medida `grip barrel error` compara o eixo da pistola secundária com o reflexo do eixo da dominante. Essas medidas não confirmam a pose dos dedos.

Referências usadas para a experiência com [SET_IK_TARGET no GTA VI](https://gta6.gg/natives/0x903113263CD8863E/) e os [índices de braço do GTA V](https://cfxnatives.dev/natives/SET_IK_TARGET). Os índices 3 e 4 são hipóteses a verificar nos dois sentidos.


## 0.6.0-dev · Isolamento do braço esquerdo

Com o IK do mod desligado, selecionar Dual Wield de curtas com a ES9 na direita. Observar o ombro, o cotovelo, a palma e os dedos da esquerda em repouso e ao andar durante os oito primeiros segundos. Observar também se a direita e as pernas continuam livres. Trocar de arma para encerrar o teste. Selecionar a dupla de novo para repetir.

O clipe `tpose` do dicionário `gameplay@locomotion@male_generic@tiny_folder` contém as pistas do braço. A máscara `bonemask_armonly_l` inclui a clavícula, o braço, o antebraço, a mão e as 15 falanges com peso 1. O teste usa a tarefa secundária do jogo com o campo de filtro em 0x1C, conforme o uso de `upperbody_filter` pelo script compartilhado de 1.0.2.1. A confirmação de reprodução pelo VISE sozinha não comprova o isolamento visual nem a ausência de correções posteriores do jogo.

No primeiro lançamento pelo Vodka 0.7.7, o VISE leu o save e encontrou a ES9, mas as duas variantes retornaram `item=false weapon=false`. O log do ViceRPF era da partida anterior. Os cinco arquivos do catálogo passaram na verificação. O vínculo pela pasta padrão em G: carregou a DLL, mas o ViceRPF registrou erro 3 e abriu os arquivos originais. O vínculo foi desfeito. Com LARP_MODS_DIR apontando diretamente para a pasta verificada em A:, data.rpf e packs.rpf abriram sem esse erro.

Na partida pelo caminho direto, os três RPF foram lidos e as duas variantes voltaram a retornar `item=true weapon=true`. O VISE recuperou os desbloqueios, registrou a ES9 no ponto 2 e o Dual Wield no 3. Ao sacar a dupla, o jogo confirmou a reprodução de `tpose` nos quadros 12, 60, 120 e 180 e o fim no quadro 240.

O teste visual confirmou o braço esquerdo em T, mas a mão direita perdeu a empunhadura normal da ES9. Na segunda rodada, a única mudança na tarefa foi ativar `AIK_PROCESS_WEAPON_HAND_GRIP` (bit 9 em 0x48). O alvo de IK do mod continua desligado.

Com o bit 9 ativo, o braço esquerdo foi para trás do tronco e a segunda arma atravessou o corpo. A reprodução do clipe continuou aparecendo como ativa no log. A alteração foi revertida e o teste simulado exige os dois campos de controle de IK zerados. A perda da empunhadura direita durante a T-pose continua em investigação.

## 0.6.0-dev · Empunhadura da pistola

O teste com `leftarm_nospine_filter` manteve a esquerda em T, mas a inclinação da ES9 direita passou de −75° para cerca de −63° e voltou a −76° ao encerrar. A T-pose foi retirada.

O novo teste usa a versão esquerda nativa de `grip_1h_idle` em `gameplay@combat@weapon@grip@primary@pistol@1h@normal@female_172@lh`. A tarefa secundária dura oito segundos e começa após 45 quadros de observação. Ela não usa o alvo de IK do mod. O efeito aditivo sobre a animação original ainda precisa de confirmação.

| Máscara | Observação |
| --- | --- |
| `grip_l_hand_and_skel_l_hand_filter` | A esquerda atravessou o tronco, chegando a 16 cm à direita. |
| `grip_l_reduced_filter` | Mesmo sem o pulso, a mão cruzou para a direita. A máscara ainda inclui WH_L_Hand. |
| `lefthand_fingers_filter` | Exclui WH_L_Hand. Nas primeiras amostras, o pulso ficou entre 24 e 28 cm à esquerda. As distâncias do indicador e anelar ao pulso chegaram a 116,7 e 103,4 mm, próximas às da mão direita antes do teste. |

Os valores do log medem posições e distâncias. Eles não comprovam o alinhamento da arma na palma. A mão direita ainda apresentou variação durante a tarefa.

A simetria aparente ao caminhar foi um falso positivo. O jogador observou que os dois braços seguiam a caminhada sem a animação de arma. O indicador direito passou de 116,7 mm para aproximadamente 113 mm. Sem a tarefa secundária, o indicador direito ficou em 116,7 mm com a ES9 normal e com a dupla.

Com a máscara de dedos e o bit 9 ativo, a mão fechou na arma mas foi para dentro do corpo. Mesmo pedindo o pulso a pelo menos 23 cm do centro com SET_IK_TARGET, a leitura ficou entre 4 e 6 cm em repouso. O bit 9 foi desativado. O teste seguinte combina a máscara de dedos com o alvo de pulso esquerdo por oito segundos. O encaixe é fixo e o mod interrompe o clipe se detectar a mão mais de 4 cm além da linha central.

O clipe testado é o da personagem feminina de 1,72 m. Não há cópia das rotações do ombro e cotovelo, nem confirmação com a arma principal na esquerda.

Na rodada com a máscara de dedos, o alvo esquerdo e o bit 9 desligado, seis leituras com o clipe ativo mostraram o pulso de 21,3 a 24,5 cm à esquerda. Nenhum cruzamento foi registrado. A distância do indicador esquerdo ao pulso permaneceu em 116,7 mm. Na direita, variou de 113,2 a 115,2 mm, diferente dos 116,7 mm da empunhadura normal. O braço direito ainda sofre interferência. O script confere o fim do clipe a cada 12 quadros para liberar o alvo de IK.

## 0.6.0-dev · Espelhamento nativo da ES9

O teste anterior de curta com escopeta deixou a mão vazia. A curta voltou a aparecer depois de restaurar a visibilidade. A nova versão dispensa a escopeta, o clipe de oito segundos e o alvo manual de IK.

O Luau verifica a dupla, o lado dominante e a ocupação das mãos. O complemento recebe o evento `double_trouble:es9` e prepara uma cópia dos canais de animação antes do cálculo das transformações do esqueleto. A reflexão usa os referenciais de repouso das duas clavículas, braços, antebraços, mãos e falanges. Se o sinal parar por 200 ms, o jogo volta a receber os canais originais.

- Testes sintéticos aprovados para 19 pares, rotações de repouso diferentes, canais compartilhados, integridade da entrada e rejeição de índices inválidos.
- No Vodka 0.7.7, o VISE carregou o complemento e o plugin Luau. A mensagem `FK ready` indica apenas que o complemento iniciou.
- Na partida, comparar os contadores `passes` e `mirrored`, as distâncias dos dedos ao pulso e a imagem em repouso, caminhada e mira. Verificar se uma troca para a ES9 comum libera a pose.

### Primeira partida com o complemento

O slot 3 continha 893068AE durante o carregamento. Depois o item desapareceu e o armeiro ficou sem a opção de curtas. A consulta retornou quantidade zero e posse falsa. Uma entrega pontual com modo 3 permitiu selecionar a dupla novamente. O script temporário foi removido. A consulta também pode retornar zero para um item guardado, por isso esse resultado isolado não justifica repetir entregas automaticamente.

Com a ES9 no ponto 2 e a dupla ativa no ponto 0, o VISE identificou a direita pelo vínculo da arma e mapeou 19 pares. Nas primeiras 530 avaliações houve 530 espelhamentos em um esqueleto de 879 ossos. Na primeira leitura, os pulsos estavam a −0,271 m e +0,270 m no eixo lateral. Indicador e anelar mediram 116,7 mm e 103,4 mm em ambas as mãos. As medidas dos dedos não confirmam sozinhas o alinhamento da pistola.

O teste visual confirmou os braços espelhados e indicou que a ES9 esquerda continuava desalinhada. A calibração usa a posição e os eixos da arma principal refletidos no plano entre os ombros, com compensação da escala da mão. O vínculo permanece fixo. Na última amostra em repouso, os deslocamentos esperados e medidos diferiram em aproximadamente 1,1 mm. Houve diferenças maiores durante o movimento. A comparação entre entidades e ossos em uma única leitura pode incluir fases diferentes da atualização do jogo.

### Mira com o tronco girado

O jogador confirmou o encaixe em repouso e caminhando. Na mira, o braço esquerdo cruzou o peito. O alvo de IK separado ficou a 46 cm do pulso em uma leitura estável. A versão seguinte remove esse alvo e gira a cadeia esquerda a partir do ombro para alinhar o cano à direção da ES9 direita. A transição dura aproximadamente 120 ms e o log indica o peso em `aim`.

Os testes sintéticos verificaram cinco ângulos, a preservação dos canais direitos, a pose local de um dedo esquerdo e o retorno ao espelhamento comum. Falta validar a mira na partida, inclusive em movimento e ao soltar o gatilho de mira. A correção presume o encaixe medido na ES9 e não simula disparos independentes.

### Pequeno movimento no braço esquerdo

O jogador relatou uma oscilação perto do ombro. A partida anterior registrou 8.129 avaliações espelhadas em 8.129 chamadas acompanhadas. O contador não identifica a origem da oscilação. A versão seguinte pareia ossos intermediários entre os mesmos pontos anatômicos quando as cadeias têm a mesma profundidade. Ramos de roupa, objetos e o tronco ficam intactos.

O log registra os pares adicionais em `helpers` e os intermediários sem par nos dois lados somados em `unpaired`. Os campos `maxShoulderMm` e `maxArmMm` estimam o maior desvio no intervalo, respectivamente no deslocamento do ombro e no vetor do ombro ao pulso. Os cálculos usam a pose local antes da execução do jogo, sem escala ou correções posteriores. O teste sintético altera dois intermediários esquerdos e verifica que o pulso mantém a orientação. A confirmação em jogo está pendente.

### Teste de mira de 17/12/2026 às 18h22

Na partida com 936 ossos, o VISE mapeou 19 pares e espelhou as primeiras 2.559 avaliações sem erro. Não encontrou ossos intermediários nos caminhos medidos. Os dois desvios locais ficaram em 0,00 mm na precisão do log. Esses valores descrevem a entrada do cálculo do jogo.

Houve três acionamentos da mira. Nas quatro leituras específicas de mira, os pulsos ficaram separados lateralmente por 30,3 a 33,6 cm, com o esquerdo à esquerda. Durante o primeiro acionamento houve também uma amostra com a pistola direita inclinada a −60,7° e a mira ainda ativa. O pulso esquerdo ficou 14,6 cm à direita do direito no eixo lateral do personagem. A leitura isolada não identifica a causa nem comprova contato físico entre os braços.

O jogador confirmou o alinhamento dos dois canos com a mira sustentada e a pose correta em repouso. Ao soltar a mira, a esquerda cruzou brevemente para a direita e retornou. A oscilação perto do ombro apareceu apenas caminhando. O peso de mira ainda marcava 1,00 nas leituras que cercam o cruzamento. O log não registra o instante físico de soltura do botão. Na próxima investigação, comparar a entrada de mira com a inclinação da pistola durante a saída e medir a rotação do tronco durante a passada.

### Correção da caminhada e da saída da mira

A versão anterior mantinha a correção de mira enquanto uma das tarefas de mira estivesse ativa. Na observação de maior cruzamento a arma já apontava 60,7° para baixo. Com a nova versão, quando o controle de mira foi detectado pressionado, soltar o controle começa a retirar a correção em 75 ms. Uma nova pressão permite voltar à mira. Se o jogo nunca registrar a pressão, o script usa o estado das tarefas. O modo de saída acompanha a referência do corpo por 240 ms ou enquanto a tarefa atrasada persistir.

Durante a caminhada, o cálculo usa a rotação acumulada entre a raiz e o peito para refletir a partir do ombro no plano do corpo. A clavícula continua acompanhando o tronco. A compensação entra acima de 0,18 m/s e sai abaixo de 0,08 m/s, com transição de 160 ms. O limite de movimento para dentro varia de 7 a 12,5 cm a partir do ombro esquerdo com a compensação completa. O ajuste é uma rotação, sem esticar o braço ou reposicionar a arma a cada quadro.

Na simulação de 120 quadros com giro e inclinação do tronco, o pico de desvio do vetor ombro–pulso de 52 cm caiu de 46,784 mm para menos de 0,01 mm. O teste também verificou a integridade da direita e do tronco. Os testes de saída cobrem passos de 8 a 50 ms, nova pressão, tarefa atrasada e limite de alcance. Ainda falta confirmação visual em jogo.

Para conferir na próxima partida, caminhe em linha reta e faça curvas. Depois mantenha a mira, solte e volte a mirar rapidamente, parado e caminhando. No log, confira `mode=release`, `task`, `input` e `pose release`. O campo `body` mede a contribuição do plano do corpo, `chestDeg` registra o maior ângulo entre os planos no intervalo e `limited` conta as avaliações em que o limite de movimento entrou em ação.

### Escápula, clavícula e caixa torácica

A compensação do giro do peito piorou a caminhada no teste visual e foi desligada. O teste da escápula mantém a configuração de mira do último script em uso. A saída da mira continua pendente.

No esqueleto feminino de referência de 596 ossos, o braço e a clavícula auxiliar `BM_L_Clavicle` descendem da clavícula principal por ramos separados. As duas escápulas `BM_L_Scapula` e `SKEL_L_Scapula` descendem da auxiliar. O contador de intermediários da versão anterior só percorria ancestrais do braço e dos dedos. Um valor zero não excluía movimento nesses outros ramos.

A versão de teste espelha até 16 pares auxiliares. Os pares são resolvidos por nome e conferidos pelo parentesco. Cada lado usa a sua orientação e posição de repouso e conserva sua escala. A função não modifica os ramos centrais da coluna, das costelas nem os vínculos de acessórios. O teste local com 120 quadros simulados sobre o esqueleto de referência aceitou os 16 pares e identificou as três referências centrais de costela. Nenhum canal fora dos alvos foi alterado. Esse teste não determina os pesos da malha da jaqueta usada na partida.

No log `DTshoulder`, `mask=FFFF` indica que todos os 16 pares passaram na verificação e `ribs=7` indica que as três referências de costela foram lidas. Os três primeiros ângulos são as maiores diferenças locais entre as rotações esquerdas recebidas e as espelhadas, antes da substituição. Os ângulos das costelas são deslocamentos em relação ao repouso. Um valor zero não exclui movimento herdado da coluna ou aplicado depois do cálculo.

Na partida iniciada às 19h21 de 17/12/2026, o conjunto ativo tinha 840 ossos. Até a avaliação 1.370, todas as avaliações acompanhadas foram espelhadas sem erro. A máscara confirmou os 16 pares adicionais. Nos 23 intervalos marcados como caminhada, as diferenças locais máximas antes da substituição foram 13,87° para BM_Clavicle, 18,29° para BM_Scapula e 0,00° para SKEL_Scapula. O desvio das três costelas centrais em relação ao repouso foi 0,00°, 0,00° e 0,40° respectivamente. As referências das costelas foram apenas observadas.

### Caminhada validada em 17/12/2026

Com os 16 pares auxiliares, o jogador ainda viu um leve tranco. A primeira comparação de 349 quadros usou o referencial do peito. Na segunda, a medição passou a usar o referencial do pescoço para o trapézio e o do respectivo nível da coluna para cada lateral das costas. A diferença do trapézio caiu para menos de 1 mm nessa referência, sem modificar o pescoço.

A revisão adicionou oito pares nos ramos do ombro, deltoide, laterais das costas e grande dorsal. A máscara completa passou a ser `FFFFFF`. Os ossos compartilhados da coluna e das costelas continuam sem alterações. Os testes locais também passaram com os 24 pares no esqueleto feminino de referência.

Diferença máxima entre as origens dos ossos após reflexão no plano local, em duas caminhadas de 219 amostras cada, sem mira. As caminhadas não foram reproduções idênticas.

| Região | 16 pares auxiliares | 24 pares auxiliares |
| --- | ---: | ---: |
| Deltoide (BM_DeltoidDefinition) | 30,8 mm | 1,8 mm |
| Lateral superior (BM_Spine4) | 39,3 mm | 0,6 mm |
| Grande dorsal (MH_Latissimus) | 16,2 mm | 0,6 mm |
| Lateral média (BM_Spine3) | 5,5 mm | 0,6 mm |
| Lateral inferior (BM_Spine2) | 12,9 mm | 0,6 mm |

O jogador confirmou que os dois lados ficaram iguais na caminhada. Os observadores temporários foram retirados. A saída da mira permanece pendente de uma etapa separada.

## Inclusão manual pelo F3 no Vodka 0.7.7

O launcher exclui caminhos com um diretório chamado `runtime`. A pasta adicional passou para `runtime-vodka/mods`. Os cinco arquivos do catálogo foram verificados no novo caminho. A caminhada sem mira com os 24 pares auxiliares foi aprovada visualmente antes desta mudança.

O teste simulado cobre F3 entre amostras, ausência de entrega e de novo registro sem a tecla, troca de save, morte, inventário de missão, catálogo indisponível, itens já equipados e nova tentativa após recusa parcial. A aceitação pelo VISE não comprova visibilidade no armeiro.

O jogador confirmou a inclusão pelo F3 usando o launcher e salvou em outro espaço. O save original foi preservado. Ainda falta verificar a persistência ao recarregar.

## Alternância dos braços com a ES9

O script agora transmite o estado de caminhada e corrida ao complemento. A correção mede o arco do pulso direito a partir do ombro no referencial do peito. Após detectar dois extremos do balanço, gira o braço esquerdo em torno do ombro para o lado oposto do arco. A mão e os dedos mantêm a pose relativa do quadro atual. A correção perde força ao parar ou sustentar um gesto.

Os testes sintéticos cobrem caminhada, corrida e gesto sustentado a 30, 60 e 144 Hz. No jogo, testar sem mirar em linha reta, alternar caminhada e corrida, parar e passar por uma loja. Em `vise.log`, comparar `[DTstride]` e `pose FK`. O contador `alternating` registra quantas avaliações detectaram o ciclo. O valor deve cair a zero com a mão imóvel. Ainda falta validar os movimentos reais.

## Comparação da passada com F4

Na primeira versão, o jogo registrou 3.165 avaliações espelhadas. Houve intervalos em movimento sem detecção de alternância. O jogador observou oscilação lateral do pulso e momentos de sincronismo na corrida.

A segunda versão acompanha o cotovelo em relação ao ombro. Usa amostras temporizadas das rotações do braço, antebraço e mão. F4 alterna entre o atraso de meio ciclo e a leitura do ciclo em ordem inversa. A pose relativa dos dedos continua atual.

Em simulação com flexão do cotovelo defasada em um quarto de ciclo, o desvio máximo da ponta de um antebraço de 26 cm em relação à referência de meio ciclo ficou abaixo de 1,2 mm no modo padrão e próximo de 163 mm no reverso. Esses valores descrevem o modelo sintético a 30, 60 e 144 Hz. No jogo, comparar os dois modos em linha reta durante caminhada e corrida. O log registra o tempo do passo em DTstride e a amplitude lateral em milímetros em lateral mm L/R. A última coluna mede o pulso em relação ao cotovelo.

## Oscilação lateral e início da corrida

Na partida com F4, o último contador registrou 3.919 de 3.919 avaliações espelhadas. Os registros antigos não separavam corrida e caminhada. Para comparar, foram usados os intervalos laterais cujo registro DTstride anterior indicava movimento, mesmo modo e pelo menos 20 avaliações alternadas. Separação aproximada pelo maior tempo de passo no intervalo, com corte em 350 ms. Os dois registros têm janelas independentes.

| Modo e cadência | Janelas | Cotovelo E/D (mm) | Pulso E/D (mm) | Pulso relativo ao cotovelo E/D (mm) |
| --- | ---: | ---: | ---: | ---: |
| Alternado lento | 37 | 34/31 | 55/41 | 34/20 |
| Alternado rápido | 23 | 119/101 | 260/174 | 213/186 |
| Reverso lento | 4 | 55/38 | 80/72 | 59/55 |
| Reverso rápido | 8 | 116/101 | 298/204 | 231/216 |

São amplitudes médias, sem identificação de picos entre quadros nem comprovação de interferência de IK. O complemento substitui a pose local da esquerda antes da avaliação do esqueleto. O teste sintético com entradas esquerdas diferentes produziu rotações de saída idênticas nos dois casos.

A revisão mede o deslocamento lateral dos segmentos em relação ao corpo, preserva o arco alternado e limita a variação do atraso. Usa inicialmente 450 ms andando e 260 ms correndo. O estado de corrida é estimado pela velocidade, com entrada acima de 2,8 m/s e saída abaixo de 2,3 m/s. O campo alternating agora conta avaliações com mistura de movimento ativa, inclusive durante a aquisição da cadência. Validar no jogo partidas do repouso, aceleração, curvas e o gesto perto de lojas.

## Regressão da compensação lateral

Na partida seguinte, todas as 38 janelas de amplitude foram do modo alternado. O script já registrava a velocidade por categoria. As médias anteriores por cadência são apenas referências aproximadas.

| Movimento | Janelas | Cotovelo E/D (cm) | Pulso E/D (cm) | Pulso relativo ao cotovelo E/D (cm) |
| --- | ---: | ---: | ---: | ---: |
| Caminhada | 22 | 16,9/4,5 | 32,3/5,4 | 17,8/4,0 |
| Corrida | 16 | 19,9/10,6 | 32,9/20,1 | 27,2/20,6 |

A compensação lateral por segmento foi removida. A arrancada e a transição gradual de cadência continuam ativas. Com a mesma pose local direita e diferentes rotações do tronco, o teste sintético confirmou saídas locais idênticas no braço esquerdo. Ainda falta repetir a medição no jogo.

## Passada oposta pela pose das pernas

A consulta de leitura do VISE examinou 13 combinações de dicionário e clipe em 596 amostras da partida. Os dicionários de arma curta de uma mão para caminhada, corrida e repouso apareceram carregados em 578 delas. Nenhum dos 13 candidatos indicou reprodução ou tempo diferente de zero nas consultas a IS_ENTITY_PLAYING_ANIM e GET_ENTITY_ANIM_CURRENT_TIME. Isso não exclui outros clipes ou outras interfaces do motor. O script de leitura foi retirado.

O modo padrão usa o complemento nativo do VISE para ler a pose das coxas, joelhos e pés durante a avaliação do esqueleto. Compara a posição de cada perna com o reflexo da outra, no referencial da pelve. Procura a passada oposta mais recente sem voltar no tempo entre amostras selecionadas. O quadro escolhido fornece a pose da direita para o espelhamento, incluindo clavícula, braço, antebraço, dedos e auxiliares. O lado direito enviado ao jogo permanece original. Não há atraso fixo por velocidade, mistura de quadros ou correção angular nesse caminho. O F4 ainda oferece o reverso anterior para comparação.

No teste local da seleção de quadros, as posições coletadas estavam no referencial da personagem. O seletor encontrou uma correspondência em 815 de 873 amostras abaixo ou iguais a 2,8 m/s e em 503 de 506 acima desse limite. A diferença de tempo média foi de 453 e 246 ms, respectivamente. A execução nativa usa o referencial da pelve e precisa de verificação separada. Sem correspondência válida, inclusive no início, espelha a pose corrente. Parar, entrar na mira ou sair da dupla descarta o histórico.

A linha DTstride legPhase registra avaliações com um quadro anterior selecionado e o maior intervalo observado na janela. O contador mirrored do DTpose inclui também os quadros em que só havia a pose corrente. Os testes sintéticos verificam a escolha de uma amostra inteira, inclusive um dedo com movimento independente, a preservação da direita e o descarte do histórico ao parar.

### Primeiro teste no jogo com a fase das pernas

Até a leitura de 831 avaliações, as 831 foram espelhadas sem erro no complemento. O contador inclui os quadros com a pose corrente. Na transição de corrida para caminhada, o maior intervalo entre a pose corrente e a amostra selecionada passou de 284 ms para 479 ms e depois 645 ms em janelas sucessivas. Esses máximos não medem a diferença entre quadros consecutivos.

| Modo | Janelas | Amplitude média do cotovelo E/D | Amplitude média do pulso E/D |
| --- | ---: | ---: | ---: |
| Caminhada | 15 | 5,1 / 5,0 cm | 5,9 / 5,7 cm |
| Corrida | 10 | 10,9 / 10,1 cm | 23,7 / 17,0 cm |

O jogador percebeu melhora com trancos nas transições. A comparação com versões anteriores envolve percursos diferentes. Para distinguir saltos na escolha da amostra de retornos à pose corrente, registrar a sequência de quadros selecionados durante as mudanças de ritmo. Nenhuma suavização adicional foi aplicada.

## Reprodução sequencial e teste de conversão de clipes

O seletor antigo buscava a pose de menor erro em cada avaliação. Quando os pés se cruzavam, podia escolher a mesma amostra por vários quadros ou abandonar o histórico e voltar à pose corrente. Agora a busca estima a distância até o passo oposto. A leitura avança uma amostra por avaliação e só altera essa distância após confirmações consecutivas. A correção consome zero ou duas amostras em uma avaliação, sem interpolar as rotações.

Reprodução local das mesmas 1.379 amostras de pés e joelhos. Quatro sequências contínuas, com 1.375 mudanças de quadro. Os eventos contam a diferença de índice da origem da pose, incluindo as entradas no histórico.

| Medida | Antes | Depois |
| --- | ---: | ---: |
| Repetições | 164 | 37 |
| Avanços maiores que um quadro | 105 | 35 |
| Maior avanço | 20 | 2 |
| Recuos, incluindo a aquisição inicial | 8 | 3 |

Os três recuos restantes correspondem à primeira escolha da passada anterior em cada trecho longo. A aquisição aguarda um mínimo entre amostras disponíveis. Com isso, os quadros com passado selecionado caíram de 1.318 para 1.297. Ainda pode haver sincronismo ou tranco na partida do repouso. O teste usa coordenadas da personagem e ainda precisa de confirmação no jogo em coordenadas da pelve.

A linha DTstride informa locks (primeira escolha), next (avanço normal), holds (repetição) e skips (avanço de dois quadros). Testar em modo alternado, saindo do repouso, caminhando por dez segundos, acelerando até correr e voltando à caminhada sem parar.

### Conversão fora da partida

O leitor local de dicionários de Rage Tools VI, baseado em SixNG, conseguiu decodificar seis clipes de anim.rpf. Com o esqueleto feminino de 596 ossos, foi possível gerar em memória as rotações espelhadas de 19 articulações em 816 instantes ao todo. Caminhada e corrida genéricas com arma curta de uma mão têm 94 e 79 instantes principais, respectivamente. O teste também incluiu repouso e três clipes de combate com pistola. Os arquivos originais ficaram intactos.

O teste não identifica quais desses clipes a locomoção escolhe, nem produz um dicionário ZCD pronto para o jogo. Para substituir a leitura do histórico será preciso vincular os clipes convertidos ao estado exclusivo da dupla, com a fase e as transições do jogo. A versão instalada ainda usa o histórico.

### Clipes locais da ES9

O teste usa uma tarefa secundária PLAY_ENTITY_SCRIPTED_ANIM com a máscara bonemask_armonly_l. O script só inicia o ciclo para a dupla de ES9 com a arma principal à direita, a esquerda livre e o personagem em movimento. A reprodução é interrompida ao trocar de estado, mirar, guardar as armas ou perder a condição de dupla. A tarefa usa um dicionário próprio. Não há troca dos arquivos de locomoção globais.

A fase inicial é estimada pelos pés na entrada de cada ciclo. Os períodos de 0,88 s e 0,48 s vêm da partida de referência. Não há seleção de quadros da passada anterior. A tarefa ainda pode perder sincronia com a passada do jogo se o ritmo variar. O teste não constitui uma alteração do grafo MoVE.

A ida e volta das 19 trilhas de rotação por clipe apresentou erro máximo de 0,00084° na caminhada e 0,00234° na corrida. Isso mede a codificação. Avaliar visualmente a emenda do ciclo, o balanço dos braços, as transições e a volta à ES9 comum. Conferir registered_addon, ZCD requested, ZCD start e a progressão de phase em vise.log.

### Tarefa secundária e redes MoVE v19

Na revisão de 18/12/2026, o campo anim_flags em 0x38 passou a 0x21 (loop e secondary) e secondary_flags em 0x40 voltou a zero. Os testes inspecionam o buffer enviado para caminhada e corrida, incluindo a máscara esquerda e os campos de IK. A instalação identifica a revisão por `ZCD secondary=0x21`. Para isolar a diferença, o dicionário e o controle de repouso e mira permaneceram iguais. Falta verificar a empunhadura direita e as transições na partida.

Os 324 arquivos passaram na leitura estrutural e o hash do cabeçalho coincidiu com o índice em todos. Quatro redes contêm walk e run. Em 3E0EE3FA, 7F711964 e CF1B5CE4 aparecem também speed, direction e rate. Em A61C4C0F há registros de tipo aparente 11 com o mesmo identificador 30418304 na tabela de sinais e nas cinco estruturas abaixo.

| Hash de nome resolvido | Deslocamento no bloco de nós | Segundo campo de 16 bits |
|---|---:|---:|
| walk | 660 | 1 |
| run | 712 | 2 |
| sprint | 804 | 4 |
| idle | 1076 | 0 |
| sit | 1380 | 0 |

A repetição do campo 0 impede tratá-lo como ID único. O significado do sinal ainda não foi confirmado. Nenhuma das redes mostrou referência direta aos hashes de dicionário 8C53AB03, 46AD15D1 e EE4B4BE7 de caminhada, corrida e repouso com arma curta. Não há confirmação de que essas redes controlem o jogador. Registrar um arquivo no VFS só o torna disponível para streaming. O exemplo AnimGraph do VISE implementa uma máquina de estados em Luau. O próximo teste deve verificar quem fornece os clipes ao sinal antes de aplicar qualquer mudança no grafo. Não substituir grafos globais.

### Diagnóstico de bloqueio da locomoção na partida de 18/12

| anim_flags / secondary_flags | Resultado efetivamente observado |
|---|---|
| 0x21 / 0 | 71 inícios de caminhada e 16 de corrida no log anterior à recarga. Nenhum chegou à primeira medição de reprodução aos 0,4 s. A velocidade voltava a zero. |
| 0x21 / 1 | O tempo dos clipes avançou na caminhada e na corrida. A mão direita perdeu a pose. |
| 0x31 / 0 | A velocidade voltou a zero duas vezes em sequência. Após a proteção interromper a tarefa, a caminhada e a corrida funcionaram com a mão direita correta. |

A confirmação visual da terceira rodada corresponde ao espelhamento instantâneo. O script enviou o modo de pose do mesmo instante ao complemento nativo após interromper o clipe. Isso mantém os braços em fase, sem o seletor da passada anterior. Não é evidência de que a opção de tronco superior isolou a locomoção.

### ES9 com dois braços no mesmo dicionário

Versão experimental posterior aos testes da tabela anterior. O script solicita exclusivamente double_trouble_es9_pair.zcd e aplica botharms_nospine_filter. No filtro local, as 38 rotações dos dois braços têm peso 1. A coluna não participa. O script não envia eventos de espelhamento nem recorre à seleção de quadros. A conversão da esquerda acontece durante a geração do arquivo. O controlador de estados continua em Luau, sem substituir redes MoVE do jogo.

O ciclo de caminhada contém três passadas completas. A corrida usa um ciclo de 16 intervalos e a esquerda começa oito amostras à frente. Em repouso, os dois braços usam o mesmo instante. A mira mantém o último instante do clipe aim_0 da entrada de mira com uma mão. Ainda é preciso testar a orientação vertical, a reação ao disparo, os acessórios e as transições. A corrida rápida compartilha o ciclo de corrida. Agachamento e recarga não têm clipes próprios nessa versão.

Conferir no vise.log a assinatura `paired ZCD flags=0x21/1`, seguida de ZCD start idle, walk, run e aim e dos indicadores playing. O sinal 0x40 volta a 1 para preservar a locomoção observada no teste 0x21/1. Agora o próprio clipe fornece a empunhadura direita. Se duas tentativas de movimento terminarem em repouso antes de 0,25 s dentro de um segundo, o script suspende a tarefa até o próximo saque, sem habilitar o espelhamento.

### Maçã na esquerda com a ES9 na direita

O VISE 0.9.0 carregou o VISE Menu, o VFS, o script Luau e o complemento nativo do Double Trouble. O teste ao vivo registrou a ES9 comum 362C337E, o modelo 0x69E30E7FA7364863 na esquerda e o modelo 0xAF1C624C4834319E na direita. A tarefa de interação retornou true, com estado 7DACC751 e item 4406FED0 no retorno de GET_ITEM_INTERACTION_ITEM_ID com true. O contador de carga ficou em zero. A leitura também mostrou a maçã na direita na transição, antes de ir para a esquerda. A mão direita manteve a faixa de altura do porte da ES9 durante a caminhada. O pulso esquerdo ficou em mediana a 0,294 m acima da origem da personagem, enquanto o direito ficou a 0,088 m abaixo, em 139 amostras entre 1,5 e 2,25 m/s com os dois modelos presentes.

O filtro bonemask_armonly_l limita o dicionário experimental ao lado esquerdo. O script só associa a segunda ES9 à esquerda, com a direita como mão principal. Foram adicionadas verificações da tarefa de interação antes da consulta dos objetos anexados. Quando a tarefa ocupa a personagem, o mod interrompe seu clipe e libera o encaixe. Ao terminar, o mod retoma se a dupla continuar selecionada e a esquerda estiver livre. O teste simulado cobre uma tarefa ativa sem objeto anexado e com zero slots de carga.

Os hashes identificam a interação observada. A consulta ainda não atribui a pose a um clipe específico ou a um grafo MoVE. A sonda foi retirada após a captura. A observação da maçã permite comparar o comportamento do jogo quando cada mão tem uma função, com a mão direita da ES9 comum como referência.

A rodada seguinte com double_trouble_es9_pair.zcd e máscara esquerda confirmou o encaixe da cópia. O usuário ainda observou perda de pose da mão direita durante a caminhada. O log confirmou avanço dos clipes de repouso e caminhada sem suspender a tarefa. Essa configuração não passou no critério de preservar a empunhadura nativa.

O teste seguinte usou o dicionário double_trouble_es9_left.zcd. A validação independente exige exatamente os 19 ossos da esquerda em cada um dos quatro clipes e compara as rotações com o arquivo de geração. O erro máximo medido foi 0,00257°. O VFS 0.9.0 pode registrar o dicionário de nome novo pelo comando de Rescan no menu de extensões. A versão separa a influência dos canais da direita do efeito causado pela tarefa de animação sobre os estados nativos. A verificação visual da mão direita continua necessária.

O Rescan registrou o arquivo com o jogo aberto, e o script recarregado confirmou walk e idle em reprodução. O braço esquerdo entrou em uma pose próxima de T. O pulso ficou a cerca de 62 cm lateralmente em repouso, contra 26 cm na rodada com o arquivo de 38 trilhas e a mesma máscara. As rotações decodificadas da esquerda eram iguais entre os dois arquivos dentro de 0,000004°. A diferença observada aparece durante a reprodução ou a composição da tarefa. Ainda não foi possível identificar qual. A animação de curtas foi pausada na sessão aberta. O log confirmou a liberação do clipe e nenhum novo início mesmo com Dual Wield – Curtas selecionado.

### Sonda C++ da interação da maçã

Na versão 1.0.2.1, GET_ITEM_INTERACTION_STATE procura a tarefa de tipo 0x162 no slot 1 da árvore em +0x658 e no slot 3 da árvore em +0x650. O retorno vem do descritor de estado ligado à tarefa em +0x3F0. A leitura de atividade usa também o slot corrente de cada árvore. Já PLAY_ENTITY_SCRIPTED_ANIM percorre a construção de outra tarefa em 0x04A4E870. Os offsets referem-se a campos internos desta versão e são verificados pelo fingerprint e pelas assinaturas na inicialização do complemento.

A sonda C++ registra [DTitemCPP] com o item, estado, modelos nas duas mãos, árvore e slot, tipo da raiz e vtable relativa da tarefa. A linha FK prev é a amostra da entrada da passagem de pose anterior para o mesmo esqueleto. Os quaternions são, nessa ordem, braço, antebraço, mão e primeira articulação do indicador da esquerda, seguidos dos mesmos ossos da direita. O bitmap pose indica os canais presentes. A sonda não altera as matrizes, as tarefas ou os objetos observados.

O teste de comparação usa três trechos com a ES9 comum na direita. Registrar alguns segundos com a esquerda livre, repetir ao segurar a maçã parado e caminhando e observar a saída da interação. O alvo confirmado é o item 4406FED0. A captura encerra 90 segundos após detectá-lo. O log precisa mostrar em qual árvore a maçã realmente roda e se a pose já está presente nas rotações entregues à etapa de FK. Até a captura, a possibilidade de inserir um dicionário .zcd no caminho nativo da interação continua em aberto. A animação experimental de curtas segue pausada.

### Resultado da sonda C++ na partida

A captura encontrou 59 amostras com a maçã na esquerda e a ES9 na direita. Em todas, a tarefa 0x162 com vtable relativa 0x063C0050 estava na árvore +0x658, slot 1. A árvore +0x650 continuou com a mesma raiz 0x010 no slot 5, também observada com a ES9 sozinha. A pose já estava composta na entrada da avaliação FK. Em amostras de caminhada entre 1,55 e 2,15 m/s, a diferença mediana para a pose mais próxima entre as amostras da ES9 sozinha foi de 69,2 graus no antebraço esquerdo e de 5,1 graus no direito. O indicador direito coincidiu dentro da precisão do log. A medição usa amostras próximas por faixa de velocidade, sem sincronizar as passadas entre as duas situações.

A rotina da tarefa consulta o descritor de estado do item. O slot 1 identificado no log é uma posição na árvore de tarefas. Ainda falta localizar o vínculo que aceitaria um dicionário externo nessa tarefa. A reprodução por vise.anim.play continua passando por PLAY_ENTITY_SCRIPTED_ANIM, que cria outra tarefa. Registrar um .zcd no VFS deixa o arquivo disponível para streaming.

Foi validada uma alternativa no ponto de saída comum às duas mãos. O ensaio offline em .dev/item-overlay-check.cpp recebeu as 326 poses decodificadas dos quatro clipes do Double Trouble. Cada chave esquerda foi gravada em um canal próprio de uma cópia do quadro. Os bytes dos canais originais e dos registros direitos permaneceram iguais, inclusive quando os dois lados compartilhavam o mesmo endereço de entrada nos dados de teste. Esse ensaio verifica o isolamento no buffer. Ainda precisa de validação visual no jogo e não usa o slot nativo da maçã diretamente. O log da sessão está em .dev/item-cpp-session.log.

### Espelhamento da pose atual

O script envia o mesmo sinal booleano em repouso, caminhada, corrida, mira, disparo e recarga. Os estados de mira, disparo e recarga aparecem no log apenas para identificar os testes. O complemento usa as rotações e posições já avaliadas pelo jogo e reflete para a esquerda com os eixos de referência do esqueleto. A implementação ativa dispensa o histórico de passadas, a mudança de fase, a interpolação de mira e os clipes .zcd. Os braços refletem o mesmo instante, inclusive durante a locomoção.

A verificação de interação da maçã continua liberando a mão esquerda se o jogo precisar dela. O vínculo da ES9 esquerda à mão usa o encaixe fixo já medido. A animação espelhada afeta a pose do braço e dos dedos. O disparo e a recarga continuam sendo operações da arma original.

Os testes do script verificam um único sinal em todas as ações e a suspensão durante interação, troca de arma e troca de mão. O teste C++ verifica a resposta imediata à alteração do pulso da direita, o retorno exato ao receber novamente a mesma pose e a preservação dos canais da direita byte a byte. O jogo aberto recebeu o script por hot reload. A versão do complemento já carregada aceita o modo booleano, que deixa desativados o seletor de passado e a correção de mira. O novo build também remove esses caminhos do ponto de entrada nativo.

O teste ao vivo registrou a dupla por mais de 1.600 avaliações nativas espelhadas, com eventos de mira, disparo e recarga e sem erro de avaliação. O log também registrou a liberação do espelhamento ao selecionar a ES9 comum. Os contadores de alternância, repetição e salto da passada ficaram todos em zero. Em algumas amostras, a posição final da mão esquerda passou para o outro lado do centro da personagem. Isso fica registrado como comportamento da pose pura, com confirmação visual pendente.

### Menu F3 e rotações do esqueleto

F3 abre o painel. A opção Adicionar opções ao armeiro pede a inclusão das duas variantes no inventário completo. Use setas e Enter, ou direcional e X no DualSense. F3, Esc ou círculo fecham o painel. Espelhamento da ES9 alterna a variante de curtas entre o espelhamento e a pose normal para comparação. Mostrar esqueleto desenha a direita em azul, a esquerda em laranja e o tronco em cinza. Mostrar dedos acrescenta as articulações das mãos. Medidas dos braços mostra as distâncias entre ombro, cotovelo e pulso de cada lado. Registrar 12 segundos no log fecha o menu e registra as medidas enquanto o jogador se move. Os registros usam o prefixo joints.

Na passagem nativa de pose, o espelhamento agora copia só as rotações do braço, da mão e dos ossos auxiliares espelhados. As posições e escalas vêm dos canais originais do jogo, inclusive nas cadeias do ombro e das costas. O teste C++ usa deslocamentos e escalas diferentes para cada lado e verifica que os canais de posição e escala permanecem iguais byte a byte. Isso elimina os deslocamentos e escalas introduzidos pelo método anterior. O teste visual ainda precisa confirmar a roupa e a influência de camadas posteriores do jogo. Compare caminhar, correr e pular com a opção de espelhamento ativa e desativada, com a câmera na mesma posição.

### Influência da locomoção no braço esquerdo

Na comparação pelo F3, a esquerda ainda fez parte do balanço original ao correr com a dupla, inclusive para a frente e para trás. A roupa também esticou em algumas passadas. A revisão incluiu 55 pares de ossos de deformação além dos 24 que já cobriam ombro e costas. A lista inclui ramos do braço, cotovelo, antebraço, pulso, dedos e peito. Cada par precisa ter pais correspondentes no esqueleto e usa a rotação direita do mesmo instante. O teste local validou os 55 pares em 120 poses simuladas no esqueleto de referência de 596 ossos. Os canais da direita, as posições e as escalas foram preservados byte a byte.

O log `DTskin` registra os pares espelhados, o pico de diferença angular para a pose original da esquerda e quantas rotações conferem logo após a avaliação do esqueleto. Compare a corrida com a mesma roupa e o espelhamento ligado e desligado. A deformação visual ainda precisa ser testada no jogo. O [VISE documenta uma etapa de simulação de tecido](https://github.com/letilav0/VISE/blob/v0.9.0/docs/re-deep/skeleton-pose-1.0.2.1.md#6-cloth-the-symptom-and-the-fix) que lê a animação antes da avaliação do esqueleto, portanto a conferência do log cobre os ossos até essa avaliação.

Na partida com a ES9, os 55 pares adicionais estavam ativos e o `DTskin` registrou zero divergências nas rotações verificadas. O jogador ainda viu o balanço e o esticamento com a mesma roupa. A captura de 12 segundos do F3 passou a registrar também as posições do cotovelo e do pulso que o jogo expõe em coordenadas de mundo. Cada braço é medido a partir do próprio ombro e o eixo entre os ombros define o plano de reflexão. O log `joints` agrega o erro máximo em centímetros e a quantidade de amostras por intervalo.

No trecho a partir de 2,5 m/s, com velocidades próximas de 7 m/s nos dois modos, a diferença máxima com o espelhamento ligado foi 0,06 cm no cotovelo e 0,06 cm no pulso. Com o espelhamento desligado, foi 40,26 cm no cotovelo e 64,48 cm no pulso. A comparação confirma a simetria das articulações medidas durante a corrida. A deformação da malha e a simulação da roupa ainda precisam de observação própria.

### Salto em movimento e ossos de deformação

O jogador reproduziu o movimento extra com a pele do braço exposta. A sonda temporária `DTjump` resolveu os 225 pares laterais do esqueleto humano de referência. Ela comparou as posições no plano dos ombros e mediu oito segmentos auxiliares em relação aos respectivos pais. Foram registradas 33 amostras em dois saltos, incluindo a preparação e a aterrissagem. Com a dupla ativa, a diferença máxima foi 0,04 cm no cotovelo principal e 0,05 cm no pulso.

O segmento da clavícula auxiliar até a frente do deltoide (`BM_L_DeltoidFront`) chegou a 14,35 cm na esquerda e 4,11 cm na direita no mesmo instante. Os ossos pais estavam a 0,02 cm da posição espelhada. A diferença vetorial do segmento chegou a 11,01 cm. O redondo maior (`MH_L_Teres`) chegou a 8,31 cm e o auxiliar superior do cotovelo (`MH_L_ElbowUpper`) a 7,10 cm, também com os respectivos pais espelhados. A mudança de comprimento indica diferença de deslocamento ou escala nos ramos de deformação, que conservam esses canais da animação original. A sonda não lê os canais locais separadamente.

Na mesma captura, a diferença no segmento do trapézio (`BM_L_Trap`) chegou a 3,82 cm e na lateral da coluna (`BM_L_Spine4`) a 2,09 cm. Esses ramos ficam fora da cadeia que liga a clavícula auxiliar ao deltoide. Os maiores desvios do quadril e das pernas refletem a postura assimétrica do salto e são medidos no plano dos ombros.

### Posição e escala dos ossos auxiliares

Os 79 pares auxiliares já usados pelo espelhamento passam a transferir rotação, deslocamento e escala do mesmo quadro. O deslocamento parte da pose de repouso da direita, é refletido pelo referencial dos ossos pais e somado à posição de repouso da esquerda. A escala usa o fator animado da direita nos eixos de repouso da esquerda. Como o esqueleto armazena três canais de escala, a transformação usa a componente diagonal nesses eixos. As posições e escalas dos ossos principais conservam os canais originais, e o complemento só substitui canais na esquerda.

O teste simulado usa animações diferentes para cada lado, escalas de repouso diferentes e uma troca de eixos entre os ossos. Um ensaio adicional aplicou posições e escalas animadas nos 79 pares em 120 poses do esqueleto de referência de 596 ossos. O log `DTskin` agora registra quantos pares receberam posição e escala e se os valores conferem na saída da avaliação do esqueleto. A comparação dos comprimentos dos auxiliares durante o próximo salto em jogo está pendente.

### Movimento residual visto após o espelhamento dos auxiliares

O jogador relatou que a deformação visual parou de aparecer. O `DTskin` registrou os 79 pares com posição e escala e zero divergências nos três tipos de canal à saída da avaliação do esqueleto. Uma sonda temporária comparou o pulso esquerdo com a reflexão do direito no plano entre os ombros, usando coordenadas da personagem para medir a diferença frente–trás.

No primeiro salto registrado, o erro do pulso em relação ao plano dos ombros chegou a 0,03 cm, enquanto a diferença frente–trás dos pulsos chegou a 18,19 cm no referencial da personagem. Em um trecho de caminhada, com o peito girado cerca de 59 graus em relação ao corpo, o pulso direito estava 27,02 cm atrás e o esquerdo 12,21 cm à frente. A posição esquerda coincidiu com a reflexão pelo peito dentro de 0,01 cm.

Depois de recarregar o save, o jogador reproduziu a animação de esconder a ES9 perto da loja. Em 20 amostras consecutivas com a dupla ativa, o pulso direito percorreu 5,00 cm no eixo frente–trás do corpo, e o esquerdo percorreu 17,28 cm. O erro do pulso esquerdo em relação à reflexão no plano dos ombros ficou dentro de 0,03 cm. O movimento extra acompanhou a rotação do peito durante o trecho. A saída da avaliação do esqueleto continuou com os 79 pares auxiliares ativos e zero divergências de rotação, posição ou escala.

### Espelhamento no eixo do corpo

A reflexão atual usa o eixo lateral do corpo, expresso no referencial do peito por meio da cadeia até a raiz. A clavícula esquerda conserva o ponto de ligação com o tronco e sua rotação inicia a cadeia espelhada. O cálculo usa a mesma pose da direita em todos os movimentos. As rotações, posições e escalas da direita e do tronco compartilhado vêm da animação original.

O ensaio local variou a rotação da raiz e do peito e conferiu ombro, cotovelo e pulso a partir da clavícula de cada lado. Em 120 poses do esqueleto de referência de 596 ossos, o erro máximo em relação ao plano do corpo ficou em 0,007 mm. Os 79 pares auxiliares continuaram a receber posição e escala. A captura do F3 passou a medir as diferenças dos braços desde as clavículas no eixo do corpo e a registrar a posição frente–trás dos pulsos. A verificação visual do pulo andando e da animação de esconder a ES9 ficou para a próxima partida.

### Aproximação dos braços com a ES9 escondida

O jogador confirmou que pulos e corrida ficaram mais precisos e mostrou as mãos se encontrando atrás do corpo ao esconder as ES9. A sonda temporária `DTclearance` mediu 2,65 cm entre os pulsos na pose parada, com o pulso esquerdo 3,01 cm à direita da posição lateral da coluna. A pose do braço esquerdo coincidiu com a reflexão do braço direito no eixo do corpo dentro de 0,03 cm. O deslocamento da pistola esquerda em relação ao pulso nessa amostra foi de 103,4 mm, coerente com o encaixe durante a reprodução. O `DTskin` registrou os 79 pares auxiliares com zero divergências na aplicação de rotação, posição e escala.

Na pose baixa registrada, os pulsos ficaram separados por 38,75 cm, enquanto a distância lateral entre o cotovelo esquerdo e o centro do quadril ficou em 1,60 cm. Isso distingue o encontro das mãos atrás do corpo da aproximação do cotovelo ao quadril. As medições são de articulações e não incluem o volume da malha. O espelhamento atual calcula a pose por simetria e não testa a folga das mãos, das armas ou do braço em relação ao corpo.

### Clavícula e ombro no referencial do peito

Na comparação com o esqueleto visível, a base da clavícula esquerda ficou a até 0,04 cm da reflexão pelo peito. A extremidade junto ao ombro, porém, ficou até 12,70 cm distante desse mesmo reflexo em repouso. Durante a mira anterior, a diferença entre o plano do peito e o plano do corpo se aproximou de 90 graus. A composição das duas reflexões pode aplicar quase 180 graus à rotação esquerda, a partir da clavícula.

Uma sonda de leitura calculou um ombro de referência a partir da clavícula espelhada no plano do peito. Em seguida, simulou IK de dois ossos do lado esquerdo, com o pulso espelhado no plano do corpo e o cotovelo espelhado orientando a dobra. A simulação preservou os comprimentos do braço e do antebraço. Alguns alvos exigiram recuo de até 3,59 cm em repouso e 0,66 cm em movimento para permanecer dentro do alcance do ombro ancorado. O ensaio comparou posições de articulações. Ainda falta validar orientação da arma, deformação da malha e folga em relação ao tronco e à mão direita. A pose executada no jogo continuou a da versão instalada.

### IK de dois ossos com ombro ancorado ao peito

A clavícula e a escápula esquerdas espelham a pose direita no referencial do peito. O IK usa o ombro resultante como âncora e reflete o pulso e a referência de dobra do cotovelo no eixo do corpo. A resolução mantém os comprimentos dos dois segmentos e a rotação do punho em relação ao antebraço. A mesma resolução é usada em todos os movimentos. A folga é calculada pela largura de repouso dos ombros e pelas posições do tronco e da mão direita. Ela usa as articulações como referência para o espaço ocupado pelo corpo e pela empunhadura.

O ensaio com 120 poses e 596 ossos verificou erros abaixo de 0,002 mm no alvo resolvido e no comprimento dos segmentos. Os canais da direita e os 79 pares auxiliares passaram nas verificações. O `DTik` informa o pico de deslocamento por folga, o ajuste por alcance e as avaliações sem solução válida. A validação visual das transições, da empunhadura e da folga em jogo continua pendente.

### Correção do sentido da folga no IK

Na primeira partida com o IK, o pulso esquerdo ficou ao lado do braço direito durante diferentes movimentos. O `DTik` chegou a registrar 760,44 mm de deslocamento por folga sem falha de solução. O alvo já estava no lado errado antes da aplicação no esqueleto. A reflexão é invariante ao sentido do vetor que define o plano. A primeira versão reutilizava esse vetor para indicar o lado externo do braço, que depende do sentido anatômico.

A direção da folga agora vem das origens das coxas no quadril animado. Quando essa referência não está disponível, a orientação das clavículas fornece o sentido. A resolução do alcance também mantém a restrição lateral quando a projeção radial traria o alvo de volta para dentro do corpo.

O teste reproduziu a inversão do vetor de reflexão no esqueleto de referência de 596 ossos por 120 poses. O pulso esquerdo permaneceu à esquerda do centro do tronco no eixo anatômico, com pelo menos 27,50 mm de separação lateral nesse ensaio. Os 79 pares auxiliares continuaram ativos e os canais direitos permaneceram iguais byte a byte. O campo `peakWristCrossMm` permite acompanhar qualquer cruzamento do pulso na próxima partida.

### Espelhamento direto com a dobra do cotovelo preservada

Na partida seguinte, o `DTik` mostrou zero falhas de solução e zero cruzamentos do pulso. A captura de articulações mostrou que o IK ainda podia alterar a forma do braço. Em um pulo, a flexão mediu 56,27 graus no cotovelo direito e 0,05 grau no esquerdo. Em outro trecho, com a ES9 atrás, o esquerdo dobrou 127,81 graus enquanto o direito dobrou 60,95 graus. Na amostra de pulos, a projeção do braço inteiro no eixo do corpo reduziu o maior desvio frente–trás previsto de 25,54 para 11,33 cm em comparação com o plano do peito.

A versão atual espelha diretamente os ramos esquerdos correspondentes do tronco, do ombro e do braço. O ombro conserva a âncora no peito e uma única rotação no braço superior orienta toda a cadeia no eixo do corpo. A correção de folga atua sobre essa rotação, preservando o ângulo do cotovelo e a empunhadura. Os canais da coluna compartilhada e da direita conservam a pose do jogo. A folga usa posições das articulações como aproximação do espaço ocupado.

Os testes locais mantiveram a dobra do cotovelo, a empunhadura e os canais da direita. Em 120 poses do esqueleto de referência, o erro no alvo e no comprimento dos segmentos ficou abaixo de 0,002 mm. Os 79 pares auxiliares continuaram ativos. O log `DTarm` registra a diferença angular dos cotovelos, o ajuste de folga e os cruzamentos do pulso. A validação visual do pulo, da corrida e da pose com a arma atrás fica para a próxima partida.

### Espelhamento direto do tronco superior

Na partida seguinte, o jogador ainda observou movimento extra na esquerda e um desvio ao esconder a ES9 atrás do corpo. O `DTarm` registrou até 108,05 mm de deslocamento no alvo do pulso devido à folga da versão anterior. O `DTskin` confirmou a aplicação dos canais substituídos na saída da avaliação. A leitura não distingue alterações posteriores da malha ou da roupa.

A nova versão usa a pose direita do mesmo instante como referência para todos os movimentos. A rotação, o deslocamento e a escala são transferidos em relação ao esqueleto de repouso, desde os ramos laterais do tronco superior até os dedos. A clavícula e a escápula acompanham o peito pelo próprio esqueleto. O lado direito, os ossos centrais compartilhados e os controles de encaixe continuam com os canais do jogo.

Em 120 poses simuladas no esqueleto de referência de 596 ossos, os 116 pares receberam os três canais. Trocar a animação aplicada na esquerda produziu a mesma saída espelhada, e os canais do lado direito e os centrais foram preservados byte a byte. O erro máximo do pulso no ensaio foi de 0,0015 mm. O `DTarm` identifica a versão pelo campo `mode=direct`. A revisão visual do pulo, da corrida e da pose de esconder a ES9 fica para a próxima partida.

### Influência do tronco no espelhamento direto

O jogador observou menos movimento extra na esquerda, com diferença ainda visível ao se mover. Em um trecho com 10.630 avaliações espelhadas, o `DTskin` registrou 1.233.080 verificações de ossos, sem divergência de rotação, posição ou escala na saída da avaliação. O `DTarm` manteve a diferença de flexão dos cotovelos em 0,00 grau na precisão do log.

A sonda `DTspace` comparou o vetor da clavícula ao pulso de cada braço em 1.865 amostras com a dupla ativa. A primeira referência usa o eixo lateral animado de `SKEL_SPINE6`. A segunda usa o eixo lateral do personagem. A sonda mediu as posições dos ossos expostas pelo jogo.

| Movimento | Diferença máxima pelo eixo do peito | Diferença máxima pelo eixo do personagem |
| --- | ---: | ---: |
| Caminhada | 0,08 cm | 36,03 cm |
| Corrida | 0,11 cm | 39,81 cm |
| Pulo | 0,16 cm | 46,41 cm |

No quadro com 46,41 cm de diferença em relação ao eixo do personagem, o pulso esquerdo estava a 0,04 cm do reflexo pelo peito, cujo eixo estava inclinado 28,76 graus. A diferença acompanhou o giro do tronco compartilhado. Bloquear uma camada local do braço esquerdo manteria esse giro herdado. A pose específica de esconder a arma ficou sem marcação isolada na captura.

### Eixo do personagem com articulação do ombro ancorada

A clavícula e a escápula continuam espelhadas no referencial do peito. O eixo lateral do personagem orienta a reflexão a partir da articulação do ombro esquerdo, preservando sua posição na extremidade da clavícula. O braço, o cotovelo, o pulso e os dedos usam a mesma transformação em todos os movimentos. A cópia usa a pose direita do mesmo instante, com a dobra do cotovelo e a empunhadura. O complemento preserva os canais da direita e da coluna compartilhada.

O ensaio local com 120 poses do esqueleto de referência, de 596 ossos, variou a rotação da raiz e do peito. O erro máximo nos pontos medidos do braço em relação ao reflexo no eixo do personagem foi de 0,0020 mm. O desvio máximo da âncora entre clavícula e ombro foi de 0,0002 mm. Os 116 pares espelhados passaram nas verificações, e os canais da direita e dos ossos centrais foram preservados byte a byte.

O `DTarm` identifica a versão com `mode=character axisAnchor=shoulder`. A captura do F3 mede os vetores dos cotovelos e pulsos em relação aos respectivos ombros. A validação visual em jogo fica para o pulo e a pose de esconder a ES9.

### IK com alvos espelhados de pulso e cotovelo

Na partida seguinte, o jogador avaliou mal o resultado da rotação em torno do ombro. O `DTarm` registrou a mesma flexão nos dois cotovelos e o `DTskin` confirmou a aplicação dos canais nos 116 pares durante a observação. Esses contadores medem o esqueleto durante a avaliação.

O IK usa as posições absolutas do pulso e do cotovelo direitos refletidas no eixo lateral do personagem. A clavícula e a escápula acompanham o peito e dão ao braço esquerdo sua âncora. O pulso tem prioridade. Se exceder o alcance, o IK o projeta para a posição alcançável mais próxima. Com o pulso resolvido, o cotovelo ocupa o ponto viável mais próximo do seu alvo espelhado. Os comprimentos do braço e do antebraço, a pose espelhada dos dedos e a orientação espelhada da empunhadura são preservados. A mesma operação atende todos os movimentos e escreve somente nos ossos da esquerda.

O ensaio com 120 poses simuladas no esqueleto de 596 ossos variou a posição e a rotação da raiz e do peito. Incluiu 59 alvos de pulso alcançáveis e 61 fora do alcance. A reconstrução do esqueleto chegou à solução com erro máximo de 0,0009 mm no pulso e de 0,0006 mm na projeção do cotovelo. Os 116 pares passaram nas verificações e os canais da direita e dos ossos centrais permaneceram iguais byte a byte.

O `DTarm` usa `mode=ik`. O campo `peakWristReachMm` mede quanto o alvo do pulso recuou por alcance. `peakElbowTargetMm` mede a diferença entre o cotovelo resolvido e o espelho desejado, e `peakElbowSolveMm` verifica a aplicação da solução no esqueleto. A captura do F3 compara os pontos absolutos no eixo do personagem. A validação visual em jogo fica pendente.

### IK da clavícula com o peito como âncora

Na partida com o IK de dois ossos, o jogador viu a mão espelhada e o cotovelo esquerdo mais reto ao esconder a ES9 atrás do corpo. O `DTarm` registrou trechos com erro de alcance do pulso de 0,00 mm, erro de aplicação do cotovelo de 0,00 mm e distância de até 80,86 mm entre o cotovelo e o alvo. O ombro fixo no peito determinava quais posições o cotovelo podia alcançar com o pulso fixado.

A sonda `DTpivot` registrou 1.582 amostras em jogo. O modelo em que a clavícula pode girar livremente exigiu até 94 graus de rotação em relação à pose inicial. O IK experimental limita o giro a 30 graus, conserva os comprimentos da clavícula, do braço e do antebraço e preserva o alcance do pulso. O cotovelo usa o resultado mais próximo do alvo para o ombro calculado. A mesma restrição vale em todos os movimentos.

A repetição local conseguiu reproduzir o IK anterior em 1.577 amostras. No conjunto de 91 amostras em baixa velocidade com o pulso direito mais de 20 cm atrás do eixo do personagem, o desvio mediano do cotovelo caiu de 17,80 para 9,34 cm. O desvio mediano do pulso caiu de 4,83 cm para menos de 0,01 cm. Nos 51 quadros de pulo, o desvio mediano do cotovelo caiu de 7,07 para 0,01 cm. Em cinco amostras do conjunto completo, o desvio do cotovelo aumentou mais de 1 mm. A repetição preservou o alcance do pulso em todas as amostras comparáveis.

No ensaio com 120 poses do esqueleto de 596 ossos, o giro máximo foi de 30 graus e o erro de comprimento da clavícula ficou abaixo de 0,001 mm. A avaliação conservou os 116 pares espelhados e os canais originais do lado direito e dos ossos centrais.

O `DTarm` usa `mode=ik_clavicle`. O campo `peakClavicleTurnDeg` mede a rotação desde a pose espelhada pelo peito. As medidas do pulso e do cotovelo continuam no mesmo registro. A validação visual fica para a próxima partida.

### Plano de espelhamento na frente do tórax

O jogador observou deformações no trecho entre ombro e cotovelo, inclusive ao agachar, e mostrou a ES9 esquerda apontando para o lado durante a mira. Na sessão com `mode=ik_clavicle`, o `DTarm` confirmou a aplicação da solução nas articulações, com desvios do alvo do cotovelo durante o movimento. A checagem dos ossos descreve a pose calculada. O resultado na malha depende do teste visual.

A sonda `DTtorso` registrou 886 amostras completas. Nas amostras de mira, a troca do eixo do personagem pelo plano do tórax deslocou o alvo do pulso em 58,4 cm na mediana e reorientou a referência do antebraço em 90,1 graus. Nas amostras de pose baixa, a direção prevista mudou 24,2 graus e o alvo do pulso mudou 26,0 cm na mediana. Essas medidas comparam os alvos calculados a partir da pose direita registrada.

O plano passa pelo esterno e acompanha a linha central das costelas. O IK usa esse plano para ombro, cotovelo, pulso e empunhadura em todos os movimentos. O ombro continua ligado à clavícula, e as rotações do braço e do antebraço partem da mesma pose direita espelhada. O limite de 30 graus da clavícula e a prioridade do pulso permanecem no cálculo. O complemento preserva os canais da direita e dos ossos centrais.

Os testes locais passaram em 120 poses do esqueleto de 596 ossos, com os 116 pares ativos. Na reconstrução em coordenadas do personagem, os desvios de aplicação do pulso e do cotovelo ficaram abaixo de 0,002 mm em relação aos pontos resolvidos. O `DTarm` usa `mode=ik_torso`. `torsoFallback` conta as avaliações que recorreram ao plano básico do peito por falta de referências válidas. A captura do F3 identifica o plano com `plane=torso anchor=sternum`. A deformação da malha e a orientação visual das duas ES9 ainda precisam de confirmação em jogo.

### Espelhamento nas etapas de pose e roupa

O complemento C++ aplica a pose antes da avaliação normal e rápida, depois da árvore de animação e antes e depois da simulação de roupa. Cada etapa lê a direita no próprio buffer e reflete as transformações do braço e dos auxiliares correspondentes nas bases do esqueleto. A reflexão direta mantém os canais da direita e do tronco. Canal ausente ou compartilhado fica com o valor do jogo.

O `DTpasses` registra as aplicações por etapa, os canais ignorados e os buffers rejeitados. A avaliação rápida só aparece quando o motor escolhe esse caminho. No teste em jogo, compare a região entre a clavícula e o cotovelo ao agachar e ao esconder a ES9 atrás do corpo.

### Comparação com o filtro do CopHolster

O teste em jogo confirmou 115 rotações por avaliação normal, 23 por passagem da árvore de animação e aplicações antes e depois da simulação de roupa. O motor não usou a avaliação rápida nessa sessão. O jogador ainda observou movimento extra no braço esquerdo.

O CopHolster 0.7.5 usa `rightarm_nospine_filter` e os campos de tarefa `0x31/1` para manter a mão no coldre enquanto o personagem caminha. O teste na ES9 usou a mesma configuração com `leftarm_nospine_filter` e o clipe `idle` de um dicionário com 19 trilhas da esquerda. O clipe completou ciclos com a personagem em movimento e o espelhamento suspenso. [CopHolster 0.7.5](https://github.com/dutchxarms/GTA6-Copholster/releases/tag/gtaholster).

O jogador observou que a esquerda ficou presa a uma pose e que a empunhadura direita perdeu a pose correta. A tarefa foi encerrada e o script anterior foi recarregado na sessão. O `DTpasses` confirmou a volta do espelhamento direto. Os movimentos extras ficaram para revisões individuais.

### Reserva da mão esquerda para a ES9

A partida registrou a segunda ES9 espelhada com a consulta de encaixe esquerdo vazia. Durante a coleta da bolsa, a contagem nativa passou de zero para um antes que o modelo aparecesse à esquerda. O mod liberou a segunda ES9 e a arma direita continuou equipada. A tarefa de interação usada pela maçã ficou inativa durante essa coleta.

O complemento sinaliza a reserva na consulta booleana do encaixe esquerdo enquanto a dupla de ES9 está selecionada e a segunda pistola continua anexada. Uma bolsa ou outro objeto real tem prioridade. A reserva expira quando o sinal cessa e não adiciona objetos ao sistema de carga nem ao save. O `DThand` conta as consultas ao encaixe e quantas receberam a reserva do mod. Falta verificar se as rotinas de mira, recarga e porte de arma usam essa consulta.

Na primeira partida desta versão, o VISE recusou o complemento inteiro com `not_supported`. A assinatura da função que valida o buffer de pose tinha um byte incorreto. A correção foi conferida contra a imagem do jogo e o registro da consulta de mão passou a ser opcional na inicialização. O log também mostrou o caminho do script durante a coleta da bolsa, com liberação da cópia e retorno do encaixe após a contagem de carga voltar a zero. Essa partida não chegou a executar a reserva nativa.

### Retomada da ES9 depois de usar a mão esquerda

Com uma maçã na esquerda, a interação e o retorno da dupla funcionaram no teste em jogo. Com duas bolsas, o log registrou a contagem de carga cair de 2 para 1 quando a bolsa da mão saiu. A dupla só foi retomada ao chegar a 0. Depois de guardar as bolsas, o log mostrou a pistola vinculada à personagem e o espelhamento ativo, mas a ES9 esquerda continuou invisível na tela. O jogador também precisou alternar para a ES9 comum em alguns saques da dupla.

O script usa a ocupação real da mão e a tarefa de interação para liberar e retomar a dupla. Um aumento no contador de carga dá à coleta tempo para anexar o objeto. Uma bolsa que permanece nas costas permite retomar a dupla assim que a mão está livre. O script força a atualização da visibilidade no ponto da ES9 parceira ao encaixar a arma e verifica novamente após a transição do jogo. O log `left ES9 visibility` registra o motivo, o ponto, a visibilidade e a opacidade.

Os testes locais cobrem a maçã, largar a bolsa da mão mantendo a das costas, guardar as duas e recuperar a ES9 invisível no primeiro saque, inclusive quando o jogo oculta a entidade após o encaixe. A confirmação visual da versão corrigida fica para o próximo teste em jogo.

### Interações de carga e visibilidade do coldre

A comparação em jogo confirmou que a bolsa nas costas permite retomar o espelhamento quando a mão fica livre. Ao guardar a bolsa das costas, a tarefa nativa `0x00D` começou 1,47 s antes de a contagem cair para zero e terminou 1,60 s depois. O script agora cede à tarefa até seu término. O jogador confirmou que o braço deixa de espelhar durante as interações com as bolsas e ao abrir o porta-malas sem bolsas, com retorno da dupla quando a animação termina.

No primeiro saque, a verificação do modelo da ES9 armazenada também atrasava a sincronização das peças da direita. O script passou a sincronizar as peças antes dessa verificação, com tentativas limitadas. Na partida, três componentes do conjunto ainda não foram confirmados (`D9E83DC4`, `798CF3EB` e `5987EB56`).

A ES9 esquerda ficou a cerca de 103 mm do pulso, com opacidade 255 e visibilidade de script ativa, enquanto a visibilidade efetiva continuou desativada. Atualizar o encaixe ou o componente de aparência por Luau não recuperou o primeiro saque. Selecionar a ES9 comum e voltar à dupla recuperou a visibilidade. O novo complemento C++ consulta a condição de visibilidade do coldre e libera apenas essa condição quando ela é a única bloqueando a ES9 esquerda. A recuperação no primeiro saque requer confirmação em jogo.

### Parceira dinâmica para a dupla de curtas

Na partida seguinte, o `DTdisplay` confirmou a visibilidade da ES9 no primeiro saque. A imagem do jogador mostra o mesmo acabamento visível nas duas mãos. A leitura dos três componentes continuou inconclusiva. Ao alternar da dupla para a ES9 comum, o jogador observou que a pistola do jogo ficava invisível. O log mostrou a seleção da ES9 enquanto a arma ainda passava do coldre para a mão principal.

O mod mantém uma entrada no armeiro e usa a definição da curta do outro slot ao construir o objeto da dupla. O espelhamento só começa depois de verificar o tipo e o modelo das duas armas. A troca para a arma comum devolve o mesmo objeto ao jogo e confere sua visibilidade quando chega à mão. O `DTpartner` registra a definição usada na construção e as personalizações confirmadas. Os testes simulados incluem a ES9, a K17, o Duke Mustang .357 e a Type 9, a troca de slot, a espera pelo modelo correspondente e a recuperação da arma comum. A construção e a empunhadura das novas duplas ainda precisam de validação visual em jogo.

Na primeira partida com a opção dinâmica, o `DTpartner` reconheceu a Wortham W‑10 e a Duke Mustang .357, mas registrou `definition=unavailable` para ambas. A verificação de modelo impediu o espelhamento quando o jogo sacou a ES9 padrão. Uma leitura da partida local confirmou que o índice de configurações consultado tinha 825 entradas e não continha as armas testadas. O índice usado para equipar tinha 170 entradas e continha a W‑10, a Duke Mustang, a K17, a Type 9, a ES9 e o próprio item Dual Wield.

O complemento agora usa a busca do jogo nesse índice e troca, em memória, o campo de especificação da entrada Dual Wield pela especificação da parceira. A entrada conserva sua identidade e volta à especificação original ao perder a parceira ou ao desativar o mod. O log registra `inventory spec assigned` quando a troca do campo passa. O saque e a empunhadura das outras curtas continuam pendentes de confirmação em jogo.

O teste seguinte confirmou que o jogo pode guardar e sacar o mesmo objeto Dual Wield mesmo após a troca da especificação. Seu modelo anterior continuou visível. A consulta de tipo de munição acompanhou a especificação da parceira durante o teste, inclusive com as curtas `5875B5DC`, `817F229B` e `63701876`. A leitura confirma o tipo consultado pelo motor. A capacidade, as barras da roda e o comportamento ao disparar ainda precisam de confirmação.

Com uma única curta disponível, o script prepara a especificação enquanto o Dual Wield ainda está no armeiro. A recriação manual do objeto confirmou modelo e tipo de munição iguais com a Wortham W-10 (`241C85A2`) e a curta `A96D4140`, com encaixe e visibilidade da esquerda registrados. Alguns objetos ainda foram criados com o modelo da ES9 durante as trocas rápidas. A consulta de reativação por GUID não aceitou o Dual Wield no coldre. Os novos registros `DTrefresh` observam a atribuição do coldre e a construção do descritor do item para localizar a atualização automática.

O `DTrefresh` registrou a criação com a especificação da ES9 antes da detecção da parceira. Também registrou a criação com a especificação da DSG (`3B209582`) e os dois modelos correspondentes. Depois de colocar a W-10 no outro slot, o Dual Wield reutilizou o objeto da DSG. A consulta de equipamento genérica do inventário não identificou o Dual Wield no coldre como equipado, portanto a sonda não solicitou uma transação de inventário.

A versão seguinte solicita a criação de um objeto de arma pelo GUID do Dual Wield quando detecta modelos diferentes. Antes de associar o resultado ao slot, verifica a parceira atual, a personagem, o modelo criado e o GUID do item. A simulação cobre o pedido de atualização enquanto o modelo está incorreto e sua interrupção quando há correspondência. A criação assíncrona, o encaixe, os componentes personalizados e a interface da roda ainda precisam ser verificados em jogo.

No teste mantendo o Dual Wield equipado no armeiro, a troca da parceira para `A96D4140` atualizou a especificação e disparou uma exceção antes de registrar o pedido de criação em `DTrefresh`. O código passava o endereço do GUID onde a fábrica lê o valor e invertia os argumentos da conclusão e da verificação de carregamento. A correção usa o GUID por valor e a ordem esperada pelo jogo. A compilação e os testes locais passaram. O teste em jogo deve confirmar `rebuilding`, `replaced` e o saque da nova dupla com o Dual Wield no mesmo slot.
