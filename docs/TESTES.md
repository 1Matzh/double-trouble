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

## Próxima etapa após a publicação

Priorizar o espelhamento do braço direito no esquerdo com a ES9. Verificar ombro, cotovelo, punho e dedos em repouso, ao mirar, ao soltar a mira e ao agachar. Conferir se uma ação que ocupa a mão esquerda interrompe a pose e se a dupla retorna ao liberar a mão. Manter a animação normal ao selecionar apenas a ES9. As correções da tabela ficam para uma etapa posterior.
