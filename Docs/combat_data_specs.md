# Chronos Edge — Especificação dos Tipos Base de Combate (UE 5.9)

> **Estado (22/12/2026):** especificação para o futuro sistema de armas. `E_DamageType`, `S_WeaponData` e `BPI_TimeAffected` existem em `Content/`, mas o combate atual em C++ **não usa** `S_WeaponData` nem `E_DamageType`; o tempo é aplicado pelo `UChronosTimeSubsystem`. As referências a `AC_*`, `ANS_*` e `BP_Enemy_Base` abaixo são do plano original em Blueprint (ver [ue5_architecture.md](ue5_architecture.md) para o que existe).
>
> **Pastas de destino na Unreal Engine:**
> * `E_DamageType` e `S_WeaponData`: `Content/ChronosEdge/Combat/Data/`
> * `BPI_TimeAffected`: `Content/ChronosEdge/Core/`
>
> **Referências:** [gdd_chronos_edge.md](gdd_chronos_edge.md) (v2.2) e [ue5_architecture.md](ue5_architecture.md)  
> **Ordem recomendada de criação:** `E_DamageType` → `S_WeaponData` → `BPI_TimeAffected` (pois `S_WeaponData` referencia `E_DamageType`).

---

## 1. `E_DamageType` (Blueprint Enumeration)

* **Asset:** `Content/ChronosEdge/Combat/Data/E_DamageType`
* **Tipo:** `Blueprint Enumeration`
* **Finalidade:** Classificar a natureza de cada golpe para resolver interações com **Escudo**, **Armadura**, **Postura/Stagger**, **Parry** e modificadores de **Cristais** (especialmente o eixo *Ruptura*).

### Valores (Enumerators)

| Índice | Display Name | Descrição de Uso no Combate |
| :---: | :--- | :--- |
| `0` | `Light` | Ataque rápido padrão (`0 Stamina`, dano base `12–18`). Ideal para encadear combos (`+15%` dano e `+4 Chronos` dentro da janela de `300 ms`), porém **repelido por Escudos frontais** e mitigado por Armadura. |
| `1` | `Heavy` | Golpe carregado ou pesado (`30 Stamina`, dano base `35–45`). Causa alto dano de **Postura**, **quebra/ignora Armadura** e pressiona inimigos imunes a *stagger* leve. |
| `2` | `ParryBreak` | Dano/impacto de contra-ataque disparado ao executar um **Parry Perfeito** (`133 ms` base / `200 ms` assistido). Aplica dano massivo de **Postura** no atacante para forçar **Stagger** imediato (ou abrir janela de finalização em chefes). |
| `3` | `Rupture` | Dano especializado ligado ao eixo de **Ruptura** (Cristais Vermelhos e habilidades de quebra). Ignora mitigação de **Armadura**, aplica dano bônus contra **Escudo** e pode disparar efeitos em área (ex.: explosão ao trocar de arma). |

### Regra de Precedência do `DamageType` no Combate
O campo `DamageType` definido em `S_WeaponData` estabelece a natureza **base** da arma (por exemplo, `Heavy` no Martelo, preservando sua identidade de impacto inclusive em golpes leves). Em `AC_Combat`, esse valor base **só é sobrescrito por modificadores específicos de ataque**, seguindo a precedência abaixo:

1. **Modificador de Cristal / Habilidade (*Ruptura*):** sobrescreve para `Rupture`.
2. **Contra-ataque de *Parry* Perfeito:** sobrescreve para `ParryBreak`.
3. **Golpe Carregado / Pesado (`30 Stamina`):** eleva `Light` para `Heavy` (mantendo `Heavy` se a base já for `Heavy`).
4. **Padrão (sem modificador acima):** mantém `S_WeaponData.DamageType`.

---

## 2. `S_WeaponData` (Blueprint Structure)

* **Asset:** `Content/ChronosEdge/Combat/Data/S_WeaponData`
* **Tipo:** `Blueprint Structure`
* **Finalidade:** Definir os dados base de combate e referências *soft* de cada arma (usável tanto em `DataTable` `DT_Weapons` quanto encapsulada em `PrimaryDataAsset` `PDA_WeaponData`).

> **Nota sobre Fusão e Maestria:** Metadados de receita de fusão (`Núcleos de Arma`, armas base) e passivas de Maestria (ex.: `+15%` dano de Postura no último golpe do combo da Alabarda) devem residir na `PDA_WeaponData` que encapsula `S_WeaponData`, mantendo a `Struct` enxuta para resolução direta em combate.

### Campos, Tipos e Valores Padrão

| Ordem | Nome da Variável | Tipo na UE 5.9 | Valor Padrão | Unidade / Observação |
| :---: | :--- | :--- | :---: | :--- |
| `1` | `WeaponName` | `Text` | `Nova Arma` | Nome localizável exibido no HUD, Inventário e Forja. |
| `2` | `WeaponId` | `Name` | `None` | Identificador interno único (ex.: `Katana`, `Hammer`, `Halberd`) para lookups em tabelas, save e fusões. |
| `3` | `LightDamage` | `Float` | `15.0` | Dano base do golpe leve (faixa GDD: `12–18`). |
| `4` | `HeavyDamage` | `Float` | `40.0` | Dano base do golpe carregado/pesado (faixa GDD: `35–45`). |
| `5` | `LightPostureDamage` | `Float` | `15.0` | Dano aplicado à barra de **Postura** do alvo em golpes leves. |
| `6` | `HeavyPostureDamage` | `Float` | `35.0` | Dano elevado aplicado à barra de **Postura** em golpes carregados/pesados (ao zerar, dispara **Stagger**). |
| `7` | `AttackRange` | `Float` | `200.0` | Alcance efetivo do golpe em **cm (unidades UE)** (`200.0` = `2,0 m`). Usado em traces de acerto e alcance de IA/lock-on. |
| `8` | `AttackCooldown` | `Float` | `0.45` | Intervalo mínimo em **segundos** (tempo real) para iniciar um **novo combo ou ataque avulso**. **Não** bloqueia o *buffer* de encadeamento dentro da `ANS_ComboWindow` (`300 ms`). |
| `9` | `DamageType` | `E_DamageType` | `Light` | Tipo de dano base da arma (ex.: `Heavy` no Martelo). Só é sobrescrito por modificadores específicos de ataque (*Parry* → `ParryBreak`, Cristal → `Rupture`, golpe carregado → `Heavy`). |
| `10` | `WeaponMesh` | `Static Mesh` (**Soft Object Reference**) | `None` | Malha visual da arma carregada sob demanda via `Async Load Asset` ao equipar no slot. *(Usar `Skeletal Mesh` apenas se uma arma futura exigir ossos/animações próprias.)* |
| `11` | `LightComboMontages` | `Array<Anim Montage>` (**Soft Object Reference**) | `[]` | Lista ordenada de montagens do combo leve (indexada por `ComboIndex`, que é preservado ao trocar de arma). Carregada sob demanda ao equipar. |
| `12` | `HeavyAttackMontage` | `Anim Montage` (**Soft Object Reference**) | `None` | Montagem do golpe carregado/pesado (`30 Stamina`), carregada sob demanda ao equipar a arma no slot. |

> **Dica na interface da UE 5.9:** Ao selecionar o tipo de `WeaponMesh`, `LightComboMontages` ou `HeavyAttackMontage`, pesquise por `Static Mesh` ou `Anim Montage`, passe o mouse sobre o item e clique na **seta lateral** para escolher **`Soft Object Reference`** (pino azul-claro com ícone de corrente) em vez de `Object Reference`. Para `LightComboMontages`, alterne em seguida o ícone de container ao lado do tipo para **`Array`** (grade 3×3).

---

## 3. `BPI_TimeAffected` (Blueprint Interface)

* **Asset:** `Content/ChronosEdge/Core/BPI_TimeAffected`
* **Tipo:** `Blueprint Interface`
* **Finalidade:** Desacoplar o `AC_ChronosManager` de classes concretas (`BP_Enemy_Base`, projéteis, armadilhas e perigos ambientais), permitindo que cada ator reaja à ativação/desativação do **Chronos** (`CustomTimeDilation = 0.3` ativo / `1.0` inativo).

> **Separação de nomenclatura:** A função da interface chama-se **`OnTimeDilationChanged(bActive, TimeDilation)`**, enquanto o Event Dispatcher do `AC_ChronosManager` (para pós-processamento, VFX e áudio globais) mantém o nome **`OnChronosStateChanged(bActivated)`**, evitando colisão de nomes em Blueprints.

### Função da Interface

* **Nome da Função:** `OnTimeDilationChanged`

#### Inputs

| Nome | Tipo | Valor Padrão | Descrição |
| :--- | :--- | :---: | :--- |
| `bActive` | `Boolean` | `false` | `true` quando o modo **Chronos** é ativado (ou ao registrar um ator enquanto já está ativo); `false` ao desativar. |
| `TimeDilation` | `Float` | `1.0` | Fator de dilatação temporal a aplicar (`0.3` quando `bActive == true`, `1.0` quando `bActive == false`). |

*(Sem outputs — a chamada funciona como evento de notificação via Message.)*

### Notas de Integração

#### Como o `AC_ChronosManager` chama a interface
1. **Em `ActivateChronos`:** Percorrer `TrackedActors` com `For Each Loop`; para cada `Array Element` válido (`IsValid`), verificar `Does Implement Interface (BPI_TimeAffected)` (ou chamar diretamente o nó de mensagem) e invocar **`OnTimeDilationChanged (Message)`** passando `bActive = true` e `TimeDilation = EnemyTimeDilation` (`0.3`).
2. **Em `DeactivateChronos`:** Percorrer `TrackedActors` e invocar **`OnTimeDilationChanged (Message)`** passando `bActive = false` e `TimeDilation = 1.0`.
3. **Em `RegisterActor(TargetActor)`:** Após `AddUnique(TrackedActors, TargetActor)` e bind em `OnDestroyed`, verificar `bIsChronosActive`. Se `true`, invocar imediatamente **`OnTimeDilationChanged (Message)`** no `TargetActor` com `bActive = true` e `TimeDilation = EnemyTimeDilation` (`0.3`) para que inimigos e projéteis spawnados durante o *Chronos* já nasçam desacelerados (caso `false`, notificar com `bActive = false` e `TimeDilation = 1.0`).

#### Como o `BP_Enemy_Base` deve implementar `BPI_TimeAffected`
1. Em `BP_Enemy_Base` (`Content/ChronosEdge/Enemies/BP_Enemy_Base`), abrir **Class Settings → Interfaces → Implemented Interfaces** e adicionar **`BPI_TimeAffected`**.
2. No `BeginPlay`, registrar o inimigo no `AC_ChronosManager` (`RegisterActor(Self)`).
3. Implementar o evento **`Event OnTimeDilationChanged(bActive, TimeDilation)`**:
   * **Dilatação do ator:** Chamar **`Set Custom Time Dilation(Target = Self, Time Dilation = TimeDilation)`**. Isso desacelera automaticamente `Tick`, `CharacterMovement`, animações e `AnimMontages` do inimigo para `30%` da velocidade (`0.3`).
   * **Ajuste de timers / IA (quando aplicável):**
     * Timers criados via `Set Timer by Function Name` / `Set Timer by Event` no próprio ator seguem a dilatação do mundo, **não** a `CustomTimeDilation` do ator em todos os contextos — caso use cooldowns manuais de ataque ou timers de janela de telegrafia, prefira controlar por acumulador no `Event Tick` (que respeita `CustomTimeDilation`) ou multiplicar/reagendar o tempo restante por `1 / TimeDilation` ao alternar `bActive`.
     * Se a IA usar `AIController` separado (Behavior Tree / GameplayStateTree), aplicar também `Set Custom Time Dilation` no `Get Controller()` para manter decisões e delays da IA sincronizados com o corpo do inimigo.
     * *(Opcional)* Atualizar parâmetros de material/VFX (ex.: contorno azulado temporal) conforme `bActive`.

---

## 4. Tabela de Referência Rápida

### 4.1. Checklist de Criação no Content Browser (UE 5.9)

Siga a ordem abaixo respeitando a pasta de cada asset:

| Passo | Asset | Pasta no Content Browser | Caminho no Menu de Contexto (Clique Direito) | Ações Principais |
| :---: | :--- | :--- | :--- | :--- |
| `1` | `E_DamageType` | `Content/ChronosEdge/Combat/Data/` | `Blueprints` → `Enumeration` | Adicionar 4 enumerators: `Light`, `Heavy`, `ParryBreak`, `Rupture`. Salvar (`Ctrl+S`). |
| `2` | `S_WeaponData` | `Content/ChronosEdge/Combat/Data/` | `Blueprints` → `Structure` | Adicionar os 12 campos na ordem da Seção 2 (`LightPostureDamage`, `HeavyPostureDamage`, `DamageType`, `WeaponMesh`, `LightComboMontages` como `Array<Soft Object Reference>`, `HeavyAttackMontage` como `Soft Object Reference`). Definir valores padrão e salvar. |
| `3` | `BPI_TimeAffected` | `Content/ChronosEdge/Core/` | `Blueprints` → `Blueprint Interface` | Renomear função padrão para `OnTimeDilationChanged`, adicionar inputs `bActive` (`Boolean`) e `TimeDilation` (`Float`), compilar e salvar. |
| `4` | Validação Git LFS | Terminal / Editor | — | Após salvar os `.uasset`, conferir com `git lfs status` que os 3 arquivos aparecem como ponteiros LFS antes do commit. |

### 4.2. Exemplo de Preenchimento — Arsenal da Vertical Slice (GDD v2.2)

Valores calibrados para o arquétipo **Equilibrado** (HP inimigos: Drone `60`, Atirador `80`, Espadachim `120`; Golpe Leve `12–18`; Golpe Pesado `35–45`), incluindo as 2 armas base e a fusão da Vertical Slice:

| Campo (`S_WeaponData`) | Arma 1 — Espada Leve (**Katana**) | Arma 2 — Arma Pesada (**Martelo**) | Arma 3 — Fusão (**Alabarda** = Katana + Martelo) |
| :--- | :--- | :--- | :--- |
| `WeaponName` | `Katana` | `Martelo` | `Alabarda` |
| `WeaponId` | `Katana` | `Hammer` | `Halberd` |
| `LightDamage` | `14.0` | `18.0` | `16.0` |
| `HeavyDamage` | `35.0` | `45.0` | `42.0` |
| `LightPostureDamage` | `14.0` | `24.0` | `18.0` *(+15% no último golpe via passiva de Maestria)* |
| `HeavyPostureDamage` | `28.0` | `48.0` | `40.0` *(+15% no último golpe via passiva de Maestria)* |
| `AttackRange` | `190.0` *(1,9 m — corte ágil)* | `230.0` *(2,3 m — arco amplo de impacto)* | `280.0` *(2,8 m — longo alcance + alto impacto)* |
| `AttackCooldown` | `0.35` *(novo combo/ataque avulso; não trava `ANS_ComboWindow`)* | `0.70` *(novo combo/ataque avulso; não trava `ANS_ComboWindow`)* | `0.50` *(novo combo/ataque avulso; não trava `ANS_ComboWindow`)* |
| `DamageType` | `Light` | `Heavy` *(quebra Armadura inclusive em golpes leves; sobrescrito apenas por `ParryBreak`/`Rupture`)* | `Light` *(elevado para `Heavy` em golpes carregados; sobrescrito por `ParryBreak`/`Rupture`)* |
| `WeaponMesh` | `SM_Weapon_Katana` *(Soft Ref)* | `SM_Weapon_Hammer` *(Soft Ref)* | `SM_Weapon_Halberd` *(Soft Ref)* |
| `LightComboMontages` | `[AM_Katana_Light01, AM_Katana_Light02, AM_Katana_Light03]` | `[AM_Hammer_Light01, AM_Hammer_Light02, AM_Hammer_Light03]` | `[AM_Halberd_Light01, AM_Halberd_Light02, AM_Halberd_Light03]` |
| `HeavyAttackMontage` | `AM_Katana_Heavy` *(Soft Ref)* | `AM_Hammer_Heavy` *(Soft Ref)* | `AM_Halberd_Heavy` *(Soft Ref)* |
