# Chronos Edge — Arquitetura Técnica (UE 5.9)

> Estado em **22/12/2026**. Design e balanceamento: **[gdd_chronos_edge.md](gdd_chronos_edge.md) (v2.2)**.
> A lógica de jogo é **C++** (`Source/ChronosEdge/`). Blueprints e Widget Blueprints só configuram assets e visual.
> A versão anterior deste guia (fluxos em Blueprint com `AC_*` e `ANS_*`) está no histórico do Git; esses assets não foram criados.

---

## 1. Mapa do código

| Pasta | Classes | Papel |
| :--- | :--- | :--- |
| `Character/` | `AChronosPlayerCharacter`, `UChronosLockOnComponent`, `UGrappleComponent` | Jogador, input, pausa, morte, lock-on e gancho |
| `Chronos/` | `UChronosComponent`, `UChronosTimeSubsystem` | Barra Chronos e dilatação de tempo |
| `Combat/` | `UChronosCombatComponent`, `UChronosCombatFeedbackSubsystem` | HP, stamina, janelas, golpes, dash e textos flutuantes |
| `Enemies/` | `AChronosEnemyBase`, `AChronosEnemyRanged`, `AChronosEnemyDrone`, `AChronosProjectile`, `AChronosEnemyAIController` | Inimigos e IA |
| `Feedback/` | `UChronosFeedbackComponent`, `UChronosCameraShake`, `EChronosFeedbackCue` | Tremor, som e VFX |
| `UI/` | `UChronosHUDWidget`, `UChronosPauseMenuWidget`, `UChronosDeathScreenWidget`, `UChronosEnemyOverheadWidget`, `AChronosDebugHUD` | Bases dos WBPs e HUD de reserva |
| `Tests/` | — | 80 testes de automação (`ChronosEdge.*`) |

`BP_ThirdPersonCharacter` (filho de `AChronosPlayerCharacter`) adiciona o `UGrappleComponent` e atribui widgets, sons, efeitos, a malha e as animações.

**Visual do jogador** (`Content/ChronosEdge/Characters/Player/`): `SKM_Player` (180 cm, esqueleto Mixamo, socket `HandGrip_R` em `RightHand`) e `ABP_Player`, cópia adaptada do `ABP_Unarmed` sem o Control Rig de pés, com o estado `Crouch` (parado e 4 direções; o braço da arma fica na pose de Idle). `DodgeMontage` toca na esquiva e `DeathMontage` na morte.

Fontes em `SourceAssets/Characters/`. Para importar outra animação do Mixamo, passe antes pelo `scale_fbx.py` (escala 1,8 nos vértices e ossos; ver o cabeçalho) e zere o deslocamento horizontal do `Hips`. O `scale_fbx.py` também põe em primeiro o canal de UV para o qual a textura do Tripo foi feita. No retargeter, a op `Root Motion` fica desligada porque o `Hips` é o osso raiz.

**Visual do Espadachim** (`Content/ChronosEdge/Characters/Enemy/`): `SKM_Enemy` (Vanguard do Mixamo, 179 cm, sem escala no osso raiz) com `M_Enemy`, `ABP_Enemy` (`BS_Enemy_Locomotion`: Idle 0, Walk 170, Run 320 cm/s, mais o `DefaultSlot`) e a `SM_Katana` no socket `HandGrip_R`. No `BP_EnemyDummy` a malha fica em `Z = -90` (os 2 cm extras compensam a folga do `CharacterMovement`), yaw `-90`, e `MaxWalkSpeed = 320` (o GDD não define; é a velocidade da corrida animada).

* **Montages** (`AChronosEnemyBase`): `AttackMontage` acelerado para `AttackImpactTime` (1,1 s) cair no fim da telegrafia; `HitReactMontage` aditivo (não interrompe telegrafia nem stagger); `StaggerMontage` esticado pela duração do stagger; `DeathMontage`, que mantém o corpo sem colisão por `CorpseDuration` (3,5 s, na escala do inimigo). Sem `DeathMontage` (Atirador e Drone) o ator é destruído na hora.
* **Animações adaptadas:** dano e stagger vêm dos `MM_HitReact_Front_*` do Manny (aditivos sobre o próprio 1º frame); a morte vem de `A_Player_Death`. Retargeters em `Animations/Retarget/`. `A_Enemy_Jump` foi importada, mas não é usada.
* **Importação dos FBX do inimigo** (`SourceAssets/Characters/Enemy/`): escala 1,0, sem `scale_fbx.py`; `Convert Scene` ligado na malha e nas animações. O deslocamento horizontal do `Hips` é removido em Walk, Run e no golpe antes de importar. O Unreal tira o prefixo `mixamorig:` dos ossos.

---

## 2. Tempo e janelas

As janelas são medidas em segundos do mundo. O Chronos não as altera, porque o jogador não se registra no `UChronosTimeSubsystem`.

| Janela / tempo | Valor | Com assistência (`bUseWindowAssist`) |
| :--- | :---: | :---: |
| Parry Perfeito | `0.133 s` | `0.200 s` |
| Esquiva Perfeita | `0.166 s` | `0.250 s` |
| Encadeamento de combo | `0.300 s` (depois do `LightAttackCooldown` de `0.22 s`) | — |
| Delay da regeneração de stamina | `0.6 s` (`28/s`) | — |
| Cooldown do gancho | `2.0 s` | — |

As janelas são controladas por código, não por `AnimNotifyState`.

**Chronos:** barra `0–100`, ativa a partir de `50`, dreno `20/s`, fator `0.3` nos atores registrados, sem ganho enquanto ativo. O subsistema aplica `CustomTimeDilation` no ator e no controller.

---

## 3. Combate e mobilidade

* **Golpe leve** (botão esquerdo): 15 de dano, `+15%` na janela de combo.
* **Golpe pesado** (segurar o botão esquerdo): 30 de stamina, 40 de dano, 35 de Postura. Zerar a Postura causa Stagger; um pesado em inimigo já em Stagger é o **finalizador** (`2x`).
* **Parry** (`F`): no sucesso, 100 de Postura no atacante.
* **Esquiva / dash** (`Shift`): 20 de stamina no chão, 25 no ar (1 por salto, resetado ao pousar ou acertar o gancho). Dash por *root motion* (`400 cm` em `0.2 s`) na direção do input; sem input, para longe do alvo travado ou para a frente.
* **Esquiva Perfeita:** a origem da esquiva continua "atingível" durante a janela, então um golpe que acertaria ali conta como esquivado. O rastro visual dessa origem está na seção 6.
* **Gancho:** alcance `18 m`, 15 de stamina. Puxa o jogador em linha reta até o ponto de ancoragem (`LaunchSpeed`, 1600 cm/s) e o solta parado, ou puxa o inimigo. Esquiva, morte e zona de queda cancelam a puxada.
* **Hitstop:** `0.04 s` no leve, `0.08 s` no pesado e no parry.

Outros controles: `E` Chronos, `Q` troca de arma, botão esquerdo ataca (soltar rápido = leve; segurar 0,3 s = pesado, `HeavyHoldTime`), segurar `C` agacha (50% da velocidade, `CrouchSpeedScale`; atacar, esquivar, pular e gancho levantam), `Tab`/botão do meio lock-on, scroll troca de alvo, `P`/`Esc` pausa, `R` reinicia depois da morte, `K` enche o Chronos (fora de Shipping). O input é Enhanced Input criado em C++ (`CreateTestInput`), sem assets `IA_`/`IMC_` próprios.

---

* Mira do gancho: `UGrappleComponent::GetAim` alimenta a mira central do `AChronosDebugHUD` (verde = dispara, laranja = além dos 18 m, cinza = recarga ou sem stamina). `CameraShoulderOffset` no jogador desloca a câmera para o ombro.

* Visual do gancho: `BP_GrapplePoint` é uma argola giratória (`SM_AncoraGancho_*`, sem colisão); `SM_ArmaGancho` aparece na mão esquerda ao disparar (`UGrappleComponent`, categoria `Grapple|Gun`), com um cabo até o alvo enquanto há puxada (`Grapple|Cable`). Assets em `Content/ChronosEdge/Character/Grapple/`.

## 4. Câmera e lock-on

* Cone de `45°`, alcance `15 m`, solta acima de `18 m`, troca de alvo automática quando o atual morre.
* Gira câmera e personagem para o alvo.
* **Alvo aéreo** (`bIsAerialTarget`, usado pelo Drone): o `SpringArm` ganha `+250 cm` (`AerialArmExtraLength`), com interpolação, e volta ao soltar.
* O ajuste de câmera durante a tração do gancho (GDD 4.3) ainda não existe.

---

## 5. Inimigos

| Inimigo | Classe | HP | Dano | Observação |
| :--- | :--- | :---: | :---: | :--- |
| Espadachim | `BP_EnemyDummy` (filho de `AChronosEnemyBase`) | 120 | 20 | Corpo a corpo, pode ser aparado. Visual e animações próprios (seção 1) |
| Atirador | `AChronosEnemyRanged` | 80 | 15 | Mantém distância e dispara `AChronosProjectile`. Visual: `SM_Bottington` (LowerSector_Mod) a 55%, com a tampa aberta (`SM_Bottington2`) na telegrafia; sem animação das pernas |
| Drone Aéreo | `AChronosEnemyDrone` | 60 | 12 | Voa, atira; puxado pelo gancho, desce e entra em Stagger |

Projéteis não podem ser aparados. A IA é o `AChronosEnemyAIController` (patrulha, aggro e leash), sem StateTree por enquanto. O Chefe ainda não existe.

---

## 6. Game feel

O `UChronosFeedbackComponent` ouve o combate, o Chronos e o gancho (`EChronosFeedbackCue`). Todo asset é opcional e nada toca com o jogo pausado.

* **Tremor:** `UChronosCameraShake` procedural, com escala por momento.
* **Sons placeholder** (`Content/ChronosEdge/Audio/`): `SFX_Hit`, `SFX_HeavyHit`, `SFX_PerfectParry`, `SFX_PerfectDodge`, `SFX_Dodge`, `SFX_ChronosStart`, `SFX_ChronosEnd`, `SFX_Grapple`.
* **`DodgeSound`:** toca em toda esquiva ou dash aéreo que sai (não quando é recusado). A Esquiva Perfeita soma o `PerfectDodgeSound` no momento do golpe.
* **Pitch sob Chronos:** `0.8` nos sons de impacto e no `PerfectDodgeSound`. Os sons do próprio jogador (Chronos, gancho, esquiva) não mudam.
* **VFX Niagara:** `NS_HitImpact` (golpes) e `NS_ParrySpark` (parry e stagger).
* **Hit flash:** `M_ChronosHitFlash` como *overlay* no corpo do inimigo por `0.12 s`.
* **Rastro da esquiva (*afterimage*):** `AChronosAfterimage` (`UPoseableMeshComponent` com a pose copiada, sem colisão e sem sombra), criado pelo `UChronosFeedbackComponent` na origem de toda esquiva ou dash aéreo, com *fade* de `0.35 s`. Material `M_ChronosAfterimage` (aditivo, `Color` e `Opacity`), atribuído no `BP_ThirdPersonCharacter`; sem material, não há rastro.
  * **Esquiva Perfeita:** o rastro da origem vira dourado, reinicia o *fade* (`0.45 s`) e solta um segundo pulso que infla até `125%`. Uma vez por esquiva.
  * Fica no tempo do jogador (o Chronos não o desacelera), para na pausa e é removido se o jogador morrer ou for destruído.
  * Cores, durações e o tamanho do pulso são `UPROPERTY`; o GDD não os define.

---

## 7. UI (UMG)

| Widget | Base C++ | Conteúdo |
| :--- | :--- | :--- |
| `WBP_HUD_Combat` | `UChronosHUDWidget` | HP, stamina, Chronos, gancho, arma na mão (`WeaponText`) e o texto `CombatFeedbackText` (avisos de combate) |
| `WBP_PauseMenu` | `UChronosPauseMenuWidget` | Continuar / Reiniciar |
| `WBP_DeathScreen` | `UChronosDeathScreenWidget` | Tela de morte e reinício |
| `WBP_EnemyOverhead` | `UChronosEnemyOverheadWidget` | HP, Postura, estado e marcador de lock-on |

O `AChronosDebugHUD` (definido no GameMode) continua desenhando o que não tem widget, além dos textos flutuantes ("COMBO!", "PARRY!").

---

## 8. Mapa e escopo

* Arena de teste: `Content/ChronosEdge/Maps/L_Arena_DistritoSuspenso` (4 Espadachins, 1 Atirador, 1 Drone, 7 pontos de gancho). É o mapa inicial do Editor; o `GameDefaultMap` ainda é o do template.
* Primeiro trecho jogável: `L_DistritoSuspenso_Bloco1` (spawn, 3 vãos com gancho, 2 encontros), montado com o `LowerSector_Mod` só por referência. `AChronosFallVolume` (`World/`) devolve o jogador que cai ao último ponto seguro, sem dano, e mata o inimigo que cai.
* **Decisão:** o jogo final **não** terá foco em loop de arena fechada ou ondas. A arena serve só para testar o combate.
* Ainda não implementados: fusão de armas, animações de ataque próprias para cada arma e etapa do combo (hoje todos usam o mesmo golpe de cima para baixo, com o punho corrigido na cópia `A_Player_Attack_Downward`), maestria, arquétipos além dos valores do Equilibrado, Chefe, Forja, checkpoints e save.

---

## Armas

`UChronosWeaponComponent` guarda 2 slots de `UChronosWeaponData`, prende a malha ativa ao socket `HandGrip_R` e passa os números dela ao `UChronosCombatComponent`. Troca com cooldown de 1,5 s (`Q` / botão lateral), mantendo a etapa e o prazo do combo; o primeiro golpe que acerta depois dela causa +20% (GDD 5.1).

| Arma | Dano leve / pesado | Postura leve / pesada | Alcance | Intervalo leve |
| :--- | :---: | :---: | :---: | :---: |
| Katana | 14 / 35 | 14 / 28 | 190 cm | 0,35 s |
| Martelo | 18 / 45 | 24 / 48 | 230 cm | 0,70 s |

Os números vêm da tabela 4.2 de [combat_data_specs.md](combat_data_specs.md).

---

## Cristais e visual do Drone

| Cristal | Efeito | Origem do valor |
| :--- | :--- | :--- |
| Azul (Temporal) | Parry perfeito: +10 de Chronos | aprovado em 22/12/2026; o GDD não define |
| Branco (Cinético) | +1 dash aéreo por salto | GDD 6.2 |
| Vermelho (Ruptura) | +25% de dano de HP em inimigo com `bHasShield` | aprovado em 22/12/2026; o GDD não define |

`UChronosCrystalComponent::Equip` / `Unequip` aceitam um cristal por eixo. A opção de explosão na troca de arma não foi implementada.

O Drone usa `SM_Drone_Corpo` e quatro `SM_Drone_Helice`, giradas no `Tick` (`PropellerSpinSpeed`, afetado pelo `CustomTimeDilation`). A cápsula de colisão não mudou.

---

## 9. Build e testes

No Linux, com o Editor fechado (o `-NoUBA` evita falha no link):

```bash
~/Linux_Unreal_Engine_5.9.0/Engine/Build/BatchFiles/Linux/Build.sh ChronosEdgeEditor Linux Development -Project="$PWD/ChronosEdge.uproject" -WaitMutex -NoUBA
```

```bash
~/Linux_Unreal_Engine_5.9.0/Engine/Binaries/Linux/UnrealEditor-Cmd "$PWD/ChronosEdge.uproject" -ExecCmds="Automation RunTests ChronosEdge; Quit" -nullrhi -unattended -stdout
```
