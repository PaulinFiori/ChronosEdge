# AGENTS.md — Chronos Edge (Unreal Engine 5.9)

Instruções obrigatórias para qualquer agente de IA (Antigravity, Devin, Codex, Cursor, Claude Code, etc.) atuando neste repositório.

---

## 1. Fonte Única de Verdade (Game Design)

Antes de propor, implementar ou balancear qualquer mecânica, leia **[Docs/gdd_chronos_edge.md](Docs/gdd_chronos_edge.md)**.  
**Nunca invente números de balanceamento** se eles já estiverem definidos no GDD.

### Resumo das Regras Críticas do GDD (Referência: 60 FPS)
* **Janelas de Timing:**
  * *Parry* Perfeito: `8 frames` (~133 ms), sempre medido em **tempo real do jogador** (mesmo durante *Chronos*).
  * Esquiva Perfeita: `10 frames` (~166 ms).
  * Encadeamento de Combo: `18 frames` (~300 ms) → `+15%` de dano e gera *Chronos*.
* **Sistema *Chronos*:**
  * Implementado via **`CustomTimeDilation`** por ator (`0.3` em inimigos/projéteis/perigos, `1.0` no *Character* do jogador).
  * Barra `0–100`; limiar mínimo de ativação: `50` (sem custo de entrada); dreno: `20 pts/s`; **ganho de barra = `0` enquanto ativo**.
  * Recarga fora do *Chronos*: golpe leve na janela `+4`, finalização `+10`, esquiva perfeita `+15`, *parry* perfeito `+25`.
* **Stamina:** regeneração `28/s` após `0,6s` sem gasto. Golpe leve `0`, carregado `30`, esquiva chão `20`, dash aéreo `25` (1 por salto, resetado ao acertar o gancho), gancho `15` (`18 m`, cooldown `2,0s`).
* **Troca de Armas:** `2 slots`, cooldown `1,5s`, **mantém a etapa atual do combo** (sem resetar nem estender infinitamente).
* **Fusão de Armas:** custa `2 Núcleos de Arma`; **não** apaga as armas base (a arma fundida coexiste no inventário).
* **Escopo da Vertical Slice (MVP):** 1 bioma (*Distrito Suspenso*), 1 arquétipo (*Equilibrado*), 2 armas base (*Katana*, *Martelo*) + 1 fusão (*Alabarda*), 3 cristais (Azul/Branco/Vermelho), 3 inimigos comuns (*Drone*, *Atirador*, *Espadachim*) + 1 chefe (3 fases em `66%` e `33%` de HP).
  * **Mantenha o foco no MVP:** não implemente outros biomas/arquétipos/fusões fora da *Vertical Slice* a menos que solicitado explicitamente.

---

## Estado Atual (23/12/2026)

* **UI em UMG:** `WBP_HUD_Combat` (com o texto `CombatFeedbackText`), `WBP_PauseMenu`, `WBP_DeathScreen`, `WBP_EnemyOverhead`. O `AChronosDebugHUD` cobre o que não tem widget.
* **Inimigos:** Espadachim (`BP_EnemyDummy`), Atirador (`AChronosEnemyRanged`), Drone Aéreo (`AChronosEnemyDrone`). Lock-on em alvo aéreo afasta o `SpringArm`. Chefe ainda não existe.
* **Armas:** `UChronosWeaponComponent` (2 slots, troca em `Q` ou botão lateral do mouse) com `DA_Weapon_Katana` e `DA_Weapon_Martelo` no `HandGrip_R`. Todos os golpes das duas armas usam o golpe de cima para baixo (`AM_Player_Attack_Light` e `AM_Player_Hammer_Heavy`).
* **Jogador:** malha do Tripo com esqueleto Mixamo em `Content/ChronosEdge/Characters/Player/` (`SKM_Player`, `ABP_Player`, agachar incluído). As animações do Manny foram adaptadas em `Animations/Retarget/`.
* **Espadachim:** malha Mixamo com `ABP_Enemy`, katana e montages de golpe, dano, stagger e morte em `Content/ChronosEdge/Characters/Enemy/`.
* **Cristais:** `UChronosCrystalComponent` no jogador e `DA_Crystal_*` (`Combat/Crystals/`). Nenhum começa equipado (Forjas ainda não existem). O Vermelho só age em inimigos com `bHasShield`, e nenhum tem.
* **Game feel:** tremor de câmera procedural, golpe pesado (segurar o botão esquerdo) com Postura e finalizador, *hit flash* (`M_ChronosHitFlash`), VFX (`NS_HitImpact`, `NS_ParrySpark`), sons placeholder (incluindo `DodgeSound`), dash direcional. A Esquiva Perfeita vale na origem do dash, onde fica o rastro visual (`AChronosAfterimage`, `M_ChronosAfterimage`), destacado em dourado quando ela acontece.
* **Decisão:** o jogo final **não** terá foco em loop de arena fechada/ondas. Não propor nem implementar esse loop.

---

## 2. Ambiente e Stack Técnica

* **Engine:** Unreal Engine `5.9` (`ChronosEdge.uproject`)
* **Plugins ativos:** `Niagara`, `GameplayStateTree`, `ControlRig`, `FullBodyIK`, `ModelingToolsEditorMode` (apenas Editor). `Enhanced Input` é o padrão de controles — não usar o sistema legado.
* **Linguagem / Arquitetura:**
  * Lógica de jogo em **C++** (`Source/ChronosEdge/`), com `UPROPERTY`/`UFUNCTION` para Blueprints, animação, VFX e UI. Valores de balanceamento ficam em `UPROPERTY` editáveis, com os padrões do GDD.
  * Responsabilidades separadas em componentes: `UChronosCombatComponent` (HP, stamina, janelas, dash), `UChronosComponent`, `UChronosLockOnComponent`, `UGrappleComponent`, `UChronosFeedbackComponent`.
  * Detalhes em **[Docs/ue5_architecture.md](Docs/ue5_architecture.md)**.
* **Build (Linux):** com o Editor fechado, usar `-NoUBA`. Comandos em `Docs/ue5_architecture.md`, seção 9.
* **Testes:** 80 testes de automação (`Source/ChronosEdge/Tests/`, filtro `ChronosEdge`). Devem passar antes de commitar.

---

## 3. Convenções de Nomenclatura e Pastas (`Content/`)

Mantenha novos assets do jogo organizados sob `Content/ChronosEdge/` (sem misturar com pastas de template como `Content/ThirdPerson/` ou `Content/LevelPrototyping/`; a exceção atual é o `BP_ThirdPersonCharacter`, que segue no template). Criar `Input/` se surgirem assets `IA_`/`IMC_`:

```text
Content/ChronosEdge/
├── Core/          # GameMode, GameInstance, PlayerController, Interfaces, Structs/Enums
├── Character/     # Jogador e pontos de gancho
├── Enemies/       # Blueprints de inimigos e chefe
├── Combat/        # Dados de combate, armas
├── UI/            # WBP_* (HUD, menus)
├── Materials/     # M_*, MI_*
├── Maps/          # L_* (arena de teste e trechos jogáveis)
├── Audio/         # SFX_*, BGM_*
└── VFX/           # NS_* (Niagara Systems)
```

### Prefixos Padrão UE5
| Tipo | Prefixo | Exemplo |
| :--- | :--- | :--- |
| Blueprint / Actor / Character | `BP_` | `BP_ChronosCharacter`, `BP_Enemy_Swordsman` |
| Actor Component | `AC_` | `AC_ChronosComponent`, `AC_GrappleComponent` |
| Blueprint Interface | `BPI_` | `BPI_Damageable`, `BPI_GrappleTarget` |
| Widget Blueprint (UI) | `WBP_` | `WBP_HUD_Combat` |
| Data Asset / Data Table | `DA_` / `DT_` | `DA_Weapon_Katana`, `DT_EnemyStats` |
| Enum / Struct | `E_` / `F_` (ou `S_`) | `E_CombatState`, `S_WeaponData` |
| Input Action / Mapping Context | `IA_` / `IMC_` | `IA_Parry`, `IMC_ChronosCombat` |
| Anim Blueprint / Montage | `ABP_` / `AM_` | `ABP_Player`, `AM_Katana_Light01` |
| StateTree | `ST_` | `ST_Enemy_Swordsman` |
| Material / Instance | `M_` / `MI_` | `M_VFX_Afterimage`, `MI_Arena_Metal` |
| Niagara System | `NS_` | `NS_ParrySpark` |
| Level / Map | `LVL_` | `LVL_DistritoSuspenso_Greybox` |

---

## 4. Regras de Git e Assets Binários

* **Nunca** commitar `Binaries/`, `Build/`, `DerivedDataCache/`, `Intermediate/`, `Saved/` ou arquivos temporários (já protegidos no `.gitignore`).
* **Atenção ao limite do GitHub (100 MB por arquivo):** se novos `.uasset` / `.umap` se aproximarem de `50 MB+`, avise o usuário para ativar **Git LFS** antes de commitar.
* **Evite conflitos em binários:** `.uasset` e `.umap` não fazem merge textual; faça commits pequenos, frequentes e com escopo claro (`feat:`, `fix:`, `chore:`, `docs:`).
* **Comunicação:** responda sempre em **português (PT-BR)**, de forma objetiva e prática.
