# Registro de testes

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
