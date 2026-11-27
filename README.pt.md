# Nightscout

> Os valores de glicose no ecrã podem chegar atrasados ou estar errados. Não tome decisões de tratamento com base neles: confirme no seu CGM ou medidor.

Um mosaico de glicose para o seu ecrã Tessera: a última leitura do seu site Nightscout, a seta de tendência, quanto
mudou e a idade. Num mosaico de duas células ou mais desenha também um gráfico da última 1, 3 ou 6 horas, com o seu
intervalo-alvo como uma faixa por trás da linha.

O valor ganha a cor do que significa: vermelho quando está baixo (abaixo de 80 mg/dL ou 4,4 mmol/L, a não ser que escolha outro limite) ou muito alto, laranja quando está alto, e a segunda
linha também o diz por palavras («Baixo», «Alto»). Se não chegar uma leitura nova durante algum tempo (15 minutos por
predefinição), o valor fica cinzento, a seta desaparece e a idade destaca-se.

## Configurar

1. No Home Assistant, adicione a integração **Nightscout** (Definições, Dispositivos e serviços, Adicionar integração)
   com o URL do seu site e, se o site a pedir, a chave de API. Ela cria um sensor **Blood Sugar** (`sensor.blood_sugar`).
2. Opcional: para ler mmol/L, abra as definições desse sensor no Home Assistant e defina a unidade como mmol/L. Ou
   deixe-a e escolha a unidade no inspetor do mosaico (passo 5).
3. Adicione o plugin Nightscout a um ecrã no Tessera. O ecrã compila uma vez.
4. Em Disposição, coloque o mosaico **Glicose** do grupo Plugins da biblioteca e escolha o sensor **Blood Sugar**.
5. No inspetor, escolha até onde vai o gráfico, a unidade, o seu intervalo-alvo (em mg/dL ou mmol/L: um número abaixo
   de 30 é lido como mmol/L) e após quantos minutos uma leitura conta como antiga.

## Tamanhos

- **1x1**: o valor com a seta e, por baixo, a variação, a unidade e a idade, tanto quanto couber.
- **2x1 e mais largo**: a leitura à esquerda, o gráfico à direita.
- **1x2, 2x2 e maior**: a leitura em cima, o gráfico por baixo, com a duração e «Agora» sob o gráfico quando há espaço.

## Bom saber

- O plugin só lê o Home Assistant: o sensor Blood Sugar e as últimas horas do histórico do próprio Home Assistant (o
  gravador). Não fala com nenhum serviço da internet e não precisa de chave própria.
- A integração Nightscout do Home Assistant pede ao seu site a leitura mais recente a cada minuto. O gráfico vem do que
  o Home Assistant recebeu; se o seu site é preenchido com atraso (um envio de leituras em lotes), o gráfico é deslocado
  para que o último ponto fique na hora da própria leitura, e a idade no mosaico mostra o atraso.
- Defina **Antiga após** um pouco acima do atraso habitual do seu site, para que uma leitura com o atraso de sempre
  continue a cores.
- O Nightscout dá a variação em mg/dL; num mosaico em mmol/L ela é convertida (1 mmol/L são 18 mg/dL).
- O gráfico guarda até 160 pontos: o suficiente para 6 horas de leituras a cada 5 minutos. Com uma leitura por minuto,
  um gráfico longo mostra a parte mais recente.
- «Muito baixo» é abaixo de 54 mg/dL (3,0 mmol/L) e «Muito alto» acima de 250 mg/dL (13,9 mmol/L), as predefinições do
  Nightscout.
