# Chronos Edge — Game Design Document (GDD) v2.2

## 1. Visão Geral
* **Título:** Chronos Edge
* **Gênero:** Ação 3D em terceira pessoa com progressão de build e mobilidade vertical
* **Plataforma Alvo (Inicial):** PC (Steam — Windows / Linux / Steam Deck)
* **Engine:** **Unreal Engine 5** (Template *Third Person* + *Enhanced Input*)
* **Referências Principais:** *Kingdom Hearts Birth by Sleep* (fusão e domínio de habilidades), *Katana ZERO* (letalidade, ritmo rápido e manipulação de tempo), *Sekiro* / *Devil May Cry* (parry e troca tática em combate)
* **Direção de Arte e Tom:** Mundo pós-colapso estilizado de alto contraste, com silhuetas claras e leitura imediata de telegrafia. Uma civilização tecnológica antiga entrou em ruptura temporal, fundindo estruturas metálicas e drones com natureza exuberante e anomalias climáticas.

### Core Loop
```text
Exploração Vertical → Combate (Parry / Esquiva / Chronos) → Drops (Núcleos e Cristais)
        ↑                                                               ↓
  Novo Bioma / Chefe  ←──  Build, Fusão e Save (Forja)  ←──  Checkpoints do Setor
```

---

## 2. Pilares de Design
1. **Agressividade Recompensada:** O jogador carrega o *Chronos* através de precisão (*parry*, esquiva perfeita e golpes encadeados no tempo certo).
2. **Mobilidade Vertical Fluida:** O **gancho** e o **dash aéreo** eliminam barreiras horizontais e transformam arenas em espaços tridimensionais.
3. **Arsenal Transformável:** Armas não são apenas estatísticas; fundir duas armas combina propriedades físicas (alcance, peso e física de golpe).

---

## 3. Glossário de Combate (Fonte Única)
* **Postura:** Barra de equilíbrio do inimigo. Quando zerada, provoca **Stagger**.
* **Stagger:** Estado curto de atordoamento em que o inimigo fica vulnerável a combos ou à finalização (no caso de chefes).
* **Armadura:** Redução percentual de dano recebido (quebrada/ignorada por golpes pesados ou eixo de *Ruptura*).
* **Escudo:** Bloqueio frontal que repele ataques leves.

---

## 4. Sistema de Combate, Controles e Câmera

### 4.1. Janelas de Timing (Referência: 60 FPS)
| Ação | Janela Base | Regra e Feedback |
| :--- | :---: | :--- |
| **Parry Perfeito** | `8 frames` (~133 ms) | Medida sempre em **tempo real do jogador** (mesmo sob Chronos). Hit stop curto, faísca azul, áudio metálico agudo. |
| **Esquiva Perfeita** | `10 frames` (~166 ms) | Rastro residual (*afterimage*), pulso sonoro grave. |
| **Encadeamento de Combo** | `18 frames` (~300 ms) | **Dentro da janela:** +15% dano e gera Chronos. **Fora da janela:** o ataque ainda sai, mas sem bônus e sem gerar Chronos. |

### 4.2. Sistema Chronos (Anti-Bola de Neve)
* **Arquitetura na UE5:** Implementado via **`CustomTimeDilation`** por ator (`0.3` em inimigos/projéteis e `1.0` no *Character* do jogador).
* **Barra Total:** `100 pontos`.
* **Regra de Ativação:** Limiar mínimo de **`50 pontos`** para ligar (sem custo instantâneo de entrada). Pode ser ligado e desligado manualmente.
* **Dreno durante o efeito:** **`20 pontos/segundo`** (dura de `2,5s` no limiar mínimo até `5,0s` com barra cheia).
* **Efeito:** Desacelera inimigos, projéteis e perigos ambientais em **70%**, enquanto o jogador mantém **100%** da velocidade de movimento e ataque.
* **Trava de Equilíbrio:** Enquanto o Chronos está ativo, **ganho de barra = 0**. A recarga só retorna após desativar ou zerar a barra.

**Recarga (fora do Chronos):**
* Golpe leve conectado **dentro da janela de combo**: `+4 pontos`
* Finalização de inimigo: `+10 pontos`
* Esquiva perfeita: `+15 pontos`
* *Parry* perfeito: `+25 pontos`

### 4.3. Mobilidade, Câmera e Lock-on
* **Gancho (Grapple):** Tração instantânea até pontos de ancoragem ou direto em inimigos (aéreos ou no chão). Acertar o gancho **reseta o *dash* aéreo**, permitindo encadear combate vertical.
* **Câmera Vertical / Lock-on (UE5):** `SpringArm` com ajuste automático de distância e *pitch* ao travar em alvos aéreos ou usar o gancho, evitando que o chão ou passarelas bloqueiem a visão.

### 4.4. Troca de Armas e Anti-Spam
* **Slots em Combate:** **`2 slots`** equipados (troca instantânea via botão dedicado, sem pausar).
* **Cooldown de Troca:** **`1,5 segundo`** entre trocas em combate.
* **Interação com Combo:** Trocar de arma **mantém a etapa atual do combo** (não reseta nem estende infinitamente).

---

## 5. Arquétipos e Tabela Única de Balanceamento

### 5.1. Arquétipos (Escolha Inicial)
Para alterar o arquétipo depois da criação, é necessário consumir um item raro (**Núcleo de Ressonância**) na Forja.

| Arquétipo | HP Base | Stamina | Dano Base | Velocidade | Ganho de Chronos | Identidade / Passiva |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **Ágil** | `80` | `150` | `0.90x` | `1.20x` | `1.25x` | Foco em esquiva, mobilidade e recarga rápida de *Chronos*. |
| **Equilibrado** | `100` | `100` | `1.00x` | `1.00x` | `1.00x` | Bônus de `+20%` de dano no primeiro golpe após trocar de arma. |
| **Pesado** | `140` | `80` | `1.25x` | `0.85x` | `0.85x` | Alta resistência a interrupção durante ataques e quebra de Armadura facilitada. |

### 5.2. Custos de Ação e Regeneração de Stamina (Fonte Única)
* **Regeneração de Stamina:** `28/segundo` (após pausa de `0,6s` sem consumir stamina).

| Ação / Recurso | Custo | Alcance / Cooldown / Efeito |
| :--- | :---: | :--- |
| Golpe Leve | `0 Stamina` | Dano base: `12–18` |
| Golpe Carregado / Quebra | `30 Stamina` | Dano base: `35–45` (alto dano de Postura e Armadura) |
| Esquiva no Chão | `20 Stamina` | Janela perfeita de `10 frames` |
| Dash Aéreo | `25 Stamina` | `1 dash` por salto (resetado ao acertar o gancho) |
| Gancho (Grapple) | `15 Stamina` | Alcance: `18 m` \| Cooldown: `2,0 s` |

### 5.3. HP de Inimigos e TTK Alvo (Referência: Arquétipo Equilibrado)
| Inimigo | HP | Dano por Golpe | TTK Alvo |
| :--- | :---: | :---: | :---: |
| **Drone Aéreo** | `60` | `12` | `2–3 s` |
| **Atirador** | `80` | `15` | `3–4 s` |
| **Espadachim (Corpo a Corpo)** | `120` | `20` | `5–8 s` |
| **Chefe de Fase (Vertical Slice)** | `900` | `28–38` | `2,5–4 min` |

---

## 6. Arsenal, Fusão e Cristais

### 6.1. Regras de Fusão
* **Custo de Fusão:** `2 Núcleos de Arma` (Cristais **não** são consumidos na fusão).
* **Armas Base e Slots:** Na Forja, a arma fundida **passa a coexistir no inventário como uma opção equipável** sem apagar as armas base — garantindo que os 2 slots de combate continuem funcionais mesmo com apenas 2 armas base na *Vertical Slice*.
* **Armas Base:** Katana (rápida/corte), Martelo (pesado/impacto), Nunchaku (multi-hit/controle).
* **Fusões (Tier 1) e Passivas:**
  * **Katana + Martelo = Alabarda:** Longo alcance e alto impacto. *(Passiva: +15% dano de Postura no último golpe do combo).*
  * **Katana + Nunchaku = Lâminas Duplas:** Sequência de cortes rápidos. *(Passiva: +10% velocidade de ataque após esquiva perfeita por 3s).*
  * **Martelo + Nunchaku = Mangual Pesado:** Ataques em área e *stagger*. *(Passiva: ondas de impacto ao acertar inimigos com Armadura).*

### 6.2. Maestria e Cristais
* **Maestria:** Atingir 100% (~15–20 min de uso) libera a passiva permanentemente. Limite de **`2 passivas`** equipadas simultâneas.
* **Cristais Modificadores:** Encaixáveis e removíveis livremente nas Forjas (sem serem destruídos).
  * **Temporal (Azul):** Aumenta duração do Chronos ou ganho de barra em *parry* perfeito.
  * **Cinético (Branco):** Adiciona +1 *dash* aéreo ou acelera a puxada do gancho.
  * **Ruptura (Vermelho):** Dano bônus contra Escudo ou explosão em área ao trocar de arma.

---

## 7. Mundo Semiaberto, Biomas e Forjas
> **Decisão registrada (22/12/2026):** o jogo final **não** terá foco em um loop de arena fechada ou ondas de inimigos. A arena atual serve só para testar o combate.

* **Checkpoints:** Pontos intermediários que salvam posição e restauram vida.
* **Forjas (Fim de Setor / Hub):** Zonas seguras para salvar, realizar fusões, trocar cristais e equipar passivas.

| Bioma | Papel / Ambiente | Desafio / Inimigos Principais |
| :--- | :--- | :--- |
| **Floresta Sussurrante** | Oásis calmo e Hub central | Exploração vertical tranquila e coleta de recursos. |
| **Distrito Suspenso** | Passarelas altas e abismos | Espadachins, atiradores e drones aéreos (**gancho + parry**). |
| **Cidadela Destruída** | Ruínas e plataformas móveis | Espadachins velozes e brutamontes com Armadura. |
| **Reator Subterrâneo** | Corredores estreitos e fechados | Enxames explosivos e unidades pesadas de curto alcance. |
| **Dunas de Escória** | Deserto vasto com **drones e pilares de ancoragem** | Batedores rápidos e inimigos camuflados. |
| **Picos de Vidro Glacial** | Terreno escorregadio e precipícios | Criaturas imunes a *stagger* (exige impacto pesado ou **Chronos**). |

---

## 8. Chefes
* **Fases (Slice / MVP):** **3 fases** com mudança de padrão em **`66%`** e **`33%`** de HP.
* **Arena Ativa:** Perigos de solo forçam o uso constante do gancho para plataformas elevadas.
* **Finalização (Chefes de Fase):** Ao quebrar a Postura no final da barra de vida, abre-se uma janela de **`3 segundos`** para executar um **golpe final contextual**. Se o jogador perder a janela, o chefe recupera **`50%` da Postura** e retorna ao padrão da fase atual.

---

## 9. Acessibilidade e Dificuldade
* **Assistência de Janela:** Amplia *parry* perfeito para `12 frames` e esquiva perfeita para `15 frames`.
* **Chronos Assistido:** Reduz a taxa de dreno de `20 pts/s` para `12 pts/s`.

---

## 10. Vertical Slice (MVP) e Critérios de Saída

### 10.1. Escopo da Slice
* **Bioma:** 1 (*Distrito Suspenso* — arena vertical de teste).
* **Arquétipo:** 1 (*Equilibrado*).
* **Arsenal:** 2 armas base (*Katana*, *Martelo*) + 1 fusão (*Alabarda* coexistindo nos slots).
* **Cristais:** 1 de cada eixo (Azul, Branco, Vermelho).
* **Inimigos:** 1 espadachim (corpo a corpo / *parry*), 1 atirador, 1 drone aéreo e 1 chefe de fase (3 fases).

### 10.2. Critérios de Saída (Para avançar de protótipo para produção)
1. **Legibilidade de Combate:** 5 testadores externos executam ao menos 1 *parry* perfeito nos primeiros 10 minutos sem tutorial em texto longo.
2. **Dificuldade do Chefe:** O chefe é derrotado entre `3` e `8` tentativas por jogadores familiarizados com jogos de ação.
3. **Fluidez Vertical:** O jogador consegue usar gancho + *dash* aéreo para atingir o drone e escapar de ataques de área sem a câmera perder o enquadramento.