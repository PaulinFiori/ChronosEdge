# Chronos Edge — Especificação dos Tipos Base de Combate (UE 5.9)

> **Pasta de destino na Unreal Engine:** `Content/ChronosEdge/Combat/Data/`  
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

---

## 2. `S_WeaponData` (Blueprint Structure)

* **Asset:** `Content/ChronosEdge/Combat/Data/S_WeaponData`
* **Tipo:** `Blueprint Structure`
* **Finalidade:** Definir os dados base de cada arma (usável tanto em `DataTable` `DT_Weapons` quanto em `PrimaryDataAsset` `PDA_WeaponData`).

### Campos, Tipos e Valores Padrão

| Ordem | Nome da Variável | Tipo na UE 5.9 | Valor Padrão | Unidade / Observação |
| :---: | :--- | :--- | :---: | :--- |
| `1` | `WeaponName` | `Text` | `Nova Arma` | Nome localizável exibido no HUD, Inventário e Forja. |
| `2` | `WeaponId` | `Name` | `None` | Identificador interno único (ex.: `Katana`, `Hammer`, `Halberd`) para lookups em tabelas, save e fusões. |
| `3` | `LightDamage` | `Float` | `15.0` | Dano base do golpe leve (faixa GDD: `12–18`). |
| `4` | `HeavyDamage` | `Float` | `40.0` | Dano base do golpe carregado/pesado (faixa GDD: `35–45`). |
| `5` | `PostureDamage` | `Float` | `20.0` | Dano base aplicado à barra de **Postura** do alvo (ao zerar, dispara **Stagger**). |
| `6` | `AttackRange` | `Float` | `200.0` | Alcance efetivo do golpe em **cm (unidades UE)** (`200.0` = `2,0 m`). Usado em traces de acerto e alcance de IA/lock-on. |
| `7` | `AttackCooldown` | `Float` | `0.45` | Intervalo mínimo entre ataques em **segundos** (tempo real; referência canônica sem depender de FPS). |
| `8` | `DamageType` | `E_DamageType` | `Light` | Tipo de dano padrão da arma (pode ser sobrescrito pontualmente por golpes pesados, *Parry* ou Cristais de *Ruptura*). |
| `9` | `AttackMontage` | `Anim Montage` (**Soft Object Reference**) | `None` | Referência *soft* (`TSoftObjectPtr`) para evitar carregar todas as montagens em memória no boot. Carregar sob demanda via `Async Load Asset` ao equipar a arma no slot. |

> **Dica na interface da UE 5.9:** Ao selecionar o tipo de `AttackMontage`, pesquise por `Anim Montage`, passe o mouse sobre o item e clique na **seta lateral** para escolher **`Soft Object Reference`** (pino azul-claro com ícone de corrente) em vez de `Object Reference`.

---

## 3. `BPI_TimeAffected` (Blueprint Interface)

* **Asset:** `Content/ChronosEdge/Combat/Data/BPI_TimeAffected`
* **Tipo:** `Blueprint Interface`
* **Finalidade:** Desacoplar o `AC_ChronosManager` de classes concretas (`BP_EnemyBase`, projéteis, armadilhas e perigos ambientais), permitindo que cada ator reaja à ativação/desativação do **Chronos** (`CustomTimeDilation = 0.3` ativo / `1.0` inativo).

### Função da Interface

* **Nome da Função:** `OnChronosStateChanged`

#### Inputs

| Nome | Tipo | Valor Padrão | Descrição |
| :--- | :--- | :---: | :--- |
| `bActive` | `Boolean` | `false` | `true` quando o modo **Chronos** é ativado (ou ao registrar um ator enquanto já está ativo); `false` ao desativar. |
| `TimeDilation` | `Float` | `1.0` | Fator de dilatação temporal a aplicar (`0.3` quando `bActive == true`, `1.0` quando `bActive == false`). |

*(Sem outputs — a chamada funciona como evento de notificação via Message.)*

### Notas de Integração

#### Como o `AC_ChronosManager` chama a interface
1. **Em `ActivateChronos`:** Percorrer `TrackedActors` com `For Each Loop`; para cada `Array Element` válido (`IsValid`), verificar `Does Implement Interface (BPI_TimeAffected)` (ou chamar diretamente o nó de mensagem) e invocar **`OnChronosStateChanged (Message)`** passando `bActive = true` e `TimeDilation = EnemyTimeDilation` (`0.3`).
2. **Em `DeactivateChronos`:** Percorrer `TrackedActors` e invocar **`OnChronosStateChanged (Message)`** passando `bActive = false` e `TimeDilation = 1.0`.
3. **Em `RegisterActor(TargetActor)`:** Após `AddUnique(TrackedActors, TargetActor)` e bind em `OnDestroyed`, verificar `bIsChronosActive`. Se `true`, invocar imediatamente **`OnChronosStateChanged (Message)`** no `TargetActor` com `bActive = true` e `TimeDilation = EnemyTimeDilation` (`0.3`) para que inimigos e projéteis spawnados durante o *Chronos* já nasçam desacelerados.

#### Como o `BP_EnemyBase` deve implementar `BPI_TimeAffected`
1. Em `BP_EnemyBase` (`Content/ChronosEdge/Enemies/BP_Enemy_Base`), abrir **Class Settings → Interfaces → Implemented Interfaces** e adicionar **`BPI_TimeAffected`**.
2. No `BeginPlay`, registrar o inimigo no `AC_ChronosManager` (`RegisterActor(Self)`).
3. Implementar o evento **`Event OnChronosStateChanged(bActive, TimeDilation)`**:
   * **Dilatação do ator:** Chamar **`Set Custom Time Dilation(Target = Self, Time Dilation = TimeDilation)`**. Isso desacelera automaticamente `Tick`, `CharacterMovement`, animações e `AnimMontages` do inimigo para `30%` da velocidade (`0.3`).
   * **Ajuste de timers / IA (quando aplicável):**
     * Timers criados via `Set Timer by Function Name` / `Set Timer by Event` no próprio ator seguem a dilatação do mundo, **não** a `CustomTimeDilation` do ator em todos os contextos — caso use cooldowns manuais de ataque ou timers de janela de telegrafia, prefira controlar por acumulador no `Event Tick` (que respeita `CustomTimeDilation`) ou multiplicar/reagendar o tempo restante por `1 / TimeDilation` ao alternar `bActive`.
     * Se a IA usar `AIController` separado (Behavior Tree / GameplayStateTree), aplicar também `Set Custom Time Dilation` no `Get Controller()` para manter decisões e delays da IA sincronizados com o corpo do inimigo.
     * *(Opcional)* Atualizar parâmetros de material/VFX (ex.: contorno azulado temporal) conforme `bActive`.

---

## 4. Tabela de Referência Rápida

### 4.1. Checklist de Criação no Content Browser (UE 5.9)

Abra `Content/ChronosEdge/Combat/Data/` no Content Browser e siga a ordem abaixo:

| Passo | Asset | Caminho no Menu de Contexto (Clique Direito) | Ações Principais |
| :---: | :--- | :--- | :--- |
| `1` | `E_DamageType` | `Blueprints` → `Enumeration` | Adicionar 4 enumerators: `Light`, `Heavy`, `ParryBreak`, `Rupture`. Salvar (`Ctrl+S`). |
| `2` | `S_WeaponData` | `Blueprints` → `Structure` | Adicionar os 9 campos na ordem da Seção 2, configurar `DamageType` como `E_DamageType` e `AttackMontage` como `Anim Montage (Soft Object Reference)`. Definir valores padrão e salvar. |
| `3` | `BPI_TimeAffected` | `Blueprints` → `Blueprint Interface` | Renomear função padrão para `OnChronosStateChanged`, adicionar inputs `bActive` (`Boolean`) e `TimeDilation` (`Float`), compilar e salvar. |
| `4` | Validação Git LFS | Terminal / Editor | Após salvar os `.uasset`, conferir com `git lfs status` que os 3 arquivos aparecem como ponteiros LFS antes do commit. |

### 4.2. Exemplo de Preenchimento — 2 Armas Iniciais (Vertical Slice / GDD v2.2)

Valores calibrados para o arquétipo **Equilibrado** (HP inimigos: Drone `60`, Atirador `80`, Espadachim `120`; Golpe Leve `12–18`; Golpe Pesado `35–45`):

| Campo (`S_WeaponData`) | Arma 1 — Espada Leve (**Katana**) | Arma 2 — Arma Pesada (**Martelo**) |
| :--- | :--- | :--- |
| `WeaponName` | `Katana` | `Martelo` |
| `WeaponId` | `Katana` | `Hammer` |
| `LightDamage` | `14.0` | `18.0` |
| `HeavyDamage` | `35.0` | `45.0` |
| `PostureDamage` | `18.0` | `40.0` |
| `AttackRange` | `190.0` *(1,9 m — corte ágil)* | `230.0` *(2,3 m — arco amplo de impacto)* |
| `AttackCooldown` | `0.35` *(rápida, foco em janela de combo de 300 ms)* | `0.70` *(cadência pesada, alto risco/recompensa)* |
| `DamageType` | `Light` | `Heavy` |
| `AttackMontage` | `AM_Katana_Attack` *(Soft Object Reference)* | `AM_Hammer_Attack` *(Soft Object Reference)* |
