# Chronos Edge

> Jogo de ação 3D em terceira pessoa com mobilidade vertical, combate preciso (*parry* / esquiva / manipulação temporal *Chronos*) e fusão de armas, desenvolvido na **Unreal Engine 5.9**.

📄 **Documentação principal de design:** [Docs/gdd_chronos_edge.md](Docs/gdd_chronos_edge.md)  
🤖 **Guia para agentes de IA:** [AGENTS.md](AGENTS.md)

---

## Visão Geral

* **Engine:** Unreal Engine `5.9` (Template *Third Person* + *Enhanced Input*)
* **Plugins habilitados:** `Niagara`, `GameplayStateTree`, `ControlRig`, `FullBodyIK`, `ModelingToolsEditorMode`
* **Plataforma alvo:** PC (Windows / Linux / Steam Deck)
* **Referências:** *Kingdom Hearts Birth by Sleep*, *Katana ZERO*, *Sekiro*, *Devil May Cry*

### Pilares & Core Loop
```text
Exploração Vertical → Combate (Parry / Esquiva / Chronos) → Drops (Núcleos e Cristais)
        ↑                                                               ↓
  Novo Bioma / Chefe  ←──  Build, Fusão e Save (Forja)  ←──  Checkpoints do Setor
```

1. **Agressividade Recompensada:** Carregue a barra *Chronos* com *parries* perfeitos, esquivas perfeitas e combos cadenciados.
2. **Mobilidade Vertical Fluida:** Gancho (*Grapple*) + *dash* aéreo (resetado ao acertar o gancho) para arenas tridimensionais.
3. **Arsenal Transformável:** Fusão de armas base (*Katana*, *Martelo*, *Nunchaku*) gerando novas armas que coexistem no inventário sem substituir as originais.

---

## Escopo Atual — Vertical Slice (MVP)

* **Bioma:** 1 (*Distrito Suspenso* — arena vertical de teste)
* **Arquétipo:** 1 (*Equilibrado*)
* **Arsenal:** *Katana*, *Martelo* + fusão *Alabarda* (2 slots de combate)
* **Cristais:** 1 de cada eixo (*Temporal/Azul*, *Cinético/Branco*, *Ruptura/Vermelho*)
* **Inimigos:** Espadachim, Atirador, Drone Aéreo e 1 Chefe de Fase (3 fases: `100% → 66% → 33%`)

---

## Estrutura do Projeto

```text
ChronosEdge/
├── ChronosEdge.uproject   # Definição do projeto UE 5.9 e plugins
├── Config/                # Configurações da engine, input e jogo (.ini)
├── Content/               # Assets, mapas, Blueprints, animações e inputs
├── Docs/
│   ├── gdd_chronos_edge.md   # Game Design Document (fonte única de verdade)
│   ├── ue5_architecture.md   # Arquitetura atual, controles, build e testes
│   └── combat_data_specs.md  # Dados de armas (planejado)
├── Source/                # Lógica do jogo em C++
├── AGENTS.md              # Regras e contexto para agentes de IA
├── CLAUDE.md              # Referência para agentes que leem CLAUDE.md
└── .gitignore             # Ignora Binaries/, Intermediate/, Saved/, DDC
```

---

## Como Abrir em Outro PC

### Pré-requisitos
* **Unreal Engine 5.9**
* **Git**

### Passos
1. Clone o repositório:
   ```bash
   git clone git@github.com:PaulinFiori/ChronosEdge.git
   ```
2. Abra o arquivo `ChronosEdge.uproject` com a **Unreal Engine 5.9**.
   * Na primeira abertura, a engine recria automaticamente `Intermediate/`, `Saved/` e `DerivedDataCache/` e compila os shaders.
3. **Controle de Revisão (Git) no Editor:**
   * Já suportado nativamente via plugin `GitSourceControl`.
   * No Linux, caso queira habilitar direto via arquivo sem abrir o modal, crie `Saved/Config/LinuxEditor/SourceControlSettings.ini`:
     ```ini
     [SourceControl.SourceControlSettings]
     Provider=Git

     [GitSourceControl.GitSourceControlSettings]
     BinaryPath=/usr/bin/git
     UsingGitLfsLocking=False
     LfsUserName=
     ```

### Fluxo diário com Git
```bash
# Antes de abrir o projeto
git pull

# Depois de salvar no Unreal Editor
git status
git add -A
git commit -m "feat: descreva a alteração"
git push
```
