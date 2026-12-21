# Chronos Edge — Guia Técnico de Arquitetura UE5 (Blueprint)

> Baseado no **[gdd_chronos_edge.md](gdd_chronos_edge.md) (v2.2)** para **Unreal Engine 5.9** (Template *Third Person* + *Enhanced Input* + *GameplayStateTree*).  
> Todos os novos assets devem ficar em `Content/ChronosEdge/`, sem alterar `Config/` ou `Content/ThirdPerson/`.

---

## 1. Convenção de Tempo Canônico (Milissegundos vs. Frames)

Todas as janelas de combate e timers **devem ser configurados em milissegundos/segundos (tempo real)** — nunca em contagem fixa de frames — para garantir comportamento idêntico a 30, 60, 120 ou 144 FPS e sob desaceleração temporal (*Chronos*):

| Sistema | Valor de Referência (60 FPS) | Valor Canônico (UE5) | Modo Acessibilidade |
| :--- | :---: | :---: | :---: |
| **Parry Perfeito (`ANS_ParryWindow`)** | `8 frames` | **`0.133 s`** (`133 ms`) | `0.200 s` (`12 frames`) |
| **Esquiva Perfeita (`ANS_DodgeWindow`)** | `10 frames` | **`0.166 s`** (`166 ms`) | `0.250 s` (`15 frames`) |
| **Encadeamento de Combo (`ANS_ComboWindow`)** | `18 frames` | **`0.300 s`** (`300 ms`) | — |
| **Cooldown de Troca de Arma** | — | **`1.500 s`** | — |
| **Cooldown do Gancho** | — | **`2.000 s`** | — |
| **Delay de Regeneração de Stamina** | — | **`0.600 s`** (`28.0 / s`) | — |

---

## 2. `AC_ChronosManager` (Actor Component)

* **Local:** `Content/ChronosEdge/Core/AC_ChronosManager` (ou anexado ao `BP_ChronosCharacter` / `BP_ChronosGameState`).
* **Objetivo:** Controlar a barra *Chronos* (`0–100`), aplicar `CustomTimeDilation = 0.3` em inimigos/projéteis/perigos mantendo o jogador a `1.0`, aplicar a trava anti-bola de neve e sincronizar atores spawnados durante o efeito.

### 2.1. Variáveis

| Nome | Tipo | Valor Padrão | Descrição |
| :--- | :--- | :---: | :--- |
| `ChronosMeter` | `Float` | `0.0` | Valor atual da barra (`0.0` a `100.0`). |
| `MaxChronos` | `Float` | `100.0` | Capacidade máxima da barra. |
| `MinActivationThreshold` | `Float` | `50.0` | Limiar mínimo para ligar (sem custo instantâneo). |
| `DrainRatePerSecond` | `Float` | `20.0` | Taxa de dreno/s (`12.0` no modo *Chronos Assistido*). |
| `EnemyTimeDilation` | `Float` | `0.3` | Dilatação aplicada a inimigos, projéteis e perigos. |
| `bIsChronosActive` | `Boolean` | `false` | Estado atual do modo *Chronos*. |
| `TrackedActors` | `Array<Actor>` | `[]` | Lista de atores afetados pela dilatação temporal. |

### 2.2. Event Dispatchers
* `OnChronosChanged(NewValue: Float, MaxValue: Float, bIsActive: Boolean)` — alimenta o HUD (`WBP_HUD_Combat`).
* `OnChronosStateChanged(bActivated: Boolean)` — dispara pós-processamento, VFX e áudio globais. *(A notificação por ator usa a interface `BPI_TimeAffected` com a função `OnTimeDilationChanged`, evitando colisão de nomes.)*

### 2.3. Funções & Fluxo de Nós Blueprint

#### A. `TryToggleChronos` (vinculado à `IA_Chronos` do *Enhanced Input*)
1. `Branch` em `bIsChronosActive`:
   * **True:** chamar `DeactivateChronos()`.
   * **False:** verificar `ChronosMeter >= MinActivationThreshold` (`50.0`) → se **True**, chamar `ActivateChronos()`.

#### B. `ActivateChronos`
1. `Set bIsChronosActive = true`.
2. `Set Custom Time Dilation` no `Get Owner` (Jogador) para **`1.0`**.
3. `For Each Loop` em `TrackedActors`:
   * `IsValid(Array Element)` → se **True**, invocar **`BPI_TimeAffected → OnTimeDilationChanged (Message)`** passando `bActive = true` e `TimeDilation = EnemyTimeDilation` (`0.3`).
4. `Call OnChronosStateChanged(true)` e `Call OnChronosChanged(ChronosMeter, MaxChronos, true)`.

#### C. `DeactivateChronos`
1. `Branch` em `bIsChronosActive` (se **False**, `Return`).
2. `Set bIsChronosActive = false`.
3. `For Each Loop` em `TrackedActors`:
   * `IsValid(Array Element)` → se **True**, invocar **`BPI_TimeAffected → OnTimeDilationChanged (Message)`** passando `bActive = false` e `TimeDilation = 1.0`.
4. `Call OnChronosStateChanged(false)` e `Call OnChronosChanged(ChronosMeter, MaxChronos, false)`.

#### D. `AddChronos(Amount: Float)` — **Trava Anti-Bola de Neve**
1. **`Branch` em `bIsChronosActive`:**
   * **True → `Return` imediato** (regra do GDD: ganho de barra = `0` enquanto o *Chronos* estiver ativo).
2. `Set ChronosMeter = Clamp(ChronosMeter + Amount, 0.0, MaxChronos)`.
3. `Call OnChronosChanged(ChronosMeter, MaxChronos, false)`.
4. *Valores de chamada conforme GDD:*
   * Golpe leve na janela de combo: `+4.0`
   * Finalização de inimigo: `+10.0`
   * Esquiva perfeita: `+15.0`
   * *Parry* perfeito: `+25.0`

#### E. `RegisterActor(TargetActor: Actor)` / `UnregisterActor(TargetActor: Actor)`
* **Em `RegisterActor` (chamar no `BeginPlay` de todo inimigo, projétil e armadilha que implemente `BPI_TimeAffected`):**
  1. `IsValid(TargetActor)` → se **False**, `Return`.
  2. `AddUnique(TrackedActors, TargetActor)`.
  3. `Branch` em `bIsChronosActive`:
     * **True:** invocar **`BPI_TimeAffected → OnTimeDilationChanged (Message)`** no `TargetActor` com `bActive = true` e `TimeDilation = EnemyTimeDilation` (`0.3`) — garante que projéteis/inimigos spawnados **durante** o efeito já nasçam desacelerados.
     * **False:** invocar **`BPI_TimeAffected → OnTimeDilationChanged (Message)`** no `TargetActor` com `bActive = false` e `TimeDilation = 1.0`.
  4. `Bind Event to OnDestroyed(TargetActor)` → chamar `UnregisterActor(TargetActor)` para evitar referências nulas.
* **Em `UnregisterActor`:**
  1. `Remove(TrackedActors, TargetActor)`.

#### F. `Event Tick(DeltaSeconds)`
1. `Branch` em `bIsChronosActive` → se **False**, `Return`.
2. `Set ChronosMeter = Clamp(ChronosMeter - (DrainRatePerSecond * DeltaSeconds), 0.0, MaxChronos)`.
   * *Nota:* Como `Get Owner` (jogador) permanece em `CustomTimeDilation = 1.0`, `DeltaSeconds` já representa tempo real.
3. `Call OnChronosChanged(ChronosMeter, MaxChronos, true)`.
4. `Branch` em `ChronosMeter <= 0.0` → se **True**, chamar `DeactivateChronos()`.

---

## 3. `AC_GrappleComponent` (Actor Component)

* **Local:** `Content/ChronosEdge/Character/AC_GrappleComponent` (anexado ao `BP_ChronosCharacter`).
* **Objetivo:** Detectar alvos válidos (`GrapplePoint` ou `Enemy`) até `18 m`, puxar o jogador com fluidez vertical, consumir `15 Stamina`, aplicar cooldown de `2.0 s` e **resetar `AirDashesRemaining`**.

### 3.1. Variáveis

| Nome | Tipo | Valor Padrão | Descrição |
| :--- | :--- | :---: | :--- |
| `GrappleRange` | `Float` | `1800.0` | Alcance máximo (`1800 cm = 18 m`). |
| `TraceRadius` | `Float` | `60.0` | Raio do `SphereTraceByChannel` para facilitar mira em movimento. |
| `StaminaCost` | `Float` | `15.0` | Custo de stamina ao disparar o gancho. |
| `GrappleCooldown` | `Float` | `2.0` | Cooldown em segundos. |
| `LaunchSpeed` | `Float` | `1650.0` | Velocidade base da tração no `LaunchCharacter`. |
| `VerticalLiftBonus` | `Float` | `280.0` | Impulso vertical extra em Z para superar bordas/plataformas. |
| `bIsOnCooldown` | `Boolean` | `false` | Bloqueia reuso durante o cooldown. |
| `ValidTags` | `Array<Name>` | `["GrapplePoint", "Enemy"]` | Tags aceitas no ator atingido. |

### 3.2. Fluxo de Nós Blueprint (`TryGrapple` — `IA_Grapple`)

1. **Validações iniciais:**
   * `Branch` em `bIsOnCooldown` → se **True**, `Return`.
   * Verificar se `AC_Stamina.HasEnoughStamina(StaminaCost [15.0])` → se **False**, `Return` (feedback de stamina insuficiente).
2. **Origem e direção do Trace (Câmera / Lock-on):**
   * `Start = PlayerCameraManager.GetCameraLocation()`
   * Se houver alvo travado em `AC_LockOn`:
     * `Direction = Normalize(LockOnTarget.GetActorLocation() - Start)`
   * Senão:
     * `Direction = PlayerCameraManager.GetActorForwardVector()`
   * `End = Start + (Direction * GrappleRange [1800.0])`
3. **`SphereTraceByChannel`:**
   * `Start = Start`, `End = End`, `Radius = TraceRadius [60.0]`, `Trace Channel = Visibility` (ou canal customizado `ECC_Grapple`), `Actors to Ignore = [Get Owner]`.
   * `Branch` em `Return Value` (Hit?) → se **False**, `Return`.
4. **Filtro por Tag (`GrapplePoint` / `Enemy`):**
   * `Break Hit Result` → pegar `Hit Actor` e `Impact Point`.
   * Verificar `ActorHasTag(Hit Actor, "GrapplePoint") OR ActorHasTag(Hit Actor, "Enemy")`:
     * Se **False**, `Return`.
5. **Consumo de recurso e Cooldown:**
   * Chamar `AC_Stamina.ConsumeStamina(StaminaCost [15.0])`.
   * `Set bIsOnCooldown = true`.
   * `Set Timer by Function Name(Function = "ResetGrappleCooldown", Time = GrappleCooldown [2.0], Looping = false)`.
6. **Tração (`LaunchCharacter`) + Reset do Dash Aéreo:**
   * `TargetLocation = Impact Point` (ou `Hit Actor.GetActorLocation()` se for `Enemy`, subtraindo `120 cm` na direção do jogador para parar na distância de ataque).
   * `PullDir = Normalize(TargetLocation - Owner.GetActorLocation())`.
   * `LaunchVelocity = (PullDir * LaunchSpeed) + MakeVector(0, 0, VerticalLiftBonus)`.
   * Chamar `Character.LaunchCharacter(LaunchVelocity, bXYOverride = true, bZOverride = true)`.
   * **Regra do GDD:** `Set AirDashesRemaining = MaxAirDashes` (`1` base, ou `2` com Cristal Cinético) no componente de mobilidade do jogador.
7. **Ajuste de Câmera Vertical:**
   * Notificar `AC_CameraController` para suavizar distância/pitch do `SpringArm` durante a tração (evitando oclusão por chão ou passarelas).

#### Função `ResetGrappleCooldown`
* `Set bIsOnCooldown = false`.

---

## 4. Janelas de Timing (`Anim Notify States`)

Criar as 3 classes filhas de **`AnimNotifyState`** em `Content/ChronosEdge/Combat/Notifies/`.  
Todas devem operar em **tempo real (milissegundos)**, usando a duração exata do segmento na *AnimMontage* (com `CustomTimeDilation = 1.0` no jogador, garantindo consistência mesmo sob *Chronos*).

### 4.1. `ANS_ParryWindow` (`133 ms` base / `200 ms` assistido)
* **Local:** `Content/ChronosEdge/Combat/Notifies/ANS_ParryWindow`
* **Variáveis expostas (`Instance Editable`):**
  * `WindowDurationMs: Float = 133.0` (referência canônica; usada como fallback de timer caso disparada por código/acessibilidade).
* **Override `Received_NotifyBegin(MeshComp, Animation, TotalDuration, EventReference)`:**
  1. `Owner = MeshComp.GetOwner()`.
  2. `CombatComp = Owner.GetComponentByClass(AC_Combat)`.
  3. `IsValid(CombatComp)` → chamar `CombatComp.SetParryWindowActive(true)`.
  4. Retornar `true`.
* **Override `Received_NotifyEnd(MeshComp, Animation, EventReference)`:**
  1. `Owner = MeshComp.GetOwner()` → `CombatComp.SetParryWindowActive(false)`.
  2. Retornar `true`.
* **Ao receber dano com `bParryWindowActive == true`:**
  * Anular dano no jogador, causar dano alto de Postura no atacante, aplicar *hit stop* curto (`~50 ms`), disparar VFX faísca azul + áudio metálico e chamar `AC_ChronosManager.AddChronos(25.0)`.
* **Nota de Acessibilidade:** Quando *Assistência de Janela* estiver ativa, estender o fechamento em `AC_Combat` por um timer de `+67 ms` após o `NotifyEnd` (totalizando `200 ms` / `12 frames`).

### 4.2. `ANS_DodgeWindow` (`166 ms` base / `250 ms` assistido)
* **Local:** `Content/ChronosEdge/Combat/Notifies/ANS_DodgeWindow`
* **Variáveis expostas:**
  * `WindowDurationMs: Float = 166.0`
* **Override `Received_NotifyBegin`:**
  1. Obter `AC_Combat` do `MeshComp.GetOwner()`.
  2. Chamar `CombatComp.SetPerfectDodgeWindowActive(true)`.
  3. Ativar invulnerabilidade (`bIsInvulnerable = true`) durante a janela.
* **Override `Received_NotifyEnd`:**
  1. Chamar `CombatComp.SetPerfectDodgeWindowActive(false)`.
  2. Desativar `bIsInvulnerable = false`.
* **Ao detectar sobreposição de ataque inimigo durante `bPerfectDodgeWindowActive == true`:**
  * Spawnar rastro residual (*afterimage*), tocar pulso sonoro grave e chamar `AC_ChronosManager.AddChronos(15.0)`.
* **Nota de Acessibilidade:** Estender por `+84 ms` após `NotifyEnd` (totalizando `250 ms` / `15 frames`).

### 4.3. `ANS_ComboWindow` (`300 ms`)
* **Local:** `Content/ChronosEdge/Combat/Notifies/ANS_ComboWindow`
* **Variáveis expostas:**
  * `WindowDurationMs: Float = 300.0`
  * `ComboDamageBonusMultiplier: Float = 1.15` (`+15%` de dano)
* **Override `Received_NotifyBegin`:**
  1. Obter `AC_Combat` do `MeshComp.GetOwner()`.
  2. Chamar `CombatComp.OpenComboWindow(ComboDamageBonusMultiplier)`.
* **Override `Received_NotifyEnd`:**
  1. Chamar `CombatComp.CloseComboWindow()`.
  2. Se `bComboInputBuffered == true`, avançar `ComboIndex` e disparar a próxima *AnimMontage* imediatamente (mantendo `ComboIndex` inclusive após troca de arma).
* **Regra do GDD ao atacar:**
  * **Dentro da janela (`bIsComboWindowOpen == true`):** aplica multiplicador `1.15x` de dano e chama `AC_ChronosManager.AddChronos(4.0)` no impacto.
  * **Fora da janela:** o ataque ainda executa normalmente, mas com multiplicador `1.0x` e `0` de ganho de *Chronos*.
  * **Interação com `AttackCooldown`:** o campo `S_WeaponData.AttackCooldown` bloqueia apenas o início de um **novo combo ou ataque avulso**, **sem bloquear** o *buffer* de encadeamento dentro da `ANS_ComboWindow`.

---

## 5. Checklist de Integração na Vertical Slice

1. Criar `E_DamageType` e `S_WeaponData` em `Content/ChronosEdge/Combat/Data/` e `BPI_TimeAffected` em `Content/ChronosEdge/Core/` (ver [combat_data_specs.md](combat_data_specs.md)).
2. Criar `DA_Weapon_Katana`, `DA_Weapon_Hammer` e `DA_Weapon_Halberd` em `Content/ChronosEdge/Combat/Data/` (usando uma *PrimaryDataAsset* `PDA_WeaponData` que encapsula `S_WeaponData`).
3. Anexar `AC_ChronosManager`, `AC_GrappleComponent`, `AC_Stamina` e `AC_Combat` ao `BP_ChronosCharacter` em `Content/ChronosEdge/Character/`.
4. Em `BP_Enemy_Base` (em `Content/ChronosEdge/Enemies/`), implementar `BPI_TimeAffected` (`OnTimeDilationChanged`), adicionar a tag `"Enemy"` e chamar `ChronosManager.RegisterActor(Self)` no `BeginPlay`.
5. Nos pontos de ancoragem da arena `LVL_DistritoSuspenso` (em `Content/ChronosEdge/Maps/`), adicionar a tag `"GrapplePoint"`.
