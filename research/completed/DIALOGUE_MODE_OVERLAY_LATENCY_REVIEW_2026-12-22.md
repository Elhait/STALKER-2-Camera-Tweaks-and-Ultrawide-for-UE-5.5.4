# Dialogue mode and Overlay latency review

## Current checkpoint

**Стан: завершено.** За прямим рішенням користувача ігрове приймання основної функціональності з Diagnostics OFF та ON позитивне. Analyst зафіксував закриття; передача Executor, додаткові перевірки та ігрові запуски в межах цієї задачі не потрібні. Прийнятий production ASI версії 4.1.0 має SHA-256 `D9E0A63DB98E3BAB7E682FCD5440D21F3F3929D7EB57A262930C1F6CD1F7513F`.

Спостереження про непослідовне відображення «Очікування» для Dialogue залишається **відомим непідтвердженим недоліком і не блокує реліз**. Причину окремого FAIL `runtime_authority_cutover_harness adaptive off` не встановлено; її відкладено до майбутнього передрелізного аудиту всієї тестової бази, без класифікації як дефекту тесту чи production. Обмеження доказів, пропущені перевірки та прийняті ризики наведено в підсумковому записі і попередніх розділах. Це закриття не стверджує числової перевірки всіх режимів або усунення всіх давніх проблем.

### Попередні контрольні точки — історія, не поточні доручення

**Ігрове приймання — візуально успішне за повідомленням користувача.** Журнали перевірено для production ASI SHA-256 D9E0A63DB98E3BAB7E682FCD5440D21F3F3929D7EB57A262930C1F6CD1F7513F. Деталі та межі доказів наведено в останньому розділі.

**Analyst — PASS адресного рев’ю T8; тестову базу T1–T8 зафіксовано.** Очікувані RED same-A та межі журналів наведено в останньому розділі. База готова до адресного production repair за погодженим рішенням; цей запис не є ASI build або ігровим прийманням.

**Executor — T8 готовий до адресного незалежного рев’ю.** Production незмінний. Новий same-A gate відтворює очікуваний RED; production repair призупинено до фіксації бази T1–T8. Деталі в останньому розділі.

**Analyst — незалежне рев’ю production repair: FAIL.** Новий same-source unconfirmed-exit gate може необмежено прибирати Dialogue mapping і суперечить погодженому контекстному контракту; одна наявна модельна assertion очікує саме цей результат. Конкретний контрприклад, межі доказів і пакет T8 для погодження користувачем — в останньому розділі. Production ASI build і ігрове приймання не готові до передачі.

**Executor — production repair готовий до незалежного рев’ю.** Зафіксована база T1–T7 незмінна. NonGraphics canonical 66/66, T2/T4/T5 PASS в обох режимах; WARP пропущено, один hardlink SKIP. Деталі в останньому розділі. ASI не збирався.

**Analyst — PASS незалежного рев’ю тестової бази T1–T7; production RED відкриті.** Зафіксований manifest, результати, межі доказів і конкретний порядок repair — в останньому розділі. База готова бути незмінним входом production-виправлення; це доручення не дозволяє Analyst змінювати production і саме по собі не запускає Executor або збірку.

**Executor — T1–T7 передано Analyst на незалежне рев’ю.** T6–T7 реалізовано за погодженням користувача. Тестова база ще не зафіксована як прийнята. Production repair не розпочато.

**Незалежне рев’ю T1–T5: FAIL — тестову базу ще не можна фіксувати.** Підтверджено дефект штатної реєстрації T3 і некоректне очікування моделі для `changed-exit-start`; конкретні пакети T6–T7 наведено в останньому розділі для погодження користувача. Відмови post-terminal Gameplay і next-Dialogue класифіковано окремо від тестових дефектів; production repair не починається до виправлення та перевірки тестової бази.

**Погоджено користувачем — контракт неоднозначного Writer, T4–T5 та діагностичні assertions.** Деталі й уточнення про незалежний Gameplay HorPlus поза інтервалом Dialogue — в останньому розділі. Executor передав T1–T3 на рев’ю; результати T1 і додаткові відмови T2 залишаються відкритими. Після T4–T5 необхідно перевірити та зафіксувати цілісну базу T1–T5 до production-реалізації. Цей запис не оголошує базу прийнятою і не дозволяє Analyst змінювати код або тести.

**Executor — T1–T3 на незалежне рев’ю.** Production незмінний. T2 RED OFF/ON; generated events FAIL на changed-exit-start. Повний canonical не виконано. Деталі в останньому розділі.


**Чинна контрольна точка — пропозиція Analyst для погодження користувачем.** Конкретна оцінка змінених тестів і пакет відновлення бази — в останньому розділі. Реалізація тестів, production та прийняття спірного контракту неоднозначного Writer цим записом не погоджені. Ігрове приймання залишається FAIL.

**Актуальний стан — FAIL ігрового приймання.** Після першого діалогу втрачено Gameplay HorPlus; журнал PID 7328 підтверджує непідтверджений Dialogue Candidate і подальший native pass-through Writer. Попередній PASS був обмеженим рев’ю та не підтверджує працездатності всієї сукупності змін. Нижче наведено системний аналіз, обмеження порівняння з базою і план перегляду; збірка та повторне приймання не дозволені до реалізації й незалежного рев’ю.

**Production-збірка готова до ігрового приймання.** Користувач дозволив збірку після фінального PASS Analyst. Звірено 326/326 вхідних файлів, штатний production build.cmd завершився успішно. Код не змінювався. Ігрове приймання відкрите; ASI у гру не встановлювався. Деталі та сценарії нижче.



**Незалежне рев’ю допуску нового scope: PASS.** Перевірений кандидат готовий до окремо дозволеної production-збірки та подальшого ігрового приймання. Офлайн-докази й залишкові обмеження наведено в останньому розділі; попередні FAIL та проміжні checkpoint нижче є історією. Production ASI не збирався, гру не запускали.

**Executor — кандидат передано на незалежне рев’ю.** Допуск нового scope виправлено за останнім планом Analyst. Ця контрольна точка замінює попередні статуси нижче. Production ASI не збирався. Гру, Git, коміти та статтю не чіпали.



**Рішення Analyst щодо C3/C7 — дефект допуску нового scope підтверджено.** Контракт розрізняє новий валідний candidate іншої камери, невалідний callback без стану та відхилений callback із необхідним локальним скасуванням. Детальний план і корекції тестових очікувань — в останньому розділі. Цей запит дозволяє лише аналіз і планування; до реалізації потрібне окреме доручення. Поточний Executor candidate і результати 17/20 залишаються відкритими.

**Очікує конкретного рішення Analyst — Executor, редакція чинного плану.** Локальний коміт скасування реалізовано, але C3/C7 виявили суперечність між обіцяною ізоляцією іншого receiver і фактичним створенням окремого scope. Цільовий набір 17/20; canonical NonGraphics 64/64 не охоплює цей cutover-сценарій. Деталі та питання в останньому розділі. ASI не збирався. Гру, Git, коміти та статтю не чіпали.

**План Analyst — дозволена передача на реалізацію лише після окремого доручення користувача.** Детальний контракт усунення втрати скасування непідтвердженого виходу, перевірка суміжних гілок і RED/GREEN критерії містяться в останньому розділі. Поточне доручення обмежене аналізом і плануванням; production-код і тести не змінено.

**Останнє рев’ю виправлення трьох блокерів: FAIL.** Три попередні контрприклади виправлено в перевірених шляхах, але виявлено безпосередньо пов’язаний блокер: скасування непідтвердженого виходу на невалідному callback змінює лише копію Authority і не зберігається. Деталі й критерій виправлення — в останньому розділі. Production-збірку та ігрове приймання відкладено до ремонту й рев’ю кандидата.

**Незалежне фінальне рев’ю: FAIL — кандидат не готовий до production-збірки та ігрового приймання.** Виявлено конкретні порушення завершення episode, мапування виходу на відмінну нативну ціль та ізоляції відхиленого setter. Докладні контрприклади й необхідні виправлення — в останньому розділі. Авторизація поточного запиту: лише рев’ю, без production-коду, збірки, гри, Git та статті.

**Поточний стан — Analyst: новий runtime підтверджує тривале призупинення ordinary Dialogue після зміни setter.** Ігрове приймання не пройдене; історичний PASS відкликано. Подальший предмет роботи — завершення й незалежне повторне підтвердження володіння; кореляція з нативним зв’язуванням та безпечний контракт ще потребують встановлення. Реалізацію нового механізму цим записом не дозволено.

**Актуальна рекомендація Analyst:** застосувати описану в останньому розділі контекстну класифікацію episode/вихідного blend, із явним обмеженням щодо нерозрізненних сторонніх траєкторій. Вона замінює попередню вимогу довести індивідуальне походження кожного Writer як передумову звичайної роботи. Критерії приймання й відмінність між фактичними та теоретичними ризиками наведено там само. Поточне доручення — лише аналіз; реалізацію ще не розпочато.

**Уточнення після історичного аналізу:** ordinary Dialogue слід розглядати як епізод камери, а setter — як джерело окремої траєкторії, а не обов’язково власника всього епізоду. Історична реалізація допускала інший setter для виходу, але сама не доводила його належності. Перенесення її без перевірки не вирішує безпеку й відмінність setter/Writer. Достовірний контракт допуску іншої траєкторії та кореляції Writer залишається відкритим; див. останній розділ.

**Уточнення моделі:** фізичне завершення чи знищення компонента не є необхідною передумовою завершення його участі в корекції. Визначено фазові умови й межу наявного доказу в останньому розділі; для продовження episode за іншим setter потрібен контекстний зв’язок траєкторії, а не доказ смерті UObject. Семантичне розрізнення стороннього blend і відліків Writer при збіжних видимих фактах залишається відкритим, а не приховується під назвою «підтверджений».

Історична контрольна точка до нового журналу: Executor completed the user-authorized targeted Dialogue gate instrumentation.
The normal build.cmd artifact is ready for the user's game run with
[Diagnostics] Enabled=true. No game, installation, Git or article action was
performed. Functional ownership, lifecycle, D1 and FOV transforms are unchanged.

### Targeted diagnostic evidence

- DIALOGUE_GATE_TRACE records rejected/foreign setters and suspension changes,
  selected versus captured policy, gate reasons, identities and writer IDs.
- Sampled Writer decisions correlate with the actual post-store readback when
  the validated post-store hook is available. A shared sequence orders records
  under the existing camera gate. The existing asynchronous operation log
  carries them. Repeated gates are sampled sparsely and the session is capped
  at 512 decisions with a limit marker. Queue losses retain existing reporting.
- Targeted production-adapter checks passed 4/4 with Diagnostics OFF/ON,
  including foreign setter, suspended Writer, selected/captured policy and
  correlated post-store. [Targeted log](../../build-artifacts/dialogue-contract-audit/dialogue-gate-target.log).
- build.cmd succeeded. Artifact STALKER2CameraTweaks.asi, 3790848 bytes,
  SHA-256 B167E5811DFDC66C0073696D76D9E237B896A2EBC9D856A7B003FAA0EBA13391.
  [Build log](../../build-artifacts/dialogue-contract-audit/dialogue-gate-final-build.log).
- Runtime cause remains unconfirmed until the user supplies a game run.
  Missing post-store hooks, sampling limits and queue drops limit observation.

### Previous repair and review history

### D1 and D2 repair

- A foreign ordinary setter on the same receiver now suspends ordinary Writer
  correction and revokes pending scope effects. It retains the confirmed
  lifecycle and policy. A valid setter from the confirmed owner restores
  eligibility. Writer does not infer provenance from numerical FOV equality.
- Disabling Gameplay still processes its existing restoration/deferral path.
  Both physical Writer branches preserve the independently admitted ordinary
  Dialogue transform when Gameplay stops. No Gameplay HorPlus is applied while
  disabled. Provider continuation remains on its separate path.
- Added production-adapter regressions for A/B/A ownership, a delayed Writer,
  equal numeric samples and distinct output buffers, plus first and subsequent
  Writer samples after disabling each Gameplay mode. The native-store fixture
  now writes to the separate RBX+30h buffer and invokes the real post-store and
  post-process observers before checking the result. This is a simulated
  MOVSS boundary, not execution of the full game pipeline.

### Evidence

The new ownership and Gameplay-disable tests failed against the previous
candidate where applicable. The final targeted run passed 17/17 Dialogue CTest
cases with Diagnostics OFF/ON. The independent numeric mutation controls
(swapped Adaptive/Reduced, bypassed mapping, double mapping) failed at the
final-store assertion in all 12 combinations. The canonical non-graphics run
passed 64/64 runner invocations, with one hardlink subcase skipped due to Windows
error 5. WARP and the graphics-only subcase were omitted.

Endpoint results below use a native target of 70 degrees and a 32:9 viewport.
Values are expected / observed, in degrees. OFF and ON agree within the test
tolerance. The recorded baseline is 90.631874 degrees.

| Mode | Baseline 110 | Baseline 90 | Recorded baseline |
| --- | ---: | ---: | ---: |
| Native | 108.940712 / 108.940704 | 108.940712 / 108.940704 | 108.940712 / 108.940704 |
| Adaptive | 126.869896 / 126.869896 | 108.940712 / 108.940704 | 109.537308 / 109.537300 |
| Reduced | 134.591904 / 134.591904 | 118.281197 / 118.281197 | 118.836197 / 118.836174 |
| Disabled | 141.409317 / 141.409302 | 126.869896 / 126.869896 | 127.373734 / 127.373718 |

[Targeted checks](../../build-artifacts/dialogue-contract-audit/ownership-targets.log)
[Previous candidate failures](../../build-artifacts/dialogue-contract-audit/new-red.log)
[Numeric endpoints](../../build-artifacts/dialogue-contract-audit/final-fov.log)
[Mutation controls](../../build-artifacts/dialogue-contract-audit/repair-mutations-final-ownership.log)
[Canonical run](../../build-artifacts/dialogue-contract-audit/repair-canonical-final-ownership.log)

The fixtures do not establish native in-game causality for the reported
latency or every possible setter/Writer interleaving. No game acceptance has
been performed for this candidate.

## Earlier repair and review history

## Dialogue Writer repair and verification

The earlier stable path applied the Dialogue projection mapping before the
Gameplay transform. The current ordinary path had retained setter policy
preparation but routed independent primary Writer samples through Gameplay alone.
A setter argument is not evidence of the native Writer input. The recorded
70-degree inputs therefore received only HorPlus.

The ordinary native setter now keeps its native argument. The Authority routes
the confirmed ordinary lifecycle to the primary Writer, using the captured
baseline, native target, active policy, receiver, setter source, thread and
generation. A different receiver cannot inherit the policy; output buffers may
change for the same receiver. The ordinary mapping precedes Gameplay HorPlus
once, including return trajectories. Explicit prepared/corrected provenance
avoids repeating the corresponding transform. The separately joined provider
continuation retains its existing path. Lifecycle admission and epoch checks
remain in force. Unproven inputs do not gain Dialogue authority.

The native cutover fixture now feeds independent native Writer samples and
checks the simulated final native store and published proposal against a
double-precision optical reference. It covers the entry, intermediate samples,
exit, subsequent activation and successive selections, both Diagnostics modes,
16:9 and 32:9. The transition and callback models no longer assume a prepared
ordinary setter result. Adjacent Camera State fixtures were reviewed for that
assumption. Provider continuation remains separately covered.

### Final endpoint evidence

32:9, native target 70 degrees. Expected values are from the independent
projection formula; actual values are simulated final native stores. OFF and ON
agreed in every listed case.

| Native baseline | Policy | Expected | Actual OFF / ON |
| --- | --- | ---: | ---: |
| 110 | Native | 108.940712 | 108.940704 / 108.940704 |
| 110 | Adaptive | 126.869896 | 126.869896 / 126.869896 |
| 110 | Reduced | 134.591904 | 134.591904 / 134.591904 |
| 110 | Disabled | 141.409317 | 141.409302 / 141.409302 |
| 110 | Module off | 108.940712 | 108.940704 / 108.940704 |
| 90 | Native | 108.940712 | 108.940704 / 108.940704 |
| 90 | Adaptive | 108.940712 | 108.940704 / 108.940704 |
| 90 | Reduced | 118.281197 | 118.281197 / 118.281197 |
| 90 | Disabled | 126.869896 | 126.869896 / 126.869896 |
| 90.631874 | Native | 108.940712 | 108.940704 / 108.940704 |
| 90.631874 | Adaptive | 109.537308 | 109.537300 / 109.537300 |
| 90.631874 | Reduced | 118.836197 | 118.836174 / 118.836174 |
| 90.631874 | Disabled | 127.373734 | 127.373718 / 127.373718 |

### Verification

* Targeted CTest: 13/13 passed, each comparing Diagnostics OFF/ON.
  Camera writer transaction and separate provider continuation checks passed.
* Isolated negative controls swapped Adaptive/Reduced, bypassed the Writer
  mapping, and applied the mapping twice. Each failed the final-store assertion
  for both recorded policies with Diagnostics OFF and ON (12 expected failures).
* Canonical test.cmd -NonGraphics: 64/64 invocations passed. WARP and one
  graphics subcase were omitted under the project host-safety contract.
* Logs are in build-artifacts/dialogue-contract-audit/repair-canonical-last.log,
  final-targets-last.log, repair-mutations-final.log and
  final-fov-values-verified.log. These are offline results. Native game
  trajectory provenance and visual acceptance remain subject to a later
  authorized in-game check.


## Final FOV functional audit after in-game acceptance

Status: historical audit; repair and verification are recorded above.
Scope: user-authorized offline analysis and isolated test experiments. No
production source, ASI, game, Git or article changes.

### Evidence

The current game logs identify PID 23324 and main-log ASI SHA-256
`0CB19900F4B2B145EC32B82CB4201999B9ABC1DED694133BCD65C8D6F77DCE99`.
The startup log contains initialization milestones for the same PID, no FOV
measurements. The main log's POST_PROCESS records have correlated readback:

| Selected policy | Writer input | Actual after / post-process |
| --- | ---: | ---: |
| Reduced | 70.000000 | 108.940704 |
| Adaptive | 70.000031 | 108.940735 |

Both use RuntimeCombine, 32:9, DialogueLifecycleObserved,
GAMEPLAY_FOV_CHANGED, and matched post-store/post-copy evidence. The logged
policy is the selected setting, not a per-frame proof of the active snapshot.
The logs do not establish every setter/writer causal pairing.

### Contract and cause

The documented optical ratio is Z = tan(90°/2) / tan(70°/2). Native uses
the native target, Adaptive uses 2 atan(tan(G/2)/Z), Reduced uses
2 atan(tan(G/2)/sqrt(Z)), and Disabled preserves G. Native is an internal
legacy policy; the public cycle is Adaptive, Reduced, Disabled. Disabling
the entire module leaves native dialogue zoom available. Gameplay HorPlus
is a separate projection transform.

At G=90.631874°, native target 70°, and 32:9 viewport, the independent
expected endpoint values after HorPlus are 108.940710° Native, 109.537304°
Adaptive, 118.836193° Reduced and 127.373732° Disabled. At G=90°,
Native and Adaptive legitimately coincide. At G=110° the pre-HorPlus
targets are 70°, 90°, 100.155889°, 110° respectively.

Trace: settings select the policy; Authority captures it at activation;
TraceDialogueBoundary reads XMM6 and prepares XMM1 via
ProcessDialogueBoundary. The ordinary primary writer independently reads
XMM0. In lifecycle_authority_core.hpp:1843–1861 the ordinary
Dialogue route is assigned Gameplay ownership unless it is a joined
provider continuation. At 1945–1974 only that provider receives the
Dialogue target mapping. In camera_writer_transaction.hpp:1221–1241
the ordinary path therefore passes the native writer sample straight to
Gameplay HorPlus. The setter result is not proof of the writer's input or
final store. The observed 70° -> 108.9407° is precisely HorPlus(70°).

### Test evidence

Existing cutover fixture runtime_native_adapter_harness.cpp:2622–2628
feeds the setter's prepared memory value back into the writer and asserts
the setter endpoint captured before the writer. It checks selected/active
policy and notification, but not the writer's final numerical result.
Some other fixtures compute expected outputs with production
ResolveDialogueDestinationTarget, ReducedTarget or TransformProjectionSample.
The provider transition model does not represent the ordinary raw writer path.

An isolated test executable linked unchanged production objects with a
test-only harness copy using recorded native samples. At the writer endpoint
both Diagnostics modes returned 108.9407° for all three policies, where
the independent expectations were 109.5373°, 118.8362° and 127.3737°.
Module-off returned 108.9407° as expected for native zoom plus HorPlus.
The existing setter assertions passed before adding the writer assertion.
The test-only sequential exercise changed Adaptive -> Reduced -> Disabled ->
Adaptive, retained active snapshots until exit and captured the next selection,
while the raw writer endpoint remained 108.9407° in both Diagnostics modes.
The synthetic exit used an updated native return target; it is not a full game
replay.

A separate isolated object exchanged AdaptiveTarget and ReducedTarget.
The existing cutover tests failed in all four Adaptive/Reduced x OFF/ON
cases at the setter endpoint. Thus the simple swap is detected, but it
does not establish final writer correctness. Logs and test sources are under
`build-artifacts/dialogue-contract-audit/`. The real production source was
not edited.

### Repair plan

1. Keep the selected/active lifetime contract and existing identity gates.
   For a proven ordinary Dialogue writer, distinguish native samples from
   already prepared samples. Map the native trajectory from the captured
   baseline and native target to the active policy target in projection space,
   then apply the applicable Gameplay transform exactly once. Preserve
   pass-through and existing provider ownership for unproven or foreign input.
   Verify exit and rearm behavior; do not route unrelated Gameplay or cinematic
   samples through Dialogue.
2. Extend the existing native cutover fixture with independent numerical
   expectations at the final writer argument and simulated native store/readback.
   Feed the native writer trajectory independently of setter output. Cover
   endpoints, intermediate samples, exit, successive selection/activation,
   the legitimate G=90° equality, G=110° and recorded G=90.631874°,
   16:9 and 32:9, and Diagnostics OFF/ON. Keep provider coverage separate.
3. Require negative controls for swapped policies and bypassed writer mapping.
   Verify both fail at the final-output assertion, then run targeted and
   canonical checks on the repaired candidate before any production build.
   Build and in-game acceptance require subsequent authorization.

## Previous final review and production candidate

* Reviewed every production use of the Dialogue epoch. Policy selection advances
  the global epoch while the Dialogue lifetime epoch changes on enable-gate
  transitions. Disabling clears correction admission; a fresh enable invalidates
  old provider facts. The native Authority regression now also checks a
  disable/re-enable between arming and activation and successful fresh arming.
  Captured policy remains scoped to the active lifecycle; the next provider
  captures the latest selection. Identity and epoch checks remain intact.
* Found a redraw wake reservation bug in composition: the camera publication
  reserved the wake gate and then called a request path that reserved it again.
  The scheduled wake now dispatches once, and failed or unavailable posting
  releases the reservation. The presenter policy regression verifies dispatch,
  coalescing and rescheduling after handling. Settings notifications occur after
  the camera gate is released; setting-path publication suppresses its separate
  notification. Frame-local settings and semantic snapshots are refreshed
  after accepted changes.
* Camera State publication remains independent of the visible Overlay wake.
  Diagnostics controls observation, not the setting or provider decisions.
  No INI persistence changes were made. Synchronous persistence can still delay
  the calling render thread; the duration of the reported in-game stall and
  its cause are unmeasured.
* Targeted presenter and native Authority tests passed, as did eight Dialogue
  policy/Diagnostics cutover combinations. The earlier 64/64 canonical result
  remains prior evidence; the full suite was not repeated for this scoped fix.
* Production build completed through `build.cmd`. The 543-file input manifest
  was identical before and after the build. Evidence and logs are in
  `build-artifacts/camera-log-interleaved/dialogue-final-*` and
  `dialogue-production-build.log`. The published file matches the build output.
* Candidate `STALKER2CameraTweaks.asi`: version 4.1.0, 3,728,896 bytes,
  SHA-256 `0CB19900F4B2B145EC32B82CB4201999B9ABC1DED694133BCD65C8D6F77DCE99`.
  No game was launched and the artifact was not installed.

The previous stable contract in
`V4_01_UNIFIED_DIALOGUE_POLICY_SELECTION_2026-11-15.md` and
`research/completed/DIALOGUE_POLICY_SNAPSHOT_TASK_PLAN.md` captures a policy
for a lifecycle. The next activation uses the new selection. Disabled preserves
the Gameplay FOV; disabling the Dialogue module leaves native zoom in control.
The current fix preserves that contract.

### Confirmed defects and changes

* A policy selection advanced the Dialogue epoch after provider arming.
  The provider's captured epoch then failed its production join and the
  setter/writer could not complete admission. The added native Authority
  regression failed before the repair and passed afterward. Policy selection
  still advances the global settings epoch; the Dialogue lifetime epoch advances
  on enable-gate changes. The existing epoch and identity checks remain in place.
  The armed policy is retained through activation and the next provider captures
  the new selection.
* Overlay controls used a frame-local settings and semantic snapshot taken
  before the mutation. Successful changes now read both projections back from
  Runtime, including adjacent controls. Changed settings notify the existing
  redraw path once after the camera gate is released. The camera publication
  on that setting path suppresses its separate notification.
* The visible menu normally receives compositor ticks and input wakes.
  A stale frame snapshot alone explains at most the remainder of that render
  when frames continue. INI persistence is synchronous on the caller, including
  the Overlay render thread. It can wait for the persistence mutex, file reads,
  FlushFileBuffers and write-through replacement. The camera gate has already
  been released. Snapshot reads acquire the camera gate and can contend with
  camera work. Logging publication uses the existing queue; no measured
  increase in gate hold time or specific stalled frame is established.

### Verification

* Production Authority native provider regression: RED before the epoch fix,
  GREEN afterward. Covers selection before and between arming and admission,
  active snapshot retention, next provider with Disabled, and Diagnostics OFF/ON.
* Production runtime cutover fixture: eight policy/Diagnostics combinations
  passed, including shared settings mutation, selected readback and one
  post-gate wake per change. The two input surfaces use the same settings API;
  physical hotkey dispatch and visual frame presentation were not measured.
* Full canonical `test.cmd`: 64/64 invocations passed, WARP not omitted.
  One hardlink subcase was skipped under the filesystem sandbox (error 5);
  the isolated config persistence rerun outside that restriction passed it.
  Logs are under `build-artifacts/camera-log-interleaved/dialogue-*`.
* No game was launched and no production ASI was built or installed.

The provider defect is a demonstrated failure mechanism. Its contribution to
the reported in-game symptom, the duration of the rendering stall, and a shared
cause for both symptoms remain unestablished.

## Earlier analysis

## Evidence and scope

Analysis only. Reported session PID 20284, ASI SHA-256
`576755724D2F90006F17215663EC97887DD11A44914704D53801452DEB02D00A`.
The installed log matching that PID and hash contains state commits for Reduced,
Adaptive, Disabled, Adaptive and Disabled at 13:51:46.558, 13:51:53.669,
13:52:06.089, 13:52:17.961 and 13:52:19.614 respectively. The dialogue epoch
advances from 0 through 4. Hotkey dispatch was disabled in that session.
The next recorded dialogue activation is at 13:53:31.855. Log timestamps do not
measure when a frame became visible or when the setting was applied.

## Findings

* The Overlay takes settings and semantic snapshots before drawing controls.
  The dialogue combo applies its change but does not update the frame's local
  setting snapshot. The active status comes from the earlier semantic snapshot.
  See `renderer_runtime.cpp` around lines 2138, 2284 and 2440.
* `ApplyRuntimeSetting` in `runtime.cpp` applies under the camera gate and
  publishes state on change. The Authority updates the selected policy and
  dialogue epoch synchronously in `lifecycle_authority_core.hpp` around 2480.
  Persistence follows the mutation in `runtime_settings.hpp`. Hotkeys use the
  same mutation path. No next camera event is required to read the selection.
* An active dialogue retains the policy captured on activation, as implemented
  in `dialogue_boundary_transaction.hpp` around 389 and 455. A new accepted
  dialogue captures the then-selected policy. Disabled leaves the native FOV
  uncorrected; its prepared baseline argument is expected. Selected and active
  policies therefore can legitimately differ during a dialogue.
* `PublishAuthorityCameraState` notifies the Overlay when
  `SnapshotSemanticsChanged` is true. The comparison in
  `camera_state_snapshot.cpp` includes active-policy validity, but not the
  selected or active policy value. A setting-only change can therefore publish
  without a redraw notification. Overlay hotkeys separately publish a
  notification that requests redraw. Visible rendering also uses the compositor
  clock or event-driven fallback in `composition_runtime.cpp`. The missing
  notification is a possible stale-display path, not proof of a prolonged
  delay in this session.
* Provider arming captures the dialogue epoch; the causal join rejects an arm
  whose epoch no longer matches (Authority around 1109 and 1458). This protects
  against stale facts. Changing policy between arm and activation can invalidate
  that arm. Whether the reported transition used this path is not established
  by the available log.

The two symptoms have plausible separate mechanisms. The code establishes
selected-versus-active policy lifetime and a conditional redraw gap. The log
does not establish a common cause or demonstrate the duration of UI delay.

## Offline checks

The existing Authority cutover harness passed adaptive, reduced, disabled and
module-off cases with Diagnostics ON and OFF. These cases exercise preselected
policies and expected setter outputs. They do not reproduce the reported UI
latency or establish behavior for a mutation between provider arming and
activation. The legacy policy-snapshot fixture characterizes retained active
policy and next-dialogue selection, and is not proof of revision-3 coverage.
No game, build or production code change was performed.

## Additional Overlay log

The supplied Overlay log is from the same PID 20284. Its visible intervals
include 13:51:51.106–13:51:59.343, 13:52:03.899–13:52:07.536 and
13:52:16.164–13:52:21.527. The main-log policy commits at 13:51:53.669,
13:52:06.089, 13:52:17.961 and 13:52:19.614 fall within those intervals.
This supports the selection reaching the Authority while the menu was visible.
The Overlay log records compositor clock readiness and successful redraw posts,
but contains no per-frame selected-policy, rendered-label or presentation
acknowledgement. It cannot measure the visible delay or prove that a particular
redraw was missed. Absence of a redraw log line is not proof of no redraw.
The later cinematic transitions and subsequent Disabled dialogue do not
establish the behavior of every intermediate selected policy in-game.

## Proposed repair and acceptance

1. Preserve the active dialogue policy through its lifecycle. Make the Overlay
   clearly distinguish the selected policy from the currently active policy
   when they differ. Refresh the local selection after an accepted mutation;
   keep semantic status sourced from Authority.
2. Use the existing redraw notification for actual settings changes when the
   camera-state comparison cannot represent them. Dispatch after releasing the
   camera gate. Verify the Overlay and hotkey paths without depending on a
   subsequent camera event. Avoid extra notifications for rejected or unchanged
   mutations.
3. Exercise the existing production Authority fixture with policy changes
   before arming, between arming and activation, while active, and after exit.
   Verify the selected epoch, active snapshot, setter argument and the next
   valid activation for Native, Adaptive, Reduced and Disabled. Preserve stale
   arm rejection; change the handoff only if a failing production-path case
   establishes a defect.
4. Verify selected versus active presentation, redraw on setting-only changes,
   and Diagnostics ON/OFF parity with the existing harnesses. Keep logging
   timestamps separate from application and rendering evidence. No timers,
   forced refresh loop or lifecycle reset.

## Незалежне фінальне рев’ю поточного кандидата

**Рішення Analyst — виправлення за рев’ю. Кандидат не готовий до production-збірки чи ігрового приймання.** Числове виправлення для підтвердженої звичайної траєкторії працює у перевірених випадках. Два суміжні шляхи порушують чинний контракт. Запис підготовлено для кандидата в цьому checkout. Виконано статичне рев’ю коду, контрактів, фікстур і журналів. Штатні прогони не повторювалися.

### Причина і перевірений шлях

- Попередній запис `70° → 108.940704°` на 32:9 узгоджується з Gameplay HorPlus від нативного відліку. Підготовлений аргумент setter не є джерелом усіх значень primary Writer. Попередній відтворюваний контрприклад з незалежним Writer підтверджує пропуск політики в старому production-шляху. Він не доводить походження кожного ігрового відліку, причину давнього нестабільного запуску або причину затримки Overlay.
- Overlay читає й змінює вибраний режим через спільний Runtime settings API, hotkey використовує той самий вхід. Зміна вибору готує наступну активацію. Редуктор захоплює активну політику при підтвердженні звичайної траєкторії. У поточній архітектурі її застосовують у фізичній гілці Writer. Для звичайного нативного setter `XMM1` зберігається. Writer приймає `RSI` як receiver, `RBX` як буфер і поточний `XMM0`; остаточний аргумент повертається до нативного `MOVSS [RBX+0x30], XMM0`. Математичний порядок у підтвердженому випадку відповідає продуктовому контракту: проєкційне відображення Dialogue, потім застосовний Gameplay HorPlus. [Overlay](../../src/overlay/presenter/renderer_runtime.cpp:2448), [Runtime Writer](../../src/plugin/runtime.cpp:7764), [порт Writer](../../src/plugin/lifecycle_authority_writer_port.hpp:37), [нативна інструкція](../../docs/SUPPORTED_BUILD_MANIFEST.md:49)
- Lifecycle Authority лишається єдиним власником рішення. Окремий provider-контур зберігає причинний join, кореляцію підготовлених значень і власні гейти. Діагностичний readback передається окремо від дозволу корекції. Послідовне перемикання політик після підтвердженого виходу, збереження поточного знімка та коректне відображення при 16:9 мають офлайн-докази. Глобальна перебудова архітектури не потрібна.

### Блокувальні знахідки

| ID | Порушення і відтворюваний шлях | Вимога до виправлення |
| --- | --- | --- |
| D1 | **Сторонній setter на тому самому receiver успадковує корекцію через Writer.** Після активації A сторонній B із тим самим receiver і потоком потрапляє в `ForeignSetterIgnored`. Гілка залишає старого власника й не передає до Writer факт протилежного походження. `ProcessNative` не позначає джерело конкретного відліку, `BindNativeWriterFacts` під час активного Dialogue залишає його `Unknown`, а `ordinaryContinuation` допускає `Unknown` з тим самим receiver, потоком і поколінням. Отже, після B нативний Writer може отримати політику A без передачі володіння. Для A `Reduced`, baseline 110°, цілі 70°, валідного Writer з 95° і 32:9 це приблизно **138,5161°** замість **130,7688°** від незалежного Gameplay HorPlus. Це статичний контрприклад, а не підтвердження, що він стався у грі. [Відхилення setter](../../src/plugin/lifecycle_authority_core.hpp:1428), [допуск Writer](../../src/plugin/lifecycle_authority_core.hpp:1869), [прив’язка фактів](../../src/plugin/lifecycle_authority_core.hpp:2149) | Розділити чинне володіння й дозвіл коригувати окремий відлік. Відомий сторонній виклик і неоднозначна послідовність після нього не повинні спадкувати політику A. Зберегти власника, фазу та політику A, чинну нативну поведінку незалежного Writer і можливість продовжити корекцію після достатнього підтвердження чинного власника. Не вимагати числового збігу setter і Writer для звичайної незалежної траєкторії. Не вводити нативну передачу володіння або реєстр об’єктів. |
| D2 | **Зміна тільки Gameplay може забрати чинну корекцію Dialogue.** `GameplayEnabled(false)` ставить `disablePending`, не завершуючи активний Dialogue. У стабільному Gameplay гілки `NoAction` і успішного відновлення аспекту встановлюють `stopWriter=true`. І HorPlus/RuntimeCombine, і AspectRecalculation повертаються до розрахунку `ResolveOrdinaryDialogueWriterFov`. Припустимий перший Writer після вимкнення Gameplay тому отримує 70° навіть коли чинний Reduced при baseline 110° має дати близько 100,1559° без HorPlus. Шляхи очікування чи відмови можуть продовжити цю залежність. [Зміна Gameplay](../../src/plugin/lifecycle_authority_core.hpp:2416), [stopWriter](../../src/plugin/camera_writer_transaction.hpp:1025), [HorPlus / RuntimeCombine](../../src/plugin/camera_writer_transaction.hpp:1127), [AspectRecalculation](../../src/plugin/camera_writer_transaction.hpp:1356) | Відділити припинення фізичного ефекту Gameplay від дозволу на вже підтверджену політику Dialogue. При валідному відліку і чинній політиці Dialogue застосовується самостійно. Непідтверджений аспект не дозволяє HorPlus. Не змінити відновлення аспекту, відмови Gameplay, Cinematics або provider. |

### Якість і межі тестування

- Числовий еталон `ExpectedDialogueWriter` незалежно обчислює проєкції у `double` і не викликає production-функції. Базові 90° та 110° доповнено значенням 90,631874° з аудиту. Значення траєкторії між кінцями синтетичні. Вони перевіряють математичне відображення та незалежність Writer від підготовленого setter. Рівність Native й Adaptive при G=90° є правильною. [Еталон і фікстура](../../tests/plugin/runtime_native_adapter_harness.cpp:2502)
- Ізольовані мутації справді змінюють політику на межі Writer, обходять мапування або застосовують його двічі. У 12 випадках логи показують відмову саме на числовій перевірці виходу. Однак вони не перевіряють, чи production відрізняє вже підготовлене значення від чужого нативного Writer. У нових production-адаптерах первинний Writer не приймає підтвердженого походження від конкретного setter, а перевірка `PreparedDialogue` сама по собі не закриває D1. Чинна регресія `ExerciseDialogueLifetime` для чужого setter перевіряє `prepareArgument`, власника й фазу, але Writer-лямбда повертає результат порту без підготовленого за посиланням аргументу та не надає фізичних операцій читання. Перевірка чужого **receiver** у cutover не дорівнює перевірці іншого setter на тому самому receiver. [Мутації](../../build-artifacts/dialogue-contract-audit/run-repair-mutations.py), [результати мутацій](../../build-artifacts/dialogue-contract-audit/repair-mutations-final.log), [перевірка контрприкладу](../../tests/plugin/lifecycle_authority_m1_harness.cpp:1342)
- Фікстура порівнює production-аргумент Writer та опубліковану пропозицію з незалежним числом. Потім вручну копіює `XMM0` у **вхідне поле receiver +0x230** та читає його назад. Це доказ числового аргументу, але не доказ кінцевого нативного запису до **буфера RBX +0x30** і не перевірка подальшого post-helper для цієї звичайної траєкторії. У тому самому harness вже є шаблон виконання реального `MOVSS` під SafetyHook. [Симульований запис](../../tests/plugin/runtime_native_adapter_harness.cpp:2655), [фікстура точного MOVSS](../../tests/plugin/runtime_native_adapter_harness.cpp:2934)
- Логи підтверджують 13/13 цільових CTest з OFF/ON, 12 негативних контролів і 64/64 штатні виклики в режимі NonGraphics, з одним пропуском hardlink через Windows error 5. WARP і графічну підфікстуру нативного адаптера пропущено. Порівняно з відбитками попередньої збірки scope останнього виправлення містить тільки два заголовки production камери, чотири файли фікстур і CMake. Графічний шлях цього виправлення не зачеплено. Пропуск WARP сам по собі не блокує приймання Dialogue Writer. Він залишає відкритою перевірку фактичного показу кадру і не додає доказу щодо повідомленої тривалості затримки Overlay. [Цільовий набір](../../build-artifacts/dialogue-contract-audit/final-targets-last.log), [штатний набір](../../build-artifacts/dialogue-contract-audit/repair-canonical-last.log), [попередній маніфест](../../build-artifacts/camera-log-interleaved/dialogue-final-inputs-after.sha256)

### Умови повторної передачі

1. У межах чинного виправлення перевірити D1 через реальний production-вхід за трьома послідовностями: A → A Writer; B → Writer на тому самому receiver, потоці й поколінні; A після B. Виконати з Diagnostics OFF та ON, з різними вихідними буферами і з числовим збігом FOV для A/B. Перевірити кінцевий аргумент/вихід, власника, фазу й політику. Додати суміжний випадок для Writer, який приходить із запізненням після відхиленого виклику. Без нового доказу не послаблювати консервативну чинну межу володіння.
2. Для D2 перевірити вимкнення тільки Gameplay під час підтвердженого Reduced із валідним нативним Writer. Перевірити перший і наступний відліки, зокрема нативне відновлення аспекту та відкладення фізичної зміни. Завершення чи зміна режиму Dialogue діють за попереднім контрактом. Зберегти наявні контрприклади подвійної корекції та provider continuation.
3. Постановку і числові очікування залишити незалежними від production. Кінцеве підтвердження Writer має читати його окремий вихідний буфер після нативного або коректно симульованого `MOVSS [RBX+0x30]`. Якщо перевіряється лише ця межа, окремо назвати, які пізніші операції гри лишаються поза фікстурою. Показати чутливість нових регресій до поточного кандидата і виконати потрібні цільові перевірки виправленої версії.

Межі рев’ю: причина давнього невдалого запуску, досяжність нативної заміни setter без завершальної події та величина затримки Overlay у грі залишаються невстановленими. Ці питання не додають блокувальних критеріїв до поточного ремонту. Production-код, артефакти, статтю та Git у цьому рев’ю не змінювали.

### Відбитки цільових файлів розглянутого кандидата

```text
a65d86d85a4c97de1674b0e7dbf3d7b0ad95a6a8435efb79220a4980df1db87d  CMakeLists.txt
e52670fb79ede02c3be62ff7c8e733b3e3334116cfe27277e6fcb29971014e65  src/plugin/camera_writer_transaction.hpp
9e760c301dfd1b10f71855229f4d9fe0a69cabb6a748733e5a52ceefb32357bc  src/plugin/lifecycle_authority_core.hpp
5fd0f05e4f6215b5d37960d86841a752b96d9dd2d0d73defa593276194108a07  tests/plugin/lifecycle_authority_callback_model.hpp
425a9e89be4ddba64243ad8aa7e45ae604f0cd2d119467f684a32700c8a8749d  tests/plugin/lifecycle_authority_m1_harness.cpp
9260e6cadb2f0504c7e2333db679fdc692bff9b4b45c6aaad4779c7abf7b57ac  tests/plugin/lifecycle_authority_transition_model.hpp
b297316be2588698ca555a11bdff37a8bd8750f3e92070846856d41637d2a7cf  tests/plugin/runtime_native_adapter_harness.cpp
```

## Незалежне рев’ю D1 та D2

**PASS — кандидат готовий до production-збірки та ігрового приймання.**

D1: сторонній setter призупиняє корекцію Writer, зберігаючи lifecycle та політику. Валідний виклик власника відновлює допуск. D2: обидві фізичні гілки зберігають Dialogue-мапування під час зупинки Gameplay, без HorPlus. Provider використовує окремі identity та epoch gates.

Цільові фікстури охоплюють A/B/A, delayed Writer, однаковий FOV, різні буфери та перший і наступний Writer після вимкнення Gameplay у трьох режимах. MOVSS змодельовано записом у RBX+0x30 з викликом post-store/post-process observers. Повний pipeline гри залишається поза фікстурою. Незалежний оптичний еталон і 12 негативних контролів перевіряють кінцевий вихід.

Підтверджено 17/17 цільових CTest, 12 очікуваних відмов мутацій та 64/64 canonical викликів. У RED ownership і RuntimeCombine disable падали на відповідних перевірках. Два інші режими у RED зупинялися на попередній базовій перевірці, тому чутливість саме їхніх disable assertions окремо не доведена. У фінальному прогоні всі три режими пройшли. WARP і графічний підсценарій пропущено, а hardlink пропущено через error 5. WARP не є блокером для цього Dialogue Writer.

Ігрове приймання залишається відкритим. Повний набір під час рев’ю не повторювався.

## Analyst: повторний аналіз після ігрового спостереження

**Рішення:** історичний PASS не поширюється на спостережений lifecycle і відкликаний. Підтверджено вразливість D1 до невизначено тривалого призупинення; конкретний внутрішній тригер 2068 → 2069 залишається невстановленим. Ігрове приймання відкрите, нової production-збірки цим записом не дозволено. Користувач доручив лише аналіз, перегляд контракту та оновлення цього плану; без змін production-коду, гри, Git і статті.

### Межі runtime-доказу

Повністю переглянуто `E:/Steam/steamapps/common/S.T.A.L.K.E.R. 2 Heart of Chornobyl/Stalker2/Binaries/Win64/STALKER2CameraTweaks.log`, SHA-256 `DA1FD7996CD2AE04095D42F942822FBE46E60F19FC658EA2C016CF4E0037712B`. У файлі два PID; потрібний PID 33124 повідомляє ASI SHA-256 `822104404DF9E43AA74B8FD87E48AD45DCEBC318B38BC1FD7D736DF500DA4AF7`. Для цього процесу активація setter зафіксована з baseline 90.6382828°, target 70° і confirmed source `0x23b686004e8`. Writer 2016 записав Reduced 118.841805° при вході 70°; підсумок repeat охоплює до 2068. Наступний Writer 2069 при 70.0166321° записав 108.957436°, що відповідає Gameplay HorPlus без заявленої Reduced-корекції. Receiver, output, thread, generation, aspect і виведений режим у цих записах однакові; post-store і post-process підтверджують записані значення. Надалі в журналі є Active Dialogue та налаштування Adaptive, Reduced і Disabled; самі назви в стані не доводять застосування відповідної активної політики. Час окремих спостережень береться з `observedFirstUtc`, а не з порядку асинхронного виведення.

Останній надрукований setter sample 70.094215° не доводить, що setter більше не викликався: у [TraceDialogueBoundary](../../src/plugin/runtime.cpp:5889) зразки близько до цілі не обов’язково журналюються; `ForeignSetterIgnored` повертається до журналювання. Повідомлення `CAMERA_OPERATION_LOG_DROPPED` та `LOG_LIMIT_REACHED` у цьому файлі не знайдено, але це не усуває вбудованих прогалин спостереження. Поле `continuation` у POST_PROCESS не є записом `ordinaryContinuation`; за ним не можна визначити цей gate. Окремий успішний Writer не доводить коректності решти lifecycle.

### Фактична логіка й висновок про D1

На [setter](../../src/plugin/lifecycle_authority_core.hpp:1404), після базової валідації callback та scope/receiver, для підтвердженого ordinary lifecycle в Active, Exiting або RearmPending без provider/arming розбіжність callback source, thread **або** generation дає `ForeignSetterIgnored`, встановлює `ordinaryWriterSuspended` і відкликає ефекти scope; при цьому phase, owner та policy зберігаються. Ця гілка передує перевірці `sourceRelationValidated` і читабельності/валідності target. Значення input не доводить походження Writer.

Відновлення цього прапорця здійснюється лише валідним викликом підтвердженого setter із підтвердженою receiver identity та читабельною валідною ціллю, новим `AcceptedStart` або завершенням/retire scope ([код](../../src/plugin/lifecycle_authority_core.hpp:1505), [retire](../../src/plugin/lifecycle_authority_core.hpp:2380)). Самі повторні Writer, зміна вибраного режиму чи сплив часу його не знімають. Жодної доведеної нативної гарантії повторного виклику A після B у коді або наданому журналі немає. Отже, у допустимій за моделлю послідовності A активний → B → довільна кількість Writer без подальшого A поточне призупинення може тривати необмежено при активному lifecycle. Це підтверджений механізмом дефект живучості контракту; фактичну появу саме B у зазначеному ігровому переході не доведено.

У [ordinaryContinuation](../../src/plugin/lifecycle_authority_core.hpp:1869) також потрібні engine і ordinary route без provider/arming, відповідний receiver і scope, відсутність активної катсцени та pending recovery, фаза Active/Exiting/RearmPending, знятий suspended, ненульові source/thread, збіг thread і generation, output object, `sourceRelationValidated`, identity tracker та допустиме provenance. Додатково для мапування потрібні armed/enabled Dialogue, відповідна активна policy, валідні baseline і target, допустимий інтервал та Coordinator Gameplay ([мапування](../../src/plugin/camera_writer_transaction.hpp:1094), [інтервал](../../src/dialogue/dialogue_fov.cpp:38)). Втрата будь-якої з відповідних умов може прибрати мапування; видимий лог не фіксує повний набір. `70.0166321°` перебуває всередині інтервалу 70°–90.6382828° з допуском 0.25°, тому сам цей поріг не пояснює зміну за умови незмінних правильних параметрів мапування.

Попередній D1 правильно вимагав не застосовувати політику A до доведено стороннього відліку, але помилково ототожнив це з правом призупинити всі наступні Writer на scope до повторного A. Відхилення setter B і встановлення походження кожного наступного Writer — різні питання; B сам по собі не доводить, що довільний пізніший Writer належить B, так само як активний lifecycle не доводить, що конкретний Writer належить A. Потрібен перегляд контракта на підставі нативно обґрунтованого зв’язку подій і гарантії живучості; просте безумовне застосування A до всіх Writer знову відкриє початковий контрприклад D1. Наявних даних поки недостатньо для вибору безпечного способу розрізнення таких відліків. Таймери, припущення за FOV і автоматичне відновлення не схвалені.

### Чому перевірки та рев’ю пропустили

[Фікстура](../../tests/plugin/runtime_native_adapter_harness.cpp:2864) сама створює послідовність A → B → два Writer → A та очікує Gameplay-only для обох Writer після B; повернення A примусово задається тестом. Вона не підтверджує, що другий delayed Writer належить B, і не перевіряє довільну кількість Writer без A та завершення нативної анімації при активному Dialogue. Окремі синтетичні буфери, значення FOV, thread і явна послідовність викликів — параметри моделі, а не запис ігрових гарантій. Числові та мутаційні перевірки чутливі до заданих очікувань, але не перевіряють їх відповідність реальній причинності й живучості. Результати 17/17, 12/12 і 64/64 залишаються дійсними лише для своїх сценаріїв.

У незалежному рев’ю Analyst прийняв A/B/A як достатнє підтвердження D1 і не поставив питання, чи гарантоване повернення A та як розрізнити подальші Writer. Це недолік і контракту, і рев’ю; висновок про готовність був надто широким. Без runtime gate evidence не можна чесно оголосити встановленою першопричину саме конкретного переходу або стверджувати, що виправлення D1 стало його тригером.

### Мінімальна цільова діагностика, якщо наявних доказів недостатньо

Для зіставного майбутнього запуску, лише після окремого рішення про інструментацію, потрібен обмежений корельований запис змін стану і Writer: один спільний впорядкований sequence під наявним serialized gate; для всіх setter, включно з відхиленими, — scope/receiver, callback source, thread, generation, фаза, причина відхилення, suspended до/після та результат перевірок identity/target. Для Writer — transaction ID, ті самі ідентичності, причина кожного невиконаного gate `ordinaryContinuation`, armed/enabled, captured policy, baseline/native target/exitStart та provenance, selected owner, вхід, запропонований і фактичний post-store FOV. Логувати переходи gate і перший Writer після зміни, а не необмежений потік; окремо фіксувати втрати записів. Не розіменовувати прострочені адреси та не робити діагностику авторитетом. Ці дані повинні розрізнити suspended, втрату identity/thread/generation, зміну armed/policy та відмову мапування; відсутність спостереження не вважати доказом відсутності виклику. Інструментація й додатковий запуск не виконані та цим записом не дозволені.

## Analyst: runtime-підтвердження втрати живучості, PID 22248

Наступний цільовий журнал має SHA-256 `D41547522718FD3CA85F39E17DD78764FECA75F8ACF1ABBB02030EF1CFCFFF0F`. PID 22248, ASI `B167E5811DFDC66C0073696D76D9E237B896A2EBC9D856A7B003FAA0EBA13391`, Diagnostics ON; це інструментований артефакт, окремий від ASI PID 33124 у попередньому журналі. Ініціалізація Gameplay, Cinematics і Dialogue успішна. Ці записи замінюють попереднє припущення про можливість призупинення фактичним спостереженням **у новому запуску**, але не відтворюють і не доводять внутрішній перехід старого PID 33124, де gate trace був відсутній.

- На вході підтверджено ordinary setter `0x1c983a0eb88`, receiver `0x1c98861d9c0`, thread 7192, покоління 0, captured Disabled; Writer допускається.
- Перший чужий source `0x1cba821d0e8` має target 90.6557388° та input 70.0200882°; trace seq 11 фіксує `foreign-source`, `suspended=0->1`. Наступний Writer 1776, trace seq 12–13, має ту саму вхідну величину, `writer-suspended`, `continuation=0` і фактичний post-store 108.960922°. Ці події підтверджують конкретний механізм втрати допуску у цьому прогоні.
- Потім на тому самому receiver з’являються інші sources з відліками, що відповідають входу й поверненню: `0x1cb27571a48` (ціль 70°), `0x1cb27405708` (ціль 90.6557388°), згодом `0x1c81258dc28` і `0x1c986219ea8`. Authority лишає початковий source і Active phase; принаймні через ~15 секунд trace все ще показує suspended. Вибір Adaptive зафіксований вже о **19:50:34.216**, а 19:50:36.120 — перший наведений відхилений setter після цього вибору. Writer показує selected Adaptive, captured Disabled, armed=1, identity/thread/generation match, але suspended=1 і continuation=0.
- Сам факт, що selected відрізняється від captured всередині одного lifecycle, відповідає чинному правилу вибору для наступної активації; дефект полягає в тому, що lifecycle залишається захопленим, наступні sources не можуть пройти штатну активацію, а Writer залишається призупиненим. На setter trace нулі полів writer gate не слід читати як невдалу перевірку identity: це інший stage.

Наявний лог підтверджує практичну появу кількох setter для однієї камери й невідновлення Authority у цій послідовності. Він **не** підтверджує фізичного знищення A, його невалідності, зміни власника нативного слота або того, що відбулася саме раніше досліджена гілка заміни непридатного компонента: компоненти нових blend можуть виникати й після штатного очищення слота. Окрема статична перевірка показала, що просте очищення слота саме по собі не є завершенням Dialogue, а адреса не забезпечує захисту від повторного використання. Див. [дослідження нативного життєвого циклу](../reports/DIALOGUE_SETTER_LIFETIME_TERMINATION_2026-12-21.md).

Наступний аналіз має вирішити контракт завершення попереднього ordinary Dialogue і допуску нового на підставі доказів, що відрізняють штатні послідовні blend від сторонніх або конкурентних викликів; зберегти захист від D1, provider/recovery та повторного використання адрес. Перевірити, чи існуючі нативні події й раніше вивчена прив’язка дають цей зв’язок; не підміняти його самим фактом нової адреси чи однією числовою траєкторією. Якщо наявних доказів не вистачить, визначити конкретний відсутній зв’язок перед пропозицією інструментації. Попередню вимогу зібрати gate trace виконано; повторювати її або досліджувати FOV-формули без нових підстав не потрібно. Код, гру, Git і статтю в цьому аналізі не змінено.

## Analyst: історичне порівняння життєвого циклу Dialogue

### Джерела й межі ідентифікації

Без операцій Git звірено збережений знімок вихідного коду `build-artifacts/overlay-frame-pacing-2026-10-12/source` і його [маніфест](../../build-artifacts/overlay-frame-pacing-2026-10-12/source_manifest.json): `dialogue_boundary_transaction.hpp` SHA-256 `ABE2BAFEF58FFDB24286DF610157E10E17B4B4711A57B92513C2E031F6034D5D`, `dialogue_state.cpp` SHA-256 `7071626D3F94F64D155E244FCE3FA665549F2C7AD4AF0028067FFF0B409DDCAA`. Це конкретний перед-Authority знімок від 12 жовтня; його точну тотожність певному публічному релізу або ігрово прийнятому ASI цим аналізом не встановлено. Окремий [історичний запис тестування](../../build-artifacts/runtime-decomposition/baseline/files/TESTING_AND_RESEARCH.md) описує попередній candidate 2.0.1 і раніші ігрові перевірки 2.0.4, зокрема режими, відновлення й два послідовні діалоги. Це підтверджує спостережену працездатність названих сценаріїв, але не тотожність їхнього бінарника з жовтневим snapshot і не відсутність інших дефектів.

Для стану безпосередньо перед останньою серією використано зафіксовану [редакцію 3 і результати перевірок](DIALOGUE_AUTHORITY_LIFECYCLE_REPAIR_2026-12-21.md), а також фактично збережену legacy-галузь `RUNTIME_LEGACY_LIFECYCLE_CHARACTERIZATION` і спільний reducer у поточному джерелі. Legacy-галузь є характеристикою збереженого коду, а не побітовою копією конкретного релізу 4.1. Поточний candidate, source та PID 22248 звірено за записом вище. Відокремлювати спостереження в грі від висновків із коду.

### Порівняння механізмів

| Механізм | Перед Authority, жовтневий знімок | Редакція 3 / поточна реалізація |
| --- | --- | --- |
| Вхід | Candidate захоплює baseline, source і target; послідовне зниження того самого source з незмінною ціллю підтверджує активацію. | Той самий загальний принцип кандидата, але стан і identity обмежені камерою/Authority; додані lifecycle, receiver і захисти provider. |
| Політика | При активації фіксується active policy; ordinary setter отримує перерахований аргумент `XMM1` перед нативним викликом; `Native` проходить без цього перетворення. | Редакція 3 також готувала ordinary setter; поточний ремонт залишає setter нативним і застосовує ordinary policy до незалежного Writer до Gameplay HorPlus. Provider — окремий шлях. Різниця між фізичними відліками setter і Writer підтверджує, що повернення старого запису аргументу саме по собі не відновлює кінцевий FOV. |
| Вихід і зміна source | У `Active` будь-який наступний валідний sample, що зростає, переводить стан у `Exiting` без перевірки збігу з source входу; повернення біля baseline запускає `RecoveryRearm` на source виходу. Продовження rearm потребує цього нового source і досягнення його цілі; інший source скасовує rearm. | Редакція 3 уже відхиляє інший ordinary source у підтвердженому lifecycle; endpoint у reducer додатково вимагає identity source входу. D1 додає загальне призупинення Writer при сторонньому setter. Отже, реальний source повернення не доходить до звичайної обробки виходу. |
| Повторна активація | Після завершення/скасування rearm стан скидається; наступний вхід захоплює нову policy. | Вихід, який приходить від іншого source на тому самому receiver, не звільняє old lifecycle; у PID 22248 наступні входи також відхилені. |

Прямі джерела: [перед-Authority reducer](../../build-artifacts/overlay-frame-pacing-2026-10-12/source/src/plugin/dialogue_boundary_transaction.hpp#L187), [перед-Authority Candidate і RecoveryRearm](../../build-artifacts/overlay-frame-pacing-2026-10-12/source/src/dialogue/dialogue_state.cpp#L99), [старий native callback](../../build-artifacts/overlay-frame-pacing-2026-10-12/source/src/plugin/runtime.cpp#L3700), [запис аргументу](../../build-artifacts/overlay-frame-pacing-2026-10-12/source/src/plugin/runtime.cpp#L3818), [поточний gate](../../src/plugin/lifecycle_authority_core.hpp#L1468), [поточний endpoint](../../src/plugin/dialogue_boundary_transaction.hpp#L478). Ідентифікація власника підтвердженого звичайного lifecycle з одним source стала явно обов’язковою в редакції 3, а D1 пізніше додав блокування Writer. Стверджувати, що проблема виникла саме при первинному впровадженні Authority, доступні порівняні матеріали не дозволяють.

### Що це означає для PID 22248

Лог показує вхід A до 70°, далі інший source B із target 90.6557° і зростанням від приблизно 70°, а згодом окремий новий спад C із target 70° і наступне повернення. Така послідовність узгоджується з раніше підтриманою моделлю різних джерел входу й виходу. Старий reducer міг би перейти в Exiting на висхідних samples B; це висновок з його коду, а не доведене відтворення повного запуску або гарантія, що наявний у логу вибірковий рядок завершив би `RecoveryRearm`. Поточний gate зупиняє B до reducer, тому доказ природного завершення втрачається і policy залишається захопленою. Конкретний `suspended=0→1` у PID 22248 підтверджений; перенесення причини на PID 33124 без його gate trace залишається гіпотезою.

Надмірна вимога — не сама перевірка джерела, а припущення, що компонент входу повинен також представляти кожен наступний blend цілого Dialogue. Епізод корекції та нативний екземпляр blend мають різні межі. Спостереження не встановлює фізичного знищення A, його витіснення з конкретного слота або повторного використання адрес. Тому попередній вузький сценарій заміни **непридатного** об’єкта залишається окремим, не доведеним для цього запуску; обов’язкова прив’язка рішення до нього не пояснює звичайний A-вхід/B-вихід.

### Напрямок і незакриті умови

Переглянути контракт ordinary Dialogue: Authority зберігає епізод, baseline і знімок policy для підтвердженої області камери; кожна вхідна або вихідна нативна траєкторія має власне джерело й перевіряється у своїх межах. Відновити **принцип** підтримки іншого source для природного виходу та повторної активації після його завершення, використовуючи наявний reducer і вихідний мапінг наскільки вони відповідають новому контракту. Source входу не є автоматично source виходу. Не робити обов’язковим новий hook слота чи глобальний реєстр UObject тільки заради спостереженої послідовності.

Але сліпе відновлення старої гілки неприйнятне: у старій схемі будь-яке достатнє зростання валідного відліку в Gameplay могло почати вихід і старий setter mapping міг застосуватися до не пов’язаного джерела. Збіг receiver/thread/generation, числової траєкторії та часу сам по собі не доводить причинного зв’язку і не вирішує попередній контрприклад D1. Поточний Writer може читати інший або раніше підготовлений відлік; корекцію не можна просто перенести назад на `XMM1`, вважати Writer тотожним setter, або безумовно застосовувати політику всім викликам.

Для визначення реалізовного остаточного контракту необхідно встановити, які вже доступні нативні факти відрізняють реальну вихідну траєкторію епізоду від сторонньої на тій самій камері й який факт дозволяє безпечно адресувати correction конкретному Writer. Розглянути обидві фізичні межі й збережені дослідження; якщо такі випадки спостережно нерозрізненні, зафіксувати саме цю неоднозначність і мінімальний відсутній доказ, не оголошуючи наявне рішення готовим до реалізації. Це вузьке продовження аналізу, а не вимога повторити повний native-lifetime аудит.

Критерії майбутньої регресії: відтворити A-вхід → B-повернення → C-вхід за спостереженими значеннями і різними source із перевіркою виходу Writer та нової captured policy; окремо A/B/A, одночасний сторонній setter того самого receiver, рівні числові FOV, delayed Writer, інша камера, зміна політики, інший потік/покоління, provider/recovery, Diagnostics OFF/ON, відсутність подвійного HorPlus і фінальний native store. Контрприклад попередньої помилкової передачі ownership та незалежний числовий еталон зберегти. Це вимоги до майбутнього кандидата, не свідчення виконання.

## Analyst: модель episode і окремих траєкторій

### Рішення про межу доказу

**Для завершення участі A у корекції камери не потрібно доводити, що A знищений, відв’язаний або витіснений із нативного слота.** Потрібно обґрунтувати, що право модифікувати наступні відліки більше не походить від A і що наявна подія є припустимим переходом episode. Нативне життя компонента, участь його blend у камері та модовий Dialogue episode — різні життєві цикли. Доказ нативної ідентичності A потрібний лише для рішення, яке справді стверджує конкретне витіснення/інвалідацію A або звертається до A після його актуальності; він не повинен бути загальною передумовою штатного A-вхід → B-вихід. Це звужує попередній напрямок дослідження нативного слота, а не скасовує його висновків про безпечність роботи з адресами.

Практична рамка: початкова класифікація Dialogue вже є контекстним припущенням за поведінкою, а не повним доказом стану `UDialogManager`. Історичне UE4SS-спостереження зафіксувало хибну активацію під час `IsInStaticDialog=false`; доступний production ENTER/EXIT для цього стану не знайдено. [Класифікатор і контрприклад](../reports/DIALOGUE_CLASSIFIER_V2_PRACTICAL_REPAIR_DESIGN.md#status-boundary), [межа native ENTER/EXIT](../reports/DIALOGUE_NATIVE_LIFECYCLE_CALLPATH_AUDIT_205.md#enterexit-topology). Не підміняти фактичну евристичну класифікацію твердженням про безпомилкове розпізнавання всіх діалогів. Водночас цільова умова користувача забороняє передавати володіння лише через нову адресу або числовий збіг.

### Пропонована модель і мінімальні умови

Одноосібний власник policy/baseline — Authority episode, пов’язаний із перевіреною областю камери, поточним поколінням і станом координатора. Траєкторія має власне джерело й короткоживучі факти для класифікації її входу або виходу; її адреса не є правом володіння episode. Чинна policy фіксується на активації, зміна вибраної policy не переписує активну; нова активація захоплює новий вибір. Без встановлення нативного зв’язку не використовувати прострочені адреси як ідентичність нового екземпляра та не розіменовувати їх.

| Перехід | Необхідні факти і поведінка | Межа підтвердження |
| --- | --- | --- |
| Inactive → entry candidate | Валідний callback та адреса поточного виклику, придатний перевірений receiver/scope і generation, Gameplay та відсутність чинного конфліктного Cinematic/provider/recovery, валідні вхід/target; жодної корекції лише від першого sample. Candidate обмежений за областю і не витісняє захищені стани інших камер. | Ці факти не доводять native Dialogue. Не вимагати попереднього Gameplay Writer, якщо звичайна активація має чинний локальний baseline. |
| Entry candidate → episode active | Когерентний спад кількох придатних спостережень у межах **однієї вхідної траєкторії** з узгодженими source, receiver, generation і читабельною ціллю; прийняти baseline і policy згідно з існуючим продуктовим контрактом. Invalid/conflicting observations не мають захоплювати episode. | Це мінімальна модель уже прийнятого класифікатора, не абсолютний доказ походження. Збереження хибнопозитивних обмежень та тестів обов’язкове. |
| Active → вихідний кандидат | Бачити інший чи той самий setter із валідним поточним callback і receiver **того самого episode**, сумісним generation/coordinator; окремо розпізнати послідовну висхідну траєкторію з узгодженими між собою source та нативними start/target протягом її власного спостереження. Один sample, сама інша адреса, однаковий FOV або споріднений thread не дають дозволу. Зміна адреси не є завершенням A. Поки зв’язок B з episode не встановлено, B залишається кандидатом, а не новим власником; захищені стани інших механізмів не скидаються. | Числова узгодженість і напрямок потрібні для опису траєкторії, але самі по собі не доводять її належність episode. Не припускати обов’язкового повернення A. Якщо гра і сторонній blend видають однакові доступні факти, ці два випадки не розрізнити поточним спостерігачем. |
| Вихідний кандидат → прийнятий вихід | Крім валідної зв’язаної траєкторії потрібна встановлена підстава пов’язати її з поточним episode **або** явно визначений і перевірений продуктовий контракт контекстного класифікатора з названим ризиком хибнопозитивності. Зв’язати дозвіл з цією траєкторією/episode, зберегти стару активну policy і гладкість виходу; не переносити право на довільний setter чи всі подальші Writer. | Ні нового native hook, ні фізичної смерті A тут не вимагати за замовчуванням. Який саме вже доступний факт чи допустимий класифікаційний критерій достатній — поки не встановлено. |
| Вихід → завершення episode | Для прийнятої вихідної траєкторії — підтверджений нею нативний endpoint і завершена обробка кінцевого відліку; endpoint належить цій вихідній траєкторії і може відрізнятись від старого baseline. Після цього звільнити **локальний** стан episode/політики/підготовлених дозволів, не відкликаючи незалежні provider, Cinematic, writer та recovery. Новий повний entry проходить звичайне підтвердження і захоплює поточну вибрану policy. | Не робити просте очищення слота, відсутність тіку, досягнення цілі вхідного blend або довільний близький FOV доказом завершення episode. Перехід має враховувати кінцевий запис, а не лише намір зміни. |
| Збій / переривання | Для підтверджених Cinematic ENTER, зміни області камери чи інших наявних авторитетних переходів використовувати окремі чинні правила; неповна або суперечлива траєкторія не повинна захоплювати чужий стан. Дати визначену локальну поведінку при відсутньому endpoint та припиненні викликів; не оголошувати фізичне завершення компонента. | Нескінченне глобальне Writer suspension не є прийнятною гарантією живучості. Без розрізнення підстав не можна обіцяти одночасно безумовне продовження старої корекції і захист стороннього Writer; потрібна названа поведінка за неоднозначності. |

Запропоновані умови є структурою contract, а не заявою, що зв’язок B уже доведено або що реалізація готова до передачі Executor. Для PID 22248 вони описують A-вхід і B-висхідний кандидат; trace показує факт `foreign-source` і призупинення, але не доводить спільне призначення blend у всіх допустимих ігрових випадках. B не можна визнавати своїм тільки через те, що 70.020° близьке до попереднього значення, або через ту саму адресу receiver.

### Корекція Writer — окреме рішення від фаз episode

Принциповий зв’язок двох меж не можна отримати простим переносом старого `XMM1`: у поточному шляху setter і незалежний Writer можуть мати різні значення; Writer читає поле камери, що могло бути змінене проміжним нативним кодом. У дослідженому образі існує конкретний нативний шлях blend → camera+0x230 → Writer, але статичний розбір показує й додаткову функцію оновлення цього поля та не встановлює runtime-тип receiver для всіх випадків. [Нативний шлях](../reports/POST_EXIT_NATIVE_BLEND_DATAFLOW_2026-11-11.md#4-data-flow-to-0230-and-the-validated-writer). `ProcessNative` setter надає source/component/receiver/thread/start/target, а Writer — receiver/output/thread/FOV/аспект/flags; provenance конкретного setter до нього не передається. [Setter port](../../src/plugin/lifecycle_authority_dialogue_port.hpp), [Writer port](../../src/plugin/lifecycle_authority_writer_port.hpp).

Тому для кожного виходу треба окремо визначити допустиму область застосування policy і спосіб розрізнити native/уже скориговану величину. Статичне рішення про фазу не доводить, що конкретний Writer спричинено B, а один Writer із чисельно відповідним значенням не доводить авторства. Попередній відтворений контрприклад зі значенням `107.042°` залишається чинним. Заборона всіх наступних Writer після B не є виправленням цієї відсутності provenance, бо призводить до runtime-відмови PID 22248.

### Найменший відкритий технічний факт і подальший аналіз

Перевірити в уже наявних нативних матеріалах, чи зберігається достатній контекст належності вихідного blend до episode **у момент живого callback** і чи існує фактичний зв’язок наступного Writer з конкретним записом камери, що переживає проміжні нативні зміни. Оцінювати лише зв’язок, потрібний для рішення про фазу та FOV, а не весь життєвий цикл UObject. Якщо наявний callback не розрізняє сторонній і справжній blend за всіма спостережними фактами, зафіксувати конкретну пару нерозрізненних сценаріїв і вирішити, чи достатньо обмеженого історичного контекстного класифікатора для продукту, чи потрібен конкретний додатковий факт. Не вводити таймер, глобальну історію, довільне скидання або новий hook як передумову без такого рішення.

Майбутні перевірки мають окремо відтворювати: A-вхід → B-вихід → C-вхід і зміну captured policy; A/B/A з активним стороннім blend; однаковий FOV і delayed/повторний Writer; різні буфери; відмінну вихідну ціль; неотриманий endpoint та наступні переходи; інші камери/generation; provider і Cinematic recovery; незалежність OFF/ON та кінцевий native store. Окремо показати, які сценарії становлять контекстну класифікацію, а які мають нативний причинний доказ. Нового тесту, збірки чи runtime-запуску в цій роботі не виконано.

## Analyst: рішення про контекстну класифікацію виходу

### Докази й співмірність

У перевірених матеріалах **не знайдено підтвердженого ігрового випадку**, де історичний `Active → Exiting` прийняв саме сторонню висхідну траєкторію за вихід із Dialogue. Це обмежений результат пошуку, а не доказ неможливості чи оцінка частоти. Підтверджені інші факти: UE4SS зафіксував хибну класифікацію **входу** поза статичним діалогом і посткатсценове відновлення могло бути помилково класифіковане як вхід; їх не можна називати доведеними хибними виходами ([історичний аудит](../reports/DIALOGUE_CLASSIFIER_V2_PRACTICAL_REPAIR_DESIGN.md#A-confirmed-defects-being-repaired)). Контрприклад `107.042°` — реально відтворена у harness помилкова передача ownership через числовий збіг підготовленого значення і Writer, а не спостережений хибний ігровий вихід ([редакція 3](DIALOGUE_AUTHORITY_LIFECYCLE_REPAIR_2026-12-21.md)). D1 щодо стороннього Writer — конкретний статичний контрприклад; частота й наявність саме такого випадку у грі не встановлені.

Натомість PID 22248 на інструментованій збірці дійсно показав вхід A, інший висхідний source B на тому самому receiver і потоці, `suspended=0→1` і подальше тривале блокування корекції та повторної активації. Відхилення справжнього виходу позбавляє користувача обраного режиму на невизначений час. Хибне прийняття контекстно нерозрізненного чужого blend може тимчасово застосувати захоплену policy до його Writer, створити помилкову фазу виходу або достроково закрити episode. Це функціональний ризик кадрування, не доказ пошкодження пам’яті; частоту не встановлено. Пам’ятеві перевірки, локальні стани інших камер і fail-closed при недійсних callback/даних залишаються обов’язковими. З огляду на наявний ігровий дефект і відсутність доказу хибного виходу рекомендується **обмежена контекстна класифікація**, а не нескінченне блокування в очікуванні недоступного абсолютного доказу.

### Конкретний рекомендований контракт

Це зміна попереднього контракту D1: його вимога категорично не застосовувати policy до кожного потенційно стороннього Writer з `Unknown` provenance несумісна з доступними спостереженнями та живучістю. Залишається заборона передавати право лише за адресою чи одним числовим збігом. Зміна є обмеженою контекстною класифікацією з явно прийнятим залишковим ризиком, а не доказом конкретного native Dialogue. Попередні суперечні приписи цього плану читати як історію рішень.

1. **Episode.** Лишити наявні candidate activation, scope/receiver, baseline, captured policy, epoch, generation і обмеження Cinematic/recovery/provider. Початковий setter є джерелом entry, а не довічним власником episode. На звичайній активації Writer не потрібен. Нативний аргумент ordinary setter лишається нативним; policy застосовується один раз на фізичному Writer, як у поточному pipeline, без зміни provider-шляху.
2. **Кандидат виходу B.** Під час Active/Exiting допустити ідентичний чи інший поточний source до окремого кандидата, а не встановлювати необмежений `ordinaryWriterSuspended`. Потрібні валідований callback і receiver того самого scope, thread активного episode, чинне generation, Gameplay route без несумісного Cinematic/provider/recovery, валідні читабельні input/target. Два послідовні спостереження того самого B на тій самій камері та поколінні мають зберігати ціль у наявній семантичній точності й показувати зростання більш як на наявний `kDialogueTransformEpsilon` (0.01°) у напрямку до цієї цілі; ціль має бути вищою за початок вихідного кандидата. Значення не повинні виходити за ціль більше ніж на чинний `kRecoveryEndpointToleranceDegrees` (0.01°). Використовувати поточні значення констант, не вводити новий таймер або довільний FOV. Наявний native start може бути вже скоригованим, тому сам по собі не є доказом native-простору і не повинен вимагати точного збігу з останнім A.
3. **Класифіковане продовження.** Перше спостереження B не змінює фазу, не передає право власності й не відкликає episode; його setter пропускається нативно. Після другого узгодженого висхідного спостереження класифікувати B як вихідну траєкторію поточного episode, зберегти captured policy та baseline, встановити початок виходу з першого придатного B sample і застосовувати чинне `TransformExitSample` у правильному порядку до Gameplay HorPlus. B не стає власником усіх майбутніх episode. На інвалідних даних, іншому receiver/thread/generation, зміні target або суперечливому напрямку скасувати лише цей вихідний кандидат; підтверджений A/episode і сторонні області зберігати. Повторний валідний A може продовжувати episode без очікування таймера. Одного source/числового збігу або другого Writer для активації B недостатньо.
4. **Writer при невизначеності.** На першому непідтвердженому B або явному конфлікті не приписувати конкретний sample B чи A і пропустити цей неоднозначний Writer через звичайний безпечний Gameplay шлях. Після класифікації B дозволяти ordinary policy наступним валідним Writer тієї самої камери/потоку/generation під час прийнятої фази, включно з незалежними нативними відліками та зміною вихідного буфера. Це **право за контекстом episode**, а не твердження про provenance окремого Writer. Не пропускати повторно через Dialogue уже явно `PreparedDialogue`, `ModCorrectedOutput` або `EffectiveReadback`; інші чинні інваріанти застосувати за їхньою семантикою. Невідоме provenance само по собі не має створювати безстрокове блокування. Якщо інший setter не відповідає кандидату виходу, до підтвердження нових фактів його нативний аргумент не модифікувати й не передавати йому source ownership. Обмеження: нерозрізненний сторонній Writer може все ж отримати policy в уже класифікованому episode; це явна ціна живучості, а не прихована гарантія D1.
5. **Endpoint і повторна активація.** Прийнятий B завершує вихід при валідному відліку того самого B, узгодженій цілі та досягненні її в межах чинного endpoint tolerance, без прив’язки до адреси A і без вимоги, щоб ціль дорівнювала старому baseline. Кінцевий Writer має оброблятися за фазою виходу; локальне завершення після цієї межі не може залежати від опціонального diagnostic post-store. Якщо наступного Writer немає, наступний валідний entry після зафіксованого endpoint повинен мати змогу локально закрити старий episode й почати новий без додаткового B або перезапуску. Після закриття очистити лише local episode/policy/дозволи; не скидати незалежні provider, Cinematic, recovery і Writer. Не використовувати невалідну збережену адресу як живий об’єкт.
6. **Неповний B.** Суперечливий або одиночний B не завершує episode і не має безстроково блокувати наступний валідний A. Якщо B припинився без endpoint і A більше не приходить, не вигадувати завершення за часом: зберегти обмеження як окремий випадок до появи авторитетного переходу Cinematic/іншої камери або нового достатнього факту. Не оголошувати цей випадок виправленим лише проходженням звичайного A→B→C.

### Критерії приймання запропонованого рішення

| ID | Сценарій через production adapters | Очікуване спостереження / рівень доказу |
| --- | --- | --- |
| E1 | Recorded PID 22248: A descent, B `70.020088→70.121719→70.251068`, target `90.655739`, same receiver/thread/generation; потім C descent та змінена selected policy. | B класифікується лише після другого sample; вихідний Writer перевіряється незалежним еталоном і симульованим `RBX+0x30`, endpoint звільняє локальний episode, C активується й захоплює нову policy. Додати кінцевий B sample як явно синтетичне доповнення, оскільки gate trace sampled. Офлайн не є доказом фактичної гри. |
| E2 | Один B; B з іншим receiver/thread/generation; змінна target; спад/невірний FOV; повторення одного числа. | Немає переходу чи передачі, B setter pass-through, поточний A і інші camera scopes збережені, валідний наступний A не залишається заблокованим. |
| E3 | A→B→A, delayed/повторний Writer, однакові FOV, окремі output buffers і попередній `107.042°` контрприклад. | Однакове число й нова адреса не переводять фазу і не передають ownership; до прийняття B неоднозначний Writer не наслідує policy. Окремо показати залишкове контекстне застосування після допустимої траєкторії, не видаючи його за підтвердження provenance. |
| E4 | Кожна policy, ordinary entry/exit, Gameplay enabled/disabled, RuntimeCombine/HorPlus/AspectRecalculation, перший і наступний Writer, незалежний native input та явно скоригований input. | Незалежний математичний еталон кінцевого native store, одна корекція, відсутність Gameplay HorPlus після вимкнення, відновлення/deferral аспекту за чинним контрактом. |
| E5 | B endpoint відмінний від baseline; зміна selected під час episode; endpoint без наступного Writer, потім C; неповна B без endpoint; Cinematic ENTER і зміна камери. | Стара policy зберігається до кінця episode, C бере нову; endpoint без Writer не блокує C; неповна B сама по собі не завершена, її межу повідомлено; авторитетні переходи працюють. |
| E6 | Provider continuation, recovery, інші receiver/generation і Diagnostics OFF/ON. | Не змінені ownership і ефекти суміжних шляхів; однакова функціональна поведінка й кінцевий FOV OFF/ON без залежності від diagnostic hooks. |

Вказати очікувані failures нового тесту на попередньому кандидатові та негативні контролі пропуску/подвійного застосування й помилкового endpoint; повний штатний набір виконувати лише після дозволеної реалізації. Окреме ігрове приймання перевіряє послідовні реальні діалоги, режими та OFF/ON: офлайн-класифікація не доводить семантику всіх нативних траєкторій. Модель не претендує на абсолютне відрізнення зловмисно або випадково нерозрізненних подій.

## Executor: реалізація контекстної класифікації виходу

**Кандидат для незалежного рев’ю. Production ASI не збирався.** Гру не запускали, Git, коміти та статтю не змінювали.

- У [Lifecycle Authority](../../src/plugin/lifecycle_authority_core.hpp) ordinary episode зберігає baseline і захоплену policy. Перший неоднозначний setter не передає ownership і тимчасово допускає лише звичайний Gameplay Writer. Два узгоджені висхідні відліки одного source на тій самій камері, потоці й поколінні класифікують вихід. Перевіряються валідність, напрямок і ціль у межах 0,01°. Початок виходу береться з першого придатного відліку.
- Після класифікації Writer застосовує policy episode перед відповідною корекцією Gameplay. Відомі підготовлені/скориговані значення не коригуються повторно. Після endpoint локальний episode завершується після обчислення фізичного Writer або перед наступним валідним entry, якщо Writer не надійшов. Завершення не залежить від діагностичного post-store чи повернення початкового setter. Provider, Cinematic та recovery зберігають власні шляхи.
- [Production-adapter фікстура](../../tests/plugin/runtime_native_adapter_harness.cpp) перевіряє записану послідовність B 70,020088 → 70,121719 → 70,251068 з ціллю 90,655739°, синтетичний endpoint і C з новою policy. Перевірено незалежний оптичний еталон та окремий буфер RBX+0x30, усі чотири policy, три Gameplay режими, OFF/ON, повернення A, невалідні/сталі/змінні цілі, сторонній потік і 107,042°. Окремо перевірено наступний entry без Writer після endpoint. Наявні моделі переходів адаптовано до двох відліків і локального завершення на Writer; /bigobj додано лише тестовим адаптерам через ліміт MSVC.
- [Цільові перевірки](../../build-artifacts/dialogue-contract-audit/episode-targets-final.log) дали 20/20 CTest та перевірку Writer. [Контролі](../../build-artifacts/dialogue-contract-audit/episode-controls2.log) відтворили відмову попередньої логіки на B і відсутності завершення endpoint, OFF/ON. [Числові мутації](../../build-artifacts/dialogue-contract-audit/episode-mutations.log) дали 12 очікуваних відмов для swap/bypass/double. Мутації виконано в ізольованій копії.
- [Штатний набір](../../build-artifacts/dialogue-contract-audit/episode-canonical-verified.log) дав 64/64 виклики у режимі NonGraphics. Один підсценарій пропущено, WARP пропущено. Графічне відображення та поведінка в грі лишаються для окремого приймання.

Межа класифікації залишається контекстною. Нерозрізненна стороння висхідна траєкторія може отримати policy episode. Неповний вихід без endpoint не завершується за таймером. Офлайн-тест не доводить походження кожного нативного Writer. Кандидат передано на незалежне рев’ю.

## Analyst: незалежне фінальне рев’ю контекстного кандидата

**FAIL — потрібне виправлення наведених блокувальних дефектів до production-збірки та ігрового приймання.** Порівняно з останнім погодженим контекстним контрактом, не з історичним D1. Це статичні контрприклади за production-кодом і фактичними фікстурами; їх не названо підтвердженими ігровими проявами. Рев’ю не вимагає абсолютної ідентифікації походження Writer.

1. **Вихід до нативної цілі, відмінної від baseline, не сходиться до нативного кадрування.** [Writer](../../src/plugin/camera_writer_transaction.hpp#L1094) передає у `TransformExitSample` baseline episode, але не `ordinaryExit.target`; [формула](../../src/dialogue/dialogue_fov.cpp#L61) нормалізує прогрес та завершує перетворення саме на baseline. При baseline `110°`, першому вихідному sample `70.020088°`, нативній вихідній цілі `105°`, Reduced та 32:9 кінцевий sample `105°` за формулою стає приблизно `108.463°` до HorPlus, або `140.382°` після; після retirement наступний нативний Writer із тими самими `105°` дає `138.020°`. Це ривок приблизно `2.362°`, хоча episode має плавно повернути керування нативній цілі. Для Disabled утримання старого baseline так само викликає стрибок, якщо ціль інша. План E5 прямо дозволяє іншу ціль. **Мінімально:** передати підтверджену ціль вихідної траєкторії в мапування і визначити кінцевий результат/інтерполяцію так, щоб останній скоригований кадр узгоджувався з подальшим нативним Writer, зберігаючи стартову policy та правильний HorPlus. Точний оптичний еталон має задавати цю граничну умову незалежно.

2. **Endpoint episode відкликається на першому допустимому Writer, а не на обробленому кінцевому відліку.** [Setter](../../src/plugin/lifecycle_authority_core.hpp#L1532) позначає endpoint B; [Writer](../../src/plugin/lifecycle_authority_core.hpp#L2303) після будь-якого `ordinaryContinuation` одразу викликає `RetireOrdinaryDialogueEpisode` без перевірки, чи його sample відповідає стадії завершення. Контрприклад: B дійшов до `105°`, але наступний допущений delayed Writer тієї самої камери/потоку несе ще `70.02°`; йому застосовується мапування початку виходу, після чого стан уже видалено. Коли приходить Writer із `105°`, він обробляється без episode. Погоджений контракт явно включає незалежні й delayed Writer та вимагає обробити кінцевий Writer до завершення. **Мінімально:** зберігати локальне endpoint-pending до обробки кінцевої межі за явно визначеним контрактом, не вважаючи довільний наступний Writer кінцевим; окремо залишити передбачений шлях закриття при наступному валідному entry без Writer. Не вимагати diagnostic post-store або абсолютного provenance.

3. **Відхилений виклик чужого потоку руйнує вже класифікований вихід.** У [setter](../../src/plugin/lifecycle_authority_core.hpp#L1487) невідповідний thread робить `contextValid=false`; далі [гілка](../../src/plugin/lifecycle_authority_core.hpp#L1511) очищає `ordinaryExit`, встановлює `ordinaryWriterSuspended=true` і зберігає зміну. Контрприклад: A активний, два валідні B від потоку власника класифікують Exiting; один callback C того самого receiver з іншого потоку скидає B; наступний валідний B endpoint є першим новим sample і не може завершити episode, а Writer проходить без Dialogue-корекції. Відхилений callback тим самим змінює підтверджений стан, хоча E2/E6 вимагають ізоляції й збереження існуючого episode. **Мінімально:** до зміни вихідного кандидата відхиляти нерелевантний/невалідований callback локально; зберігати класифікований B та його право, не створюючи затяжного suspension. Зміни валідної траєкторії того самого B обробляти за погодженими правилами окремо.

### Оцінка доказів

Фікстура [CheckDialogueEpisode](../../tests/plugin/runtime_native_adapter_harness.cpp#L2827) дійсно відтворює три записані sample B і синтетичний endpoint, A/B/C, сценарій без наступного Writer та всі заявлені policy/режими. Її оптичний розрахунок не викликає production helpers, але [очікування виходу](../../tests/plugin/runtime_native_adapter_harness.cpp#L2523) повторює те саме припущення про baseline як кінцеву ціль, тому не виявляє дефект 1; endpoint `105°` у фікстурі є. Тест [одразу передає Writer значення endpoint](../../tests/plugin/runtime_native_adapter_harness.cpp#L2920), тому не перевіряє дефект 2. Тест чужого потоку викликається до класифікації B і відразу повертає A ([рядки](../../tests/plugin/runtime_native_adapter_harness.cpp#L2893)); це не перевіряє дефект 3. Додати цільові перевірки кожного контрприкладу через production adapter, фактичний аргумент і симульований native store, із негативними контролями та parity OFF/ON.

Наявні журнали підтверджують 20/20 цільових CTest, 12 очікуваних відмов числових мутацій і 64/64 canonical виклики NonGraphics; один hardlink subcase пропущено, WARP і графічний підсценарій не виконувалися. Це підтверджує виконані сценарії, але не наведені прогалини. Пропуск WARP окремо не є блокером для цих Dialogue змін. Суміжна provider-гілка зберігає окремі перевірки, однак дефект 3 показує вплив звичайного setter на захищений стан у тій самій області; після ремонту потрібні адресні перевірки provider/recovery й інших scopes. Ігрове приймання очікувано відсутнє.

Ідентичність перевірених файлів на момент рев’ю (SHA-256): `src/plugin/lifecycle_authority_core.hpp` `5A34034FB4C6347C0576693C4A47428F18BEAFFA369FB28B131A320205E95B2F`; `src/plugin/camera_writer_transaction.hpp` `0773BC3B3EF89F648B3A8EB40BFCE5F7BCFD78798E721AD852A0B8C9E1B4B02C`; `tests/plugin/runtime_native_adapter_harness.cpp` `5895CFF9CE59E283CE209AD0F0BDBBC5AD6B22294C7D5C13BAEA18E15D56F29F`; `tests/plugin/lifecycle_authority_m1_harness.cpp` `CFBD4F2D6AC9A4100B67DA4197F3967F59ADFE84A28CC1D29BA48B765B80BE22`. Тести не повторювалися; production-код, ASI, гру, Git та статтю не змінено.


## Executor: виправлення трьох блокерів завершення episode

**Кандидат для незалежного рев’ю.** Production ASI не збирався. Гру, Git, коміти та статтю не чіпали.

- Writer використовує підтверджену нативну ціль виходу як кінцеву точку проєкції. Початкова точка зберігає policy episode, а в кінці мапінг сходиться до цілі B перед Gameplay HorPlus. Це також стосується Disabled.
- Після endpoint setter episode залишається очікувати відповідного Writer. Локальне завершення відбувається після обчислення фізичного Writer за валідного стану та збігу його нативного відліку з endpoint. Відомо скоригований відлік не завершує episode. Збережено шлях завершення перед наступним валідним entry без Writer.
- Невалідний контекст, інший потік або сторонній source після підтвердження B не скидає підтверджений вихід і не призупиняє його Writer. Незавершений кандидат залишається окремим випадком.
- Фікстура перевіряє A/B/C, ціль B відмінну від baseline, delayed Writer після endpoint setter, сторонній потік із тим самим та іншим source, нечитабельну ціль і кінцевий симульований native store. Оновлено суміжні моделі зміненого endpoint та непідтвердженого фізичного Writer.

### Перевірки

- [Цільові перевірки](../../build-artifacts/dialogue-contract-audit/endpoint-targets-final.log) — Writer та 20/20 CTest пройдено.
- [Негативні контролі](../../build-artifacts/dialogue-contract-audit/endpoint-controls.log) — помилковий endpoint, раннє завершення і скидання стану чужим потоком кожен спричинили очікувану відмову OFF/ON. Мутації виконано в ізольованій копії.
- [Canonical NonGraphics](../../build-artifacts/dialogue-contract-audit/endpoint-canonical2.log) — 64/64 виклики пройдено, один підсценарій пропущено, WARP не виконувався. Перший прогін виявив дві застарілі тестові моделі; після їх уточнення повторний набір пройшов.

Межа доказу — офлайн-проходження production шляхів із симульованим native store. Контекстна класифікація не доводить походження кожного нативного Writer. Ігрове приймання не виконувалося.

## Analyst: рев’ю виправлення трьох блокерів

**FAIL — один новий конкретний блокер у безпосередньо зміненій гілці; production-збірку та ігрове приймання не рекомендується починати.** Три попередні блокери у перевірених сценаріях усунено: вихідний target B передається у `TransformExitSample`; відкладений Writer не завершує episode до sample в межах 0.01° від B target та придатної фізичної обробки; невалідний/сторонній callback після класифікації B повертається без змін і не стирає підтверджений вихід. Критерій endpoint використовує числове співпадіння як обмежену контекстну умову завершення, а не як доказ індивідуального походження, відповідно до погодженого контракту. Наступний entry без Writer зберігає окремий шлях локального завершення.

**Блокер — невалідний callback не очищує непідтверджений кандидат B.** [Authority](../../src/plugin/lifecycle_authority_core.hpp#L1448) створює копію `Projection w = state_`. У [гілці `!contextValid`](../../src/plugin/lifecycle_authority_core.hpp#L1508), якщо source/thread/generation належать непідтвердженому кандидату, `exit = {}` очищує лише `w`, після чого `return rejectUnrelated()` не робить `state_ = std::move(w)`. Отже, старий B лишається в реальному стані. Детермінований контрприклад через звичайний `ProcessNative`: активувати A; B `70.020088°`, target `90.655739°` створює candidate; далі B на тому самому receiver/thread/generation з нечитабельною ціллю має скасувати candidate, але не зберігає скасування; наступний валідний B `70.121719°` із початковою ціллю порівнюється зі старим `70.020088°` і класифікується як другий послідовний відлік. Це порушує погоджену вимогу відхиляти/скасовувати кандидата при невалідних даних і не переносити право без двох узгоджених придатних послідовних спостережень. Це статичний контрприклад, не заявлений ігровий прояв.

**Мінімальне виправлення:** забезпечити атомарне збереження саме очищення непідтвердженого candidate при невалідному callback, і зберегти відхилений setter як нативний pass-through. Не змінювати підтверджений вихід B, policy, baseline, інші scopes/provider/recovery або права Writer для чужого source/thread/receiver. Визначити revision/trace відповідно до того, що стан справді змінено, не повторюючи широкого `RevokeScopeEffects`. Додати production-adapter регресію: B1 валідний → B invalid target/input → B2 валідний із вищим FOV не підтверджує exit → наступний незалежний валідний висхідний sample може підтвердити нову послідовність; перевірити фазу, записаний аргумент/кінцевий Writer, OFF/ON. Перевірити, що той самий невалідний callback після вже підтвердженого B його не скидає. Показати RED на цьому кандидатові й GREEN після виправлення.

### Перевірка двох моделей і доказів

Перший [canonical](../../build-artifacts/dialogue-contract-audit/endpoint-canonical.log) мав **62/64**, з відмовами `camera_writer_transaction_harness` і `lifecycle_authority_m1_harness`. Корекція [callback model](../../tests/plugin/lifecycle_authority_callback_model.hpp#L287) обґрунтована: вона подає дві висхідні точки до зміненої цілі й очікує на endpoint нативне значення, а не продовжує стару інтерполяцію до іншого baseline. Корекція [Authority fixture](../../tests/plugin/lifecycle_authority_m1_harness.cpp#L1461) також обґрунтована: її Writer має порожній engine і не доводить фізично придатного запису, тому не повинен звільняти endpoint; наступний setter все ще перевіряє локальне закриття і нову policy. Це уточнення моделі, не доведення реального native store; той окремо покрито [runtime adapter](../../tests/plugin/runtime_native_adapter_harness.cpp#L2941).

Журнали підтверджують [20/20 цільових CTest](../../build-artifacts/dialogue-contract-audit/endpoint-targets-final.log), [три негативні мутації OFF/ON](../../build-artifacts/dialogue-contract-audit/endpoint-controls.log) та [64/64 canonical NonGraphics](../../build-artifacts/dialogue-contract-audit/endpoint-canonical2.log); один підсценарій пропущено, WARP і графічний сценарій не виконано. Поточна [фікстура](../../tests/plugin/runtime_native_adapter_harness.cpp#L2906) подає невалідний B **до** створення candidate, а після підтвердження B перевіряє його збереження, тому описаний проміжний порядок пропущено. Ігрове приймання не проводилось.

Відбитки перевіреного стану SHA-256: `src/plugin/lifecycle_authority_core.hpp` `F9C9C8A5528D13EE63174436038ECC5A5CE4B548D7A7B6E29FDD00C0CA2D42AB`; `src/plugin/camera_writer_transaction.hpp` `EAE0C7542184D690DB1EC7ABE690C66CFA73426F14CDB19092E8A3AEB5E09E71`; `tests/plugin/runtime_native_adapter_harness.cpp` `708E7C008C532D2C2409E8555CA066313DFED86213F923D522E46873D09101DF`; `tests/plugin/lifecycle_authority_callback_model.hpp` `5E7C9C181CDB67AED21AA56C2CA16680728DE9F41D1BFCEF3BFF070FEFF359AF`; `tests/plugin/lifecycle_authority_m1_harness.cpp` `9ED00898045998ED1139E92D68A1A2AC6196462C9C5203BCD0E7F247F5B4F5DF`. Нових тестів не запускали; код, ASI, гру, Git і статтю не змінювали.

## Analyst: план виправлення скасування кандидата виходу

### Стан, межі й повноваження

План базується на перевіреному вище candidate з `lifecycle_authority_core.hpp` SHA-256 `F9C9C8A5528D13EE63174436038ECC5A5CE4B548D7A7B6E29FDD00C0CA2D42AB`. Перед реалізацією Executor звіряє фактичні файли та останню контрольну точку, не перезаписує сторонні зміни. Запит користувача дозволяє зараз лише аналіз і підготовку плану, не реалізацію, збірку чи запуск гри. Для майбутньої передачі потрібне окреме доручення на реалізацію й перевірки; дозвіл на production ASI та встановлення/запуск гри не виводити з цього документа. Після реалізації — незалежне рев’ю до рішення про збірку.

### Аналіз усіх виходів із суміжної гілки

У [`Authority::Accept(const SetterEvent&)`](../../src/plugin/lifecycle_authority_core.hpp#L1431) `w` — приватна копія `state_`; зміни в ній діють лише після явного коміту. Розглянуті межі:

| Шлях | Зміна копії та результат | Рішення |
| --- | --- | --- |
| Незадоволені ready/stopping, scope/receiver або callback validation до створення `w` | Копії й запису немає. | Pass-through; не скасовувати candidate, бо немає достовірного зв’язку з ним. |
| Немає місця для scope; невідповідний receiver або provider owner | Можлива локальна підготовка scope у `w`, але повернення не комітить її. Успішна `MakeScopeRoom` на копії не означає дозволу комітити витіснення, якщо інша перевірка потім відхилила подію. | Намірений rollback усієї непідтвердженої операції; загального коміту всіх ранніх повернень не робити. |
| `!contextValid`, той самий pending B із валідованим receiver/thread/generation | `exit = {}` у копії й негайний `return rejectUnrelated()` втрачає зміну. | **Підтверджений дефект.** Комітити саме скасування. |
| `!contextValid`, чужий/неідентифікований callback або вже classified B | Умови локального очищення не виконуються; негайний return відкидає копію. | Зберегти без змін, включно з confirmed B, phase і suspension. Не трактувати недоведений receiver як той самий B. |
| `exit.classified` і сторонній source, який не є валідним `sameEntry` | `return rejectUnrelated()` до зміни `exit`. | Намірена ізоляція підтвердженого виходу; коміт не потрібен. |
| Валідний B: другий зростаючий, стабільний, спадний, нова ціль/source, або валідний A | Локальні create/update/classify/reset і можливий suspension проходять через завершальний коміт `w` на рядках 1598–1601. Спад і змінена ціль не комбінуються зі старою парою; новий придатний source/target може почати нову пару, не підтверджуючись одним sample. | Аналогічної втрати через ранній return не виявлено. Зберегти поведінку, забезпечивши адресні перевірки. |
| `exit.endpoint` і наступний придатний entry | `RetireOrdinaryDialogueEpisode(w, scope)`, потім звичайний reducer створює/відхиляє новий candidate і фіксує атомарний стан на звичайному коміті. | Зберегти. Пізніші захисні early return до коміту означають rollback всієї приватної транзакції, а не дозвіл частково закривати episode; не знайдено конкретного порушення в наявних передумовах. |
| Вихід у provider/загальний reducer | Його reject/return має окремі передумови; `w` не повинен частково комітитися. Ця задача не змінює provider. | Захистити наявними регресіями, не переносити локальний commit у спільний `rejectUnrelated`. |

Окремо: після скасування *вже класифікованого* B через спад того самого B поточний код очищує `ordinaryExit` і не переводить phase у `Active`, доки не надійде валідний A або нова когерентна траєкторія. Це не є втратою коміту; доказів, що такий реальний перехід порушує погоджений контракт чи потребує зміни саме в цій задачі, не встановлено. Не представляти його як нову підтверджену першопричину. Обмеження неповного виходу без endpoint залишається зафіксованим у контракті.

### Архітектурне рішення і точка зміни

**Єдина production-точка:** `src/plugin/lifecycle_authority_core.hpp`, `Authority::Accept(const SetterEvent&)`, гілка `confirmedOrdinary` → `!contextValid` біля [рядка 1508](../../src/plugin/lifecycle_authority_core.hpp#L1508). Зберегти значення `result.decision.accepted=false`, `prepareArgument=false`, `ForeignSetterIgnored` і нативний `XMM1`: відмова від корекції виклику та commit локальної скасованої гіпотези — різні результати.

Якщо в `state_` є **існуючий**, ще не `classified` `ordinaryExit` із ненульовим source і callback має той самий source, той самий receiver з `sourceRelationValidated`, той самий ненульовий thread та generation і провалив валідність input або target, атомарно очистити лише `ordinaryExit` у приватній копії й записати копію в `state_`. Зберегти phase, captured policy, baseline, owner, `dialoguePrevious`, `dialogueExitStart`, `ordinaryWriterSuspended`, provider/recovery, інші scopes та ефекти. Залишити suspension у попередньому стані: candidate вже зробив Writer неоднозначним; наступний валідний A відновлює звичайний допуск, нові два послідовні валідні B можуть класифікувати вихід. Не робити `RevokeScopeEffects` для очищення гіпотези.

На фактичному очищенні призначити один новий `revision` Authority, повернути його в `result.decision.revision`, встановити зрозумілий reason, наприклад `ordinary-exit-candidate-cancelled`, та однакову семантику trace за ON/OFF; це не робить відхилений callback прийнятим. Перевірити чинну семантику invalidation одноразового Writer permission при зміні revision і наявний serialized gate: не зберігати стан без зміни revision і не створювати неконсистентного receipt. `runtime.cpp` наразі записує gate trace до раннього виходу `ForeignSetterIgnored`, не публікує Camera State для відхиленої події; локальне очищення candidate не змінює публічної phase/policy, тому новий журнал або глобальний publish не потрібен. Якщо під час реалізації з’ясується, що наявна trace-модель не може коректно показати reason/revision без зміни поведінки Diagnostics OFF, зберегти функціональну незалежність; не робити діагностику власником стану.

Для вже `classified` B; іншого source, receiver, thread чи generation; невалідованого receiver; відсутнього candidate; неготової Authority — не комітити жодної зміни й не інкрементувати revision. Не використати `rejectUnrelated` як безумовний commit усіх відхилень. Не відновлювати відхилений D1, не додавати хуків, таймерів, глобальної історії, нових обмежень на Native FOV чи права іншої камери. Зберегти контекстну класифікацію, її узгоджений залишковий ризик і попередні три виправлення.

### Порядок реалізації та перевірок

1. Зберегти відбитки candidate і додати цільові регресії до `tests/plugin/runtime_native_adapter_harness.cpp` (`CheckDialogueEpisode`, або локальний окремий сценарій того самого production adapter). Для внутрішнього порівняння повного Authority state/revision за потреби використати `tests/plugin/lifecycle_authority_m1_harness.cpp`; `runtime.cpp`, policy helpers і production writer не змінювати без виявленої конкретної залежності. Очікування FOV — наявний незалежний оптичний еталон і симульований окремий native store `RBX+0x30`, а не перевірка одного phase чи копіювання implementation.
2. Показати **RED до виправлення**: збережений candidate помилково класифікує B2 після invalid, із перевіркою actual phase та фінального Writer; Diagnostics OFF та ON. Запускати лише цільові сценарії в ізольованих, обмежених за часом процесах і перевірити їх завершення за host-safety правилами.
3. Внести локальний умовний commit, зберігши pass-through і всі перераховані інваріанти; показати GREEN тієї самої регресії та контроль на старий дефект. У відхилених callback з повністю незмінним state revision лишається колишнім.
4. Виконати наявні цільові Dialogue/Authority/Writer і provider/recovery перевірки, включно з попередніми endpoint-controls; потім штатний профіль `test.cmd -NonGraphics` з фактичними PASS/SKIP та перевіреною очисткою. WARP/графіку не запускати без відповідного дозволу й можливості за правилами host-safety; її пропуск окремо задокументувати. Якщо користувач явно дозволить ширший профіль, виконувати за наявних умов безпеки. Не будувати production ASI в цьому реалізаційному кроці без відповідного дозволу.
5. Оновити **цей** план: точні hashes кандидатних production/тестових файлів і спільних залежностей, прогін та артефакти RED/GREEN, контролі, штатні PASS/SKIP, межі доказу; передати стабільний candidate Analyst для незалежного рев’ю. Не оголошувати візуальне приймання виконаним за офлайн-тестом.

### Конкретна матриця регресій

Для всіх сценаріїв звичайний episode A активувати валідними `110→100°`, entry target `70°`, receiver R, thread T, generation G, policy Reduced; на початку кожного сценарію окремий стан. B має target `90.655739°`, source B ≠ A; endpoint/еталон є умовними, не заявляються прямим replay усієї гри.

| ID | Production-вхід після A | Очікування |
| --- | --- | --- |
| C1 | B `70.020088°` валідний → той самий B/R/T/G `70.08°` із `targetReadable=false` → B `70.121719°` валідний → B `70.251068°` валідний | Invalid скасовує B1, XMM1 не змінено, revision +1 лише на реальному очищенні; B2 — перший sample нової пари, phase Active, Writer не отримує Dialogue policy від непідтвердженого B; B3 класифікує Exiting. Перевірити native store до/після й captured Reduced. |
| C2 | Як C1, але invalid `input=NaN`, а target валідний; окремо target `NaN` з readable=true | Таке саме скасування й нова пара; через callback не передавати NaN як очікуваний фінальний FOV, перевіряти bitwise незмінену аргументну величину та наступний валідний Writer. |
| C3 | B1 → невалідний C із іншим source; окремо B із іншим thread, іншим receiver, невалідованим receiver чи іншим generation | Кандидат B зберігається, revision цього відхилення не змінюється, сторонній аргумент pass-through; наступний валідний B2 може підтвердити B лише якщо це послідовна пара B в допустимій області. Для native port generation береться з Authority: інший generation перевірити відповідним явним Authority event/harness, не підміняти нативний ввід. |
| C4 | B1 → валідний B зі зміненою ціллю → наступний висхідний B з тією новою ціллю; окремо B1 → спад B → нова пара | Попередня пара не підтверджується. Змінена ціль може сформувати новий перший sample; спад скасовує пару. Нова узгоджена пара допускається за наявними правилами. |
| C5 | B1 → invalid B → валідний A `70°` і Writer | Episode/owner/policy лишаються, A одразу знімає неоднозначність; кінцевий FOV відповідає Reduced, без таймера і повторної активації. |
| C6 | B1→B2 класифіковано → invalid B, invalid/чужий C та інший thread → B3/endpoint і Writer | Підтверджений B/phase/policy не скасовуються, Writer коригується; фактична нативна ціль B і delayed Writer обробляються згідно з трьома попередніми виправленнями. Перевірити і відсутність Writer перед наступним entry. |
| C7 | Invalid без candidate; неприйнятний callback до Authority ready; інший receiver; захищена provider/recovery та інша камера | Повний state, revision і недоторкані ефекти зберігаються; ніякого коміту copied projection, побічного scope eviction чи корекції аргументу. |
| C8 | Наявні A→B→C, 105° замість baseline 110°, delayed/endpoint Writer, OFF/ON, Gameplay on/off і режими | Усі три попередні repair-controls залишаються зеленими; застосування policy рівно один раз, endpoint Writer сходиться до B і наступний native store без стрибка. |

**Критерій закриття:** C1/C2 падають на вихідному candidate і проходять після зміни; C3–C8 і релевантні наявні регресії проходять із названими обмеженнями. Повний дозволений штатний профіль проходить або пропуски/блокери названо точно. Незалежне рев’ю перевіряє коміт і всі зачеплені гарантії. Лише його PASS дає технічний висновок готовності до окремо дозволеної production-збірки та подальшого ігрового приймання; контекстне походження кожного Writer та неповний B без endpoint залишаються відомими межами, а не новими вимогами абсолютного доказу.


## Executor: локальне скасування кандидата за останнім рев’ю

**Очікує рішення Analyst щодо C3/C7.** Користувач дозволив реалізацію останнього детального плану з поверненням суттєвих відхилень Analyst. Локальний ремонт виконано. Кандидат ще не готовий до незалежного PASS.

### Реалізація

У [Authority](../../src/plugin/lifecycle_authority_core.hpp) лише невалідний відлік того самого перевіреного source/receiver/thread/generation скасовує наявний непідтверджений B. Зміна комітиться з одним новим revision та reason `ordinary-exit-candidate-cancelled`. Setter лишається pass-through. Підтверджений B, phase, policy, baseline, suspension і сторонні ефекти не змінюються. `RevokeScopeEffects` не викликається. Повторне відхилення без кандидата не комітиться.

[Production-adapter фікстура](../../tests/plugin/runtime_native_adapter_harness.cpp) перевіряє C1/C2 з незалежним Writer/store, C3, змінену ціль, спад, повернення A, відсутність кандидата, підтверджений B та попередні сценарії endpoint. Нативний порт бере generation з Authority; довільний застарілий generation через цей порт не подається. Окремий native-generation контрприклад не заявлено.

### Контрприклад і питання для Analyst

C3 подає валідований **інший receiver** із нечитабельною ціллю. [Dialogue port](../../src/plugin/lifecycle_authority_dialogue_port.hpp) призначає `scope = receiver`, тому це новий scope, а не mismatch всередині старого. Загальна гілка `Accept(SetterEvent)` створює scope у копії, отримує невалідний результат reducer, але безумовно комітить його з `accepted=true` і новим revision. У фікстурі B1 має revision 9, сторонній callback повертає 10; B2 усе ще класифікує B. Отже локальний кандидат зберігається, але вимога C3/C7 про відсутність коміту/revision для іншого receiver не виконана. Зміна revision також робить попередній одноразовий Writer permission непридатним за чинною перевіркою revision. При заповненій таблиці `MakeScopeRoom` може обрати незахищений scope у копії; цей сценарій витіснення окремо не відтворювався.

Це наявна загальна поведінка, поза погодженою єдиною точкою `confirmedOrdinary → !contextValid`. Її зміна зачіпає допуск нових scopes і потенційно provider/recovery; тому загальний guard не додано самостійно.

**Питання Analyst:** чи має невалідний native setter для нового receiver відхилятися до створення scope без revision у всіх гілках, чи C3/C7 слід обмежити тим самим scope, а незалежну ініціалізацію іншого receiver дозволити? Визначити контракт і перевірки provider/recovery та обмеження capacity перед зміною загального шляху. До рішення C3 лишається failing regression.

### Докази

- [RED до зміни](../../build-artifacts/dialogue-contract-audit/cancel-red.log) — C1 та обидва C2 відтворили неправильну класифікацію B2 за OFF/ON (6 очікуваних відмов).
- [Адресні сценарії](../../build-artifacts/dialogue-contract-audit/cancel-cases.log) — C1/C2, зміна цілі, спад, повернення A та відсутність кандидата PASS OFF/ON; C3 FAIL OFF/ON через інший receiver. Після уточнення фікстури інший receiver має валідну таблицю віртуальних функцій.
- [Цільовий набір](../../build-artifacts/dialogue-contract-audit/cancel-targets-final.log) — Writer PASS, 17/20 CTest, три episode-тести падають на C3.
- [Canonical NonGraphics](../../build-artifacts/dialogue-contract-audit/cancel-canonical-final.log) — 64/64 виклики, один підсценарій пропущено, WARP пропущено. Цей профіль не замінює окремий cutover CTest.
- [Вхідні SHA-256](../../build-artifacts/dialogue-contract-audit/cancel-baseline-sha256.json) та [кандидат](../../build-artifacts/dialogue-contract-audit/cancel-candidate-sha256.json) охоплюють src, тести й спільні залежності. Змінилися лише `src/plugin/lifecycle_authority_core.hpp` (`0AEC96866AC8B1AC117D47A59B14E2EA77B9654A96CCEBDCB3EBDBC0EB91AA40`) та `tests/plugin/runtime_native_adapter_harness.cpp` (`AE9A124F061729FA4E54379A44ED454A886DF16C991110E23C59C3925DD343F2`).
- Прогони виконано під обмеженим зовнішнім наглядом, cleanup підтверджено. Це офлайн-доказ із симульованим native store, ігрове приймання не виконувалося.

## Analyst: рішення й план допуску SetterEvent після C3/C7

### Висновок і межі

**Підтверджено дефект загального шляху створення нового scope для невалідного setter.** У C3 інший receiver справді означає окремий scope, тому сам факт появи нового receiver не є помилкою і не повинен блокувати легітимний Dialogue іншої камери. Але callback із нечитабельною ціллю не створює придатного кандидата: commit порожнього scope, `accepted=true` і зміна загальної revision не мають обґрунтованого функціонального результату. При заповненій таблиці та наявності незахищеного inactive scope код може також витіснити його. Витіснення встановлено як конкретний статичний шлях; окремого пройденого runtime/harness-відтворення ще немає. Чинний 17/20 — зафіксований збій окремого cutover CTest, не перекривається 64/64 canonical.

Поправка до попередньої матриці: **C3/C7 щодо іншого receiver застосовується до невалідної події без власного стану, який вона повинна скасувати, а не до кожного callback іншої камери**. Валідний callback нового receiver може створити незалежний candidate і атомарно змінити revision. Заборона глобальної зміни revision для всіх callback іншої камери була б некоректним продуктовим обмеженням. Погоджена контекстна модель Dialogue episode та її залишковий ризик не змінюються.

### Фактичний механізм і вплив

1. [`DialogueAdapterPort::ProcessNative`](../../src/plugin/lifecycle_authority_dialogue_port.hpp) встановлює `scope = receiver`, `callbackBoundaryValidated` із source/thread і окремо передає `sourceRelationValidated`; `Process` перевіряє gate, boundary і незмінність аргументу. Для native generation береться з Authority, тому fixture не повинна стверджувати, що може передати інше generation як довільне нативне поле.
2. [`Authority::Accept(SetterEvent)`](../../src/plugin/lifecycle_authority_core.hpp#L1431) перевіряє readiness/scope/receiver/callback, копіює `state_` в `w`, оцінює `usableCandidate` за FOV/target/source і за відсутності scope викликає `MakeScopeRoom(w, usableCandidate)`, після чого `w.scopes[scope]` матеріалізує запис. Наявність копії сама по собі безпечна: витіснення стає видимим лише після її commit.
3. При нечитабельному target, але валідному input, reducer нового `Inactive` scope повертає `CandidateRejected`; при невалідному input — `InvalidInput`. Тим не менш загальний шлях [`local.Store` → accepted/revision/commit](../../src/plugin/lifecycle_authority_core.hpp#L1672) безумовно публікує `w`, навіть якщо candidate не сформований. За `usableCandidate=false` функція [`MakeScopeRoom`](../../src/plugin/lifecycle_authority_core.hpp#L2542) не витісняє непідтверджений Candidate, але все ще може вибрати незахищений `DialoguePhase::None`; не стверджувати, що довільний provider, recovery, активний Dialogue, baseline або last Writer автоматично витісняються: чинні перевірки захищають перелічені там стани.
4. `accepted` означає прийняття/обробку події Authority, а не доказ застосування корекції чи успішного native store. Корекція setter вимагає окремого `prepareArgument`. Відхилена подія може мати цілеспрямовану state transition: виправлений invalid B комітить лише скасування і повертає `accepted=false`. `revision` є глобальною версією projection, не номером конкретної камери. Фактична зміна projection потребує одного нового revision; ідентичний no-op/reject — ні.
5. [`PrepareWriterArgument`](../../src/plugin/lifecycle_authority_core.hpp#L2358) вимагає збігу revision і порядку invocation. Тому зайвий commit іншого scope може скасувати ще не спожитий Writer permission. Це випливає з реалізації; звичайний adapter приймає й готує Writer під serialized gate в одному виклику, тому не заявляти, що довільний setter обов’язково перериває вже виконуваний production Writer. Низькорівнева регресія receipt має прямо назвати контрольований порядок та не підміняти доказом конкурентного runtime. Реальний commit, зокрема валідний candidate іншої камери чи цілеспрямоване скасування B, закономірно змінює загальний revision і може інвалідувати старий unconsumed receipt за чинним контрактом.
6. Reducer має значущі stateful результати для **наявних** scopes: `InvalidInput` у `Candidate` скидає кандидат, `CandidateCancelled`/`CandidateRejected` можуть завершити гіпотезу, provider admission/retirement і recovery мають окремі умови. Не вводити загальну перевірку `!usableCandidate → return` перед перевіркою наявного scope: вона відріже необхідні скасування, зокрема вже виправлений invalid B, або змінить provider. Наявний fallback observed receiver у reducer при `sourceRelationValidated=false` не слід тихо скасовувати для валідних входів; такий candidate не є доказом identity або дозволом коригувати Writer.

### Рекомендований механізм

**Production scope:** `src/plugin/lifecycle_authority_core.hpp`, лише `Authority::Accept(const SetterEvent&)` та, якщо це справді потрібно для ясного результату, невеликий локальний helper усередині цього шляху. Не міняти `MakeScopeRoom` глобально: її використовують і Writer/інші події, для яких інші правила допуску. Не змінювати сигнатури, FOV-математику, provider tracker, recovery або `DialogueAdapterPort` без доведеної необхідності.

1. До `MakeScopeRoom` визначити, чи `raw.scope` уже існує в **committed** `state_`. Для **відсутнього** scope callback без `usableCandidate` (`source=0`, невалідний/nonfinite FOV, нечитабельний/невалідний target) повертається як `accepted=false`, `prepareArgument=false`, нативний аргумент незмінний, revision і вся projection без змін. Це стосується як нативного, так і перевірюваного загального `SetterEvent`: scope не існує, тож він не може володіти candidate/provider/recovery, який треба скасувати. Наявні початкові перевірки gate/ABI залишаються.
2. Для нового scope з придатними raw-даними зберегти наявний staged `MakeScopeRoom` і виконання reducer у приватній `w`, але комітити створення/можливе витіснення **лише якщо reducer фактично сформував `CandidateCaptured`** для цього нового scope. Якщо reducer повернув `InvalidInput`, `CandidateRejected`, `NonGameplayReset`, `ExclusionReset` чи інший результат без нового кандидата, відхилити всю приватну `w`, зокрема staged eviction, без revision; аргумент залишити нативним. Перевірити інші фактичні reducer actions через існуючі tests: новий порожній scope не має prior `nativeProvider`, `activeArmingId` чи prior lifecycle; causal provider для неіснуючої області не може бути доведеним. Жоден fallback не повинен перетворювати відхилений reducer на прийняте створення порожньої області.
3. Дозволити новому валідному receiver отримати `CandidateCaptured`, revision +1 та штатні правила capacity, включно з наявними victim protections, **без попереднього Writer**. Не вимагати `sourceRelationValidated=true` додатково до попереднього контракту для самого кандидатного спостереження: reducer уже вміє зберегти observed receiver і не надає від цього доказ validated identity. Перевірити, що незавалідована ідентичність не отримує права фінальної корекції Writer до наявного identity gate. Подальша validation може відновитися; це не дозвіл ототожнювати receiver з валідованим.
4. **Наявний scope:** залишити обробку по суті стану. Невалідний callback того самого непідтвердженого B має зберігати вже реалізоване локальне скасування, `accepted=false`, один revision, незмінний XMM1 і без широкого revoke. Відхилення чужого source/thread/receiver, яке не скасовує стан цієї області, не повинно змінювати її state. Existing `Candidate` із `InvalidInput`/нечитабельним target може вимагати скидання згідно з чинним reducer; зберегти це й показати змістовний commit. Не переводити всі `stateReset`, `ProviderCallbackIgnored` або invalid в blanket reject: спочатку врахувати tracker, ownership і фактичний стан. Не розширювати виправлення на зміну класифікації валідного callback в існуючому scope без конкретного контрприкладу.
5. Причину no-op відхилення позначити у наявному trace, наприклад `new-scope-invalid` / `new-scope-not-admitted`, не створюючи нового функціонального залежного шляху, журналу чи корекції. Ухил від commit зберігає `decision.revision = state_.revision`; accepted лишається false. Для локального скасування B зберегти встановлений revision/trace. Діагностика не змінює рішення. Окремо перевірити, що `Reject` після staged reducer не публікує Camera State, не додає scope та не запускає RevokeScopeEffects.

### Послідовність реалізації та критерії

Поточне доручення — лише аналіз; на реалізацію та запуски потрібне наступне окреме доручення користувача. Після його отримання Executor звіряє hashes [`cancel-candidate-sha256.json`](../../build-artifacts/dialogue-contract-audit/cancel-candidate-sha256.json), не змінює сторонній scope, додає обмежені регресії, показує RED на поточному candidate і GREEN після цільового виправлення; потім потрібні цільові й штатний погоджений NonGraphics набір із host-safety supervision/cleanup. Production ASI, інсталяція і гра залишаються окремими дозволами. Не вимагати нового глобального аудиту.

| ID | Передумова / виклик | Очікування та рівень доказу |
| --- | --- | --- |
| S1 (C3) | Активний episode A, непідтверджений B у R1; `ProcessNative` R2 з валідною vtable/receiver, валідним input і нечитабельним target. | `accepted=false`, нативний XMM1, R2 відсутній, повна projection/revision та B unchanged; наступний допустимий B2 підтверджує пару. RED до, GREEN після, OFF/ON. |
| S2 (C7) | Новий receiver: input `NaN`, нескінченність/поза діапазоном; target unreadable, NaN/поза діапазоном; source/thread нуль; Authority not ready/stopping. | Немає нового scope/eviction/revision, no-op і pass-through. Нуль source/thread відхиляється на відповідній наявній boundary; перевіряти бітову незмінність XMM1 для NaN. |
| S3 capacity | Заповнити `MaxScopes`: захищені active Dialogue, baseline/lastWriter, provider/recovery/effects; включити окремий незахищений inactive scope як потенційну жертву; подати S1 до R2. Окремо — немає придатної жертви. | Для invalid callback множина і вміст scopes, ownership, effects, revision повністю незмінні; жодна жертва не видалена. Для другої конфігурації також no-op. Покрити ініціалізований стан, а не лише кількість. Це RED на поточній реалізації в першій конфігурації, GREEN після. |
| S4 staged rollback | Таблиця повна з придатною жертвою, raw-valid новий setter у контексті `cinematicSelectionActive`, де reducer відхиляє новий candidate (`NonGameplayReset`). | Ні staged eviction, ні порожній scope не комітиться, revision unchanged; активний Cinematic/recovery не змінено. Показати RED/GREEN, якщо передремонтний шлях відтворюється. |
| S5 легітимний receiver | Валідний новий R2, нативні `110→100°`, target `70°`, без попереднього Writer; R1 має активний episode. | Перший R2 створює Candidate, revision +1; друга узгоджена подія може активувати R2, R1/його provider/recovery і effects не перезаписуються. Для повної таблиці перевірити дозволену eviction тільки незахищеної жертви. Окремо observed-but-unvalidated receiver: не зламати чинне накопичення candidate, не надати Writer correction без validated identity. |
| S6 необхідний commit | Той самий непідтверджений B1 → invalid B → B2 → B3; окремо наявний entry `Candidate` → invalid власного callback. | B скасовується рівно раз із `accepted=false`, revision +1, pass-through, B2 не підтверджує, B3 підтверджує. Existing entry Candidate має виконати свій наявний reducer reset; перевірити phase і revision без висновку, що це no-op. Повторний invalid без нового B не комітить cancellation. |
| S7 provider/recovery | Existing provider-owned/arming/посткатсценовий recovery scopes та callback з недостатніми даними; інший scope і effects. | Зберегти чинний шлях meaningful reset/ignore/admission, не накласти new-scope guard на існуючі стани. Порівняти OFF/ON і provider/recovery state/permissions до/після; наявні provider regressions не послаблювати. |
| S8 Writer receipt | Під gate створити unconsumed WriterInvocation через low-level Authority fixture, далі S1 або S3 invalid, потім `PrepareWriterArgument`; окремо S5 валідний candidate, окремо S6 цілеспрямована cancellation. | Для no-op invalid revision не змінюється й receipt зберігає чинність за інших однакових передумов; при реальному commit нова revision відхиляє старий receipt. Це контрольований offline order, а не твердження про спостережений reentrant runtime. Перевірити також інші умови invocation та cleanup observation. |
| S9 суміжні repair | C1–C8 з попереднього розділу, три endpoint negative controls, independent output store, режими Gameplay/Dialogue і Diagnostics OFF/ON. | Нієї попередньої гарантії не втрачено: endpoint до native B, delayed Writer, відсутність Writer і foreign callbacks; 107.042° без передачі за одним числом, без подвійної корекції. |

Усі сценарії — production-path/harness із симульованим native store; жоден сам по собі не доводить поведінки гри. Критерії готовності: S1–S4 демонструють заявлену чутливість до дефектного шляху і проходять після виправлення; S5–S9 та чинні цільові тести проходять, canonical PASS/SKIP зафіксовано, identity candidate і cleanup підтверджено. Тільки після незалежного рев’ю визначається готовність до окремо дозволеної production-збірки та ігрового приймання. Не підміняти відкритий known-risk контекстної класифікації обіцянкою абсолютної атрибуції Writer.


## Executor: допуск нового scope — результат реалізації

У [Authority::Accept](../../src/plugin/lifecycle_authority_core.hpp) невалідний новий scope відхиляється до копіювання projection і MakeScopeRoom. Для придатних даних виділення та можливе витіснення залишаються у приватній копії; коміт дозволено лише після CandidateCaptured. Відхилення залишає revision, аргумент і committed state незмінними. Наявний scope обробляється попереднім шляхом, включно з локальним скасуванням непідтвердженого B. MakeScopeRoom, provider, recovery, Writer, математичні перетворення та hooks не змінено.

### Докази S1–S9

- [RED](../../build-artifacts/dialogue-contract-audit/scope-red-final.log) показав відмови S1–S4, S7 і S8 на вихідному коді. [GREEN](../../build-artifacts/dialogue-contract-audit/scope-green.log) — S1–S8 пройшли. Сценарії виконуються для обох режимів Diagnostics.
- S1/S2 перевіряють чужий та невалідний ввід, незмінність аргументу і ключових полів projection, revision та наступну пару B. S3/S4 перевіряють відсутність витіснення на відхиленні, зокрема після staged reducer rejection. S5 перевіряє дозволене витіснення і валідний новий candidate без попереднього Writer, а також відсутність права Writer за непідтвердженої identity. S6 зберігає локальне скасування B та reset наявного entry candidate.
- S7 перевіряє ізоляцію нового невалідного scope від наявного стану recovery/arming. Повні provider handoff і recovery перевіряються чинними суміжними сценаріями. S8 перевіряє revision та чинність unconsumed Writer receipt у контрольованому порядку. Це не доказ конкурентного виконання runtime.
- S9 — [цільовий Writer та 20/20 CTest, три негативні контроли OFF/ON](../../build-artifacts/dialogue-contract-audit/scope-targets-final.log). Усі мутації дали очікувані відмови. [Canonical NonGraphics](../../build-artifacts/dialogue-contract-audit/scope-canonical2.log) — 64/64 виклики, один підсценарій пропущено, WARP не виконувався. Перший canonical виявив застарілий synthetic setter без target/source і спільний стан між S4 та S5 у запуску всіх сценаріїв. Фікстури уточнено, повторний набір пройдено. Процеси завершено, cleanup підтверджено.
- [SHA-256 candidate](../../build-artifacts/dialogue-contract-audit/scope-candidate-sha256.json) охоплює 326 вхідних файлів. Порівняно з попереднім candidate змінено лише lifecycle_authority_core.hpp і lifecycle_authority_m1_harness.cpp. SHA-256 manifest `3106BA2920C6107FEAE59AF11126DB7B189DF4D5815F2ABCF10492129D888816`.

Докази отримано офлайн із production adapters та симульованим native store. Візуальне приймання не виконувалося. Контекстна класифікація не доводить індивідуальне походження кожного Writer. Незалежне рев’ю та окремий дозвіл на production-збірку залишаються наступними етапами.

## Analyst: незалежне рев’ю допуску нового scope

**PASS — кандидат готовий до окремо дозволеної production-збірки та ігрового приймання.** Рев’ю обмежене останнім погодженим ремонтом, C1–C8/S1–S9 і безпосередніми наслідками. Підтверджених блокувальних дефектів у цій межі не виявлено. Ігрове приймання ще не проводилося і не вважається заміненим офлайн-перевірками.

У [SetterEvent](../../src/plugin/lifecycle_authority_core.hpp#L1431) до `Projection w` і `MakeScopeRoom` перевіряється невалідний **новий** scope; guard не застосовується до наявного scope з можливим змістовним скасуванням. Створення і потенційна eviction відбуваються приватно, а [commit](../../src/plugin/lifecycle_authority_core.hpp#L1680) можливий лише після `CandidateCaptured`. Раннє відхилення не змінює revision і лишає argument pass-through. Наявний локальний invalid-B commit лишається `accepted=false` із новою revision; валідний новий candidate іншої камери закономірно комітиться і змінює глобальну revision. Захист existing provider/recovery і чинні правила capacity не перенесено у глобальний `MakeScopeRoom`.

[S1–S8](../../tests/plugin/lifecycle_authority_m1_harness.cpp#L1588) перевіряють невалідний новий receiver та збереження B, діапазони, capacity і staged rollback, валідний інший receiver, meaningful cancellation та entry reset, ізоляцію provider/recovery і контрольований unconsumed Writer receipt. S9 покривають існуючі production-adapter Dialogue/Writer тести та три мутації endpoint. Це офлайн-перевірки: receipt-порядок синтетичний; native store симульований; індивідуальне походження Writer контекстно не доведене. S7 безпосередньо порівнює наявний recovery/arming при невалідному новому scope, а не вичерпно емулює всі provider handoff; окремі наявні provider-тести збережено. Порівняння projection у фікстурі охоплює важливі ownership/effect поля, а не кожен байт projection; для S1–S3 no-op додатково безпосередньо випливає з раннього return до копіювання, для S4 — із rollback приватної копії.

Перший canonical мав відмови synthetic setter і S5. [Уточнення synthetic setter](../../tests/plugin/lifecycle_authority_m1_harness.cpp#L1016) додає фактичні source та читабельний target 70° і залишає перевірку capacity, eviction і закриття старого observation; попередній нульовий source/нечитабельний target більше не є валідним новим candidate за погодженим контрактом. [Ізоляція S4/S5](../../tests/plugin/lifecycle_authority_m1_harness.cpp#L1832) виконує кожен сценарій окремою `ExerciseScopeAdmission(scenario)` з новим Authority: Cinematic setup S4 не забруднює S5, при цьому обидва assertions і перевірки capacity збережені. Це виправлення незалежності фікстур, а не приховування production-помилки.

Перевірені журнали: [RED S1–S4, S7–S8](../../build-artifacts/dialogue-contract-audit/scope-red-final.log), [GREEN S1–S8](../../build-artifacts/dialogue-contract-audit/scope-green.log), [20/20 цільових CTest і три endpoint-контролі OFF/ON](../../build-artifacts/dialogue-contract-audit/scope-targets-final.log), [64/64 canonical NonGraphics](../../build-artifacts/dialogue-contract-audit/scope-canonical2.log). Один hardlink subcase пропущено; WARP і graphics subcase не виконані. Наявний пропуск WARP не блокує цей неграфічний Dialogue/Authority ремонт, але не є доказом рендерингу чи результату в грі. C1/C2 RED/GREEN і три попередні endpoint-регресії залишаються частиною збережених доказів.

Ідентичність: перевірено всі **326/326** файлів [manifest](../../build-artifacts/dialogue-contract-audit/scope-candidate-sha256.json) проти поточного вмісту, розбіжностей/відсутніх немає; SHA-256 manifest `3106BA2920C6107FEAE59AF11126DB7B189DF4D5815F2ABCF10492129D888816`. Рев’ю було read-only щодо production-коду й тестів; прогони повторно не запускалися. Production ASI не збирався, гра, Git, коміти й стаття не змінювалися.


## Executor: production-збірка після PASS Analyst

- До та після збірки [маніфест](../../build-artifacts/dialogue-contract-audit/scope-candidate-sha256.json) перевірено повністю — 326/326, розбіжностей немає. SHA-256 маніфесту `3106BA2920C6107FEAE59AF11126DB7B189DF4D5815F2ABCF10492129D888816`.
- [Штатний build.cmd](../../build-artifacts/dialogue-contract-audit/production-build.log) успішний, production, timeline OFF, discovery OFF. Процесне дерево завершено. Повторні регресії не запускалися.
- [STALKER2CameraTweaks.asi](../../STALKER2CameraTweaks.asi) — ProductVersion 4.1.0, FileVersion 4.1.0.0, 3 793 920 байтів, SHA-256 `0ABB1F35659686AE6637F1137E5178A74F1C2884B1CE6D992DA5BD117F3F08B1`. PE x64 DLL; відбиток збігається з виходом production build tree. Версія відповідає чинній конфігурації CMake.
- Гру не запускали, ASI не встановлювали. Git, коміти, статтю й production-код не змінювали.

### Ручне приймання

1. Увійти в діалог із заздалегідь вибраним Native, Adaptive, Reduced і Disabled. Порівняти кінцеве кадрування на однаковій сцені, враховуючи можливий збіг режимів за певного FOV. Перевірити вхід, утримання, вихід і повернення до Gameplay.
2. Змінювати режим через Overlay та хоткеї між діалогами й під час діалогу. Перевірити своєчасність відображення вибору, збереження політики поточного episode та застосування нової до наступного; повторити кілька перемикань.
3. Перевірити послідовність діалог → катсцена → Gameplay і новий діалог, зокрема швидкі переходи та відмінні камери. Очікуються плавне повернення без подвійного HorPlus і збереження коректної корекції.
4. Повторити з Diagnostics OFF та ON після перезапуску. Функціональна поведінка має збігатися. Остаточне підтвердження в грі залишається відкритим.


## Analyst: системний перегляд незалежності модулів після проваленого приймання

### Статус, докази та межі

**FAIL.** Візуальне спостереження користувача і повний доступний журнал поточного запуску підтверджують втрату Gameplay HorPlus після першого діалогу. Це не свідчення недостатності WARP чи графічного тесту: кінцевий readback уже показує нативний кут замість запланованої корекції. Не стверджувати, що Dialogue чи Cinematics взагалі більше не працюють, або що відома причина попередніх нестабільних запусків.

Журнал `STALKER2CameraTweaks.log`, PID 7328, SHA-256 `C13C88B792A83D1B325D06E7C849A1C5520ED996E8E33A43197E895E82D9E6EA`, містить ASI `0ABB1F35659686AE6637F1137E5178A74F1C2884B1CE6D992DA5BD117F3F08B1`, що збігається з артефактом описаної вище збірки. Diagnostics ON, Gameplay RuntimeCombine, Dialogue Adaptive, 32:9. Setter A починає candidate з `90.6395798°`, target `70°`; далі фаза стає Active. Exit B досягає `90.6557388°`; спостерігається phase 3 → 0, а потім той самий B повторно подає `input=target=90.6557388°` і створює candidate phase 1. `writerTransactionId=1563` дає `TransitionAmbiguous`, `CINEMATIC_PASS_THROUGH_UNCLASSIFIED`, `mutateFov=0` і фактичний post-store/post-process `90.6557388°`; попередній transaction 1562 мав `127.39212°` при input `90.6550064°`. При 32:9 корекція `90.6557388°` від 16:9 становила б приблизно `127.3927°`. Серія підтверджує 97 Writer до ID 1659, а не лише один кадр. Асинхронний журнал може публікувати операційні і діагностичні записи із затримкою: для кореляції використано ID, event sequence та observed UTC; не вважати порядок рядків абсолютним часом виконання.

**База порівняння.** [Маніфест перед задачею](../../build-artifacts/camera-log-interleaved/dialogue-final-inputs-after.sha256) ідентифікує конкретні вхідні файли стану до цієї серії. Порівняння відбитків із поточними файлами виявило змінені `CMakeLists.txt`, `src/dialogue/dialogue_fov.cpp/.hpp`, `src/plugin/camera_writer_transaction.hpp`, `src/plugin/lifecycle_authority_core.hpp`, `src/plugin/lifecycle_authority_dialogue_port.hpp`, `src/plugin/lifecycle_authority_writer_port.hpp`, `src/plugin/runtime.cpp`, `tests/plugin/lifecycle_authority_callback_model.hpp`, `lifecycle_authority_m1_harness.cpp`, `lifecycle_authority_transition_model.hpp`, `runtime_native_adapter_harness.cpp`. Збіг відбитка підтверджує незмінність [dialogue_boundary_transaction.hpp](../../src/plugin/dialogue_boundary_transaction.hpp), але не доводить незмінності його ефективної поведінки в новому оточенні.

Точну копію базового `camera_writer_transaction.hpp` знайдено в `build-artifacts/callback-mutations-bb264efe6a264813a984f16bc6256ad3/shadow/src/plugin/` за SHA-256 `754475a00cf3d4ea…`, і її можна порівнювати посимвольно. Для базового `lifecycle_authority_core.hpp` (маніфест `b28520eb38320490…`) і `runtime.cpp` (`50ae828cec184259…`) точну копію в перевірених артефактах не знайдено. Наявні mutation-tree і shadow мають інші відбитки; це корисні історичні орієнтири, але не доказ точного повного diff. Тому тут не приписано кожен рядок core або runtime саме цій задачі й не заявлено, що повний вихідний diff реконструйований. Відновлення точних версій за відбитками з наявних авторизованих архівів — обов’язкова частина інвентаризації Executor; не використовувати Git без окремого дозволу. Якщо джерела недоступні, у фінальному висновку зберегти це обмеження, а не видавати близьку копію за базу.

### Фактичний шлях втрати та системний дефект

1. [RetireOrdinaryDialogueEpisode](../../src/plugin/lifecycle_authority_core.hpp#L2356) після endpoint і відповідного фізичного Writer локально очищає episode. Наступний легітимний повтор terminal setter проходить [SetterEvent](../../src/plugin/lifecycle_authority_core.hpp#L1431), загальний reducer і знову формує Candidate. Реальність саме такого повтору підтверджує журнал; припущення, що після endpoint більше не буває setter, неправильне.
2. [BindNativeWriterFacts](../../src/plugin/lifecycle_authority_core.hpp#L2407) допускає candidate до розгляду як unclaimed native input, але [GameplaySample](../../src/plugin/lifecycle_authority_core.hpp#L1243) відхиляє його через будь-яку фазу Dialogue, відмінну від None. [Correction-only fallback](../../src/plugin/lifecycle_authority_core.hpp#L2137) також вимагає None. [ResolveCorrectionOwner](../../src/plugin/lifecycle_authority_core.hpp#L2840) дозволяє Gameplay лише через `Current` baseline, тоді як [RetainCompatibleBaseline](../../src/plugin/lifecycle_authority_core.hpp#L2855) переводить його в `Retained` під час активного Dialogue. [Фізичний Gameplay шлях](../../src/plugin/lifecycle_authority_core.hpp#L2200) залежить від отриманого owner або Active/Exiting route; Candidate в нього не входить. Таким чином непідтверджена гіпотеза Dialogue може одночасно заборонити нове підтвердження Gameplay і його незалежну корекцію.
3. Механізм очищення stationary candidate через Writer [вимагає Current](../../src/plugin/lifecycle_authority_core.hpp#L1852), а [сам helper](../../src/plugin/dialogue_boundary_transaction.hpp#L198) додатково вимагає тотожність receiver, актуальну identity/epoch, валідний aspect і близькість до baseline. Вхід і terminal відрізняються приблизно на `0.01616°`, але журнал не показує повний фактичний Gameplay baseline, його trust та кожну умову helper. Отже, точний внутрішній предикат, що відхилив очищення саме цього запуску, не доведено. Архітектурний цикл Candidate → заборона Gameplay admission → неможливість відновити Current достатньо встановлено кодом; його прояв як pass-through підтверджено журналом.
4. Дефект не можна звести до заміни `Current` на `Retained`, безумовного видалення Candidate, збільшення допуску або додавання таймера. Retained не є автоматично свіжим і валідним джерелом нового Gameplay baseline; Candidate може бути початком справжнього діалогу; сирий числовий збіг не доводить походження Writer. Потрібно розділити право обчислити поточний Gameplay FOV, право оновити baseline та стан гіпотези Dialogue.

### Вплив усієї серії змін і продуктові гарантії

До задачі за контрактом користувача Gameplay мав відновлюватися після завершення діалогу; Dialogue міг працювати з вимкненим Gameplay; Cinematics і recovery не повинні отримувати чужу корекцію. Це продуктові вимоги, а не доказ того, що кожна з них була бездоганно реалізована в початковій базі. Точна базова копія Writer показує, що ordinary Dialogue mapping у Writer і його спеціальна обробка під час Gameplay disable були додані в цій серії. Ця зміна обґрунтовувалася підтвердженим незалежним нативним Writer, який обходив підготовлений setter; простий повний rollback Writer поверне дефект політики. Водночас перенесення transform не виправдовує залежність життєздатності Gameplay від Candidate.

Перевірити як потенційно дефектні, а не вважати збереженими за фактом попереднього PASS, усі такі групи: (а) перенесення звичайної Dialogue-політики із setter у Writer та складення з Gameplay у [camera_writer_transaction.hpp](../../src/plugin/camera_writer_transaction.hpp#L1095); (б) episode, exit-pair, suspension, endpoint і повторне використання setter у [Authority](../../src/plugin/lifecycle_authority_core.hpp#L1431); (в) route, correction owner, admission, epoch та baseline у [Writer Authority](../../src/plugin/lifecycle_authority_core.hpp#L1750); (г) фізичні гілки HorPlus, RuntimeCombine, AspectRecalculation, deferred mode і restore при Gameplay OFF; (ґ) застосування зміненої `TransformExitSample` до фактичної цілі B; (д) native provider handoff, Cinematic selection, recovery/exclusion і source replacement; (е) приймання Setter, обмеження таблиці, глобальна revision і Writer receipt; (є) ports, runtime wiring, provenance, native store і post observers; (ж) Diagnostics ON/OFF та тестові моделі/реєстрацію CMake. Жодна група не отримує імунітету через попередній звіт.

Проміжний D1 gate був архітектурно надмірним: невідомий setter міг призупинити Writer до повернення A, яке гра не гарантує. Поточна exit-модель частково відмовилася від цього припущення, але [ordinaryWriterSuspended](../../src/plugin/lifecycle_authority_core.hpp#L1580) і контекстна класифікація все ще потребують перевірки їх фактичного впливу на кожен Writer. Новий endpoint-retirement має цінність для повторної активації, але його зв’язка з Candidate показує реальну регресію. Прийняті раніше scope admission і цільові перевірки не є підставою автоматично їх залишати: зберегти лише необхідні інваріанти, а конкретні механізми переглянути за результатами сценаріїв. Відсутній нативний доказ походження Writer лишається реальним обмеженням, а не дозволом утримувати Gameplay заблокованим.

### Чому тести і моє рев’ю пропустили

[CheckDialogueEpisode](../../tests/plugin/runtime_native_adapter_harness.cpp#L2828) після `setter(B, endpoint)` і terminal Writer перевіряє наступний Writer та одразу починає нову траєкторію C; він не відтворює фактичний повтор `setter(B, endpoint)` між terminal Writer і наступними Writer. У фікстурі не перевірено тривалий фізичний output після створення повторного stationary Candidate при попередньому baseline Retained. Ці assertions можуть проходити й тоді, коли реальна послідовність ламається. Підтвердження кінцевого store та незалежні числові oracle перевіряють точність заданих послідовностей, але не їх повноту; 64/64 викликів не доводять повного покриття переходів.

Моє останнє PASS було надто вузьким: я перевірив нові S1–S9 і локальні зміни допуску, не вимагаючи повного production-сценарію повернення Gameplay з повторним terminal setter і суміжних модулів. Більше того, раніше прийняв припущення про життєвий цикл та межі фікстур, не звіривши їх із можливими повторними нативними callbacks після завершення. Це помилка Analyst, а не доказ помилки користувача чи гри. Успішні попередні рев’ю і GREEN не підтверджують сукупної функціональної незалежності.

### Рекомендоване цілісне рішення для Executor

Основний принцип: **гіпотеза Dialogue не володіє Gameplay і не може сама відбирати в нього право обробки поточного нативного Writer**. Episode, окремі entry/exit траєкторії, дозвіл на обчислення поточного виходу та довіра до Gameplay baseline — різні речі. Не вводити новий диспетчер, хук, таймер чи нескінченну історію.

- Зберегти один фізичний Writer pipeline з явними рішеннями: ідентичність/допуск native sample; Cinematic/recovery/provider precedence за їхнім обґрунтованим контекстом; підтверджена ordinary Dialogue policy; окремо Gameplay transform за його enable/mode/aspect. Порядок композиції Dialogue → Gameplay із захистом від повторного mapping потрібен для незалежної нативної траєкторії. Розглянути повернення до старого setter-шляху лише якщо відтворений незалежний Writer теж коректно обробляється; повний rollback без цього поверне встановлений дефект.
- Для Candidate дозволити той самий **correction-only** фізичний Gameplay шлях, який був би дозволений за аналогічних підтверджених native/source/output/aspect/flags та відсутності cinematic selection, provider arming, recovery і post-cinematic exclusion без цього кандидата. Не вважати candidate доказом Gameplay і не оновлювати/не підвищувати Gameplay baseline лише на його підставі. Native proof, scope/receiver, epoch, identity і quarantine зберігаються; уже скориговані та непідтверджені значення не перетворювати повторно. Якщо потрібні додаткові реальні факти для безпечної відмінності конкретного випадку, їх треба показати явно, а не підміняти числовою евристикою.
- Привести `BindNativeWriterFacts`, `GameplaySample`, `ResolveCorrectionOwner`, correction-only і `physicalGameplay` до одного узгодженого контракту: tentative Candidate може зберігатися для подальшої активації, але не забороняє незалежний дозволений Gameplay output. Окремо визначити відновлення Current baseline лише зі свіжого дозволеного gameplay sample; Retained можна використовувати як контекстне посилання тільки з перевіреною identity/epoch і без видавання його за Current. Не промотувати baseline з Dialogue/кінцевого значення тільки тому, що воно близьке до старого.
- Переглянути endpoint і stationary callbacks як ідемпотентну послідовність: повтор завершеної траєкторії не має створювати нескінченне блокування або нову активну policy; справжній наступний descending entry повинен захопити коректну baseline і обрану на той момент policy. За необхідності candidate може залишитися тимчасовою гіпотезою, якщо це не впливає на незалежний output; не ігнорувати всі stationary setters і не вимагати повернення A.
- Перевірити кожне місце, де `ordinaryWriterSuspended`, rejected callback або exit classification впливають на корекцію: відхилення конкретного невідомого setter не повинно знищувати підтверджений episode або безстроково відключати незалежний Gameplay. Контекстна класифікація має явно прийнятий ризик неоднозначного нативного Writer; не повертати довічне source ownership як умову прогресу. Межі provider/epoch/receiver/recovery перевіряти на фактичних переходах і не скасовувати автоматично.
- `accepted`, revision і staged scope eviction мають відображати реальну зміну стану; no-op не інвалідує інші scopes або їх receipt, цілеспрямоване скасування може зробити потрібний commit. Зберегти ізоляцію provider/recovery і bounded capacity за контрактом, але прибрати надлишкові локальні gates чи дублювання, якщо повний перегляд виявить, що вони не потрібні. Не вимагати збереження всіх проміжних реалізацій.

### Детальна послідовність реалізації та приймання

1. Звірити маніфест бази, поточні відбитки і всі 12 змінених файлів; для повного точного diff знайти копії за повними SHA-256, без Git. Зробити таблицю кожного production hunk: контракт, фактичний виклик, наслідок для трьох модулів, рішення залишити/спростити/скасувати. За відсутності базової копії позначити невизначені hunks і перевірити поточні шляхи без припущень про їх походження. Не починати зміни з локального патчу лише terminal setter.
2. У `src/plugin/lifecycle_authority_core.hpp` упорядкувати рішення Setter/Writer за наведеним контрактом; переглянути `Accept(SetterEvent)`, `Accept(WriterEvent)`, `BindNativeWriterFacts`, `GameplaySample`, `ResolveCorrectionOwner`, `RetireOrdinaryDialogueEpisode`, `RetainCompatibleBaseline`, `IsQuarantined` і коректність commit/revision. За потреби точково узгодити `dialogue_boundary_transaction.hpp` і відповідні ports. У `camera_writer_transaction.hpp`, `dialogue_fov.cpp/.hpp`, `runtime.cpp` перевірити обидві фізичні гілки, argument provenance та використання mapping; не додавати паралельний другий механізм корекції. Виводити рішення з реальних викликів, а не з назв полів.
3. До виправлення додати RED regression через фактичні production adapters у `tests/plugin/runtime_native_adapter_harness.cpp`: gameplay reference `90.6395798°`, 32:9, entry A → target `70°`, підтверджений exit B до `90.6557388°`, Writer endpoint, **повтор B з input=target=90.6557388°**, щонайменше кілька наступних Writer з тим самим receiver і валідним output/flags/aspect. Перевіряти фактичний симульований native `RBX+0x30` і post-store/post-process, очікувати HorPlus приблизно `127.3927°` за незалежною формулою `2 atan(tan(FOV/2) × (32/9)/(16/9))`, а не `90.6557388°`. Точне значення та допуск вирахувати в oracle з double, не викликом production. Записати фактичний RED у поточному кандидатові до зміни production; Diagnostics OFF та ON.
4. Порівняльна матриця інтеграційних тестів: звичайний Gameplay до першого діалогу; різні кількості повторів endpoint, включно з нулем, багатьма й затриманим Writer; новий entry C після повторів і без проміжного Writer; завершення entry/exit при різних нативних цілях B та незмінній episode policy; неприйнятний/інший setter між вихідними відліками; після нового entry повторна активація і вихід. Перевіряти повний кінцевий FOV кожного Writer, фазу, identity, стан policy та baseline trust, а не лише прийняття події. Для Candidate окремо показати, що Gameplay output живий, але непідтверджений Writer не стає baseline чи Dialogue policy.
5. Перевірити Gameplay HorPlus/RuntimeCombine/AspectRecalculation та OFF → ON, перший і наступні writer після OFF, aspect restore/deferred transition; усі Dialogue policies із незалежними числовими oracle і без подвійної корекції; Gameplay OFF із працюючим Dialogue; Dialogue OFF із працюючим Gameplay. Додати Cinematic selection/active/exit, provider continuation, recovery/exclusion, різні receiver/output/thread/generation, зміну settings/epoch, source replacement та несправжні й уже скориговані входи. Вимога: під час реального захищеного cinematic/provider/recovery нова candidate-логіка не застосовує сторонній Gameplay transform; після підтвердженого завершення незалежний Gameplay повертається без нового Dialogue callback. Не стверджувати, що всі недоступні нативні походження можна ідеально розрізнити.
6. Переглянути fixture models і CMake на відповідність production та реальному порядку подій. Мінімальні негативні контролі мають падати при вимкненні Gameplay transform після Candidate, неправильному підвищенні baseline, втраті Dialogue policy, подвійній корекції й застосуванні Gameplay до підтверджено захищеного Cinematic/recovery. Показати RED саме на потрібних assertions, не на setup. Повторити необхідні цільові та штатні перевірки після реалізації, з чесним обліком пропусків; для graphics/WARP не видавати відсутній прогін за доказ.
7. Звітувати повний перелік фактично змінених файлів і рішень залишити/спростити/відкотити, RED/GREEN, причини збережених обмежень, перевірені відбитки та окремо невідомі факти. Перед збіркою потрібне незалежне системне рев’ю цього кандидата. Ігрове приймання — окремий етап; доки його не пройдено, не заявляти про усунення фактичної регресії в грі.

Поточна робота — тільки аналіз і план. Production-код, тести, ASI, гру, Git і статтю не змінено; тести не запускалися. Повний точний diff базового core/runtime залишається незакритим обмеженням наявних копій, а не прихованим PASS.


## Analyst: остаточне рішення щодо незалежності модулів і недоторканності тестів

### Обсяг і авторитет цієї редакції

Ця редакція замінює попередній розділ у частині невизначеного завдання Executor вибрати архітектуру, повторно шукати точну базу та додавати регресії до наявного harness. Вона визначає рішення нижче. Попередні розділи залишаються історією та доказами, а не паралельними обов’язковими контрактами. Уся сукупність production-змін є предметом перевірки, включно з раніше схваленими. Цей запис не є дозволом на реалізацію, збірку чи запуск гри.

### Системний висновок і вибір рішення

Поточна архітектурна помилка — змішування **допуску поточного Writer до обчислення виходу**, **допуску FOV як нового Gameplay baseline** та **припущення про Dialogue**. Фаза `Candidate` є гіпотезою, однак її перевіряють як заборону Gameplay. Запропонований раніше додатковий candidate-specific correction-only дозвіл додав би ще один виняток до цієї системи. Він не приймається.

Замість цього зберегти один наявний звичайний шлях фізичного Gameplay Writer, а **прибрати залежність загального допуску цього шляху від None/Candidate**. Candidate залишається непідтвердженим і не надає Dialogue policy, не підтверджує походження свого FOV і не змінює Gameplay baseline. Окремий наявний механізм `GameplaySample` і далі визначає, чи справді можна оновити baseline. Значення `Retained` не підвищувати до `Current` через одне числове співпадіння. `correctionOnlyAdmitted` залишити лише наявним позначенням результату, якщо воно потрібне споживачам; не використовувати як нову незалежну підсистему або право, прив’язане до Candidate.

Сусідня зайва залежність — `ordinaryWriterSuspended`: один неоднозначний setter призупиняє підтверджений episode до повернення A, хоча гарантії такого повернення немає. **Скасувати це глобальне призупинення.** Непідтверджена подія не змінює policy episode і не переводить його у вихід. За відсутності підтвердженого виходу допустимий Writer у контексті чинного episode продовжує отримувати зафіксовану Dialogue policy; після двох узгоджених вихідних відліків діє наявна класифікована exit-траєкторія. Некоректні receiver/thread/generation/provenance, provider, cinematic та recovery як і раніше не отримують права через цю зміну.

Це навмисний контракт контекстної класифікації, а не доказ індивідуального походження Writer. Якщо факти двох різних джерел однакові, система може тимчасово застосувати policy активного episode до стороннього нативного відліку на тому самому контексті. Натомість один чужий callback не може необмежено вимкнути діалог. Абсолютна ідентифікація за наявними сигналами не доведена; не повертати її під виглядом іншого прапорця, таймера або вимоги повторного A. Ця зміна відмовляється від проміжного D1-контракту «після B завжди native Gameplay до A»; вона узгоджується з раніше прийнятою контекстною моделлю, але її конфлікт із наявними тестами нижче необхідно вирішувати за чинним правилом, а не приховувати.

### Рішення по production-механізмах

1. **`src/plugin/lifecycle_authority_core.hpp`, `Accept(WriterEvent)` та owner resolution.** У загальному розгалуженні на [lifecycle_authority_core.hpp:2137](../../src/plugin/lifecycle_authority_core.hpp#L2137) прибрати останню перевірку `current == end || dialogue == None`: вона і є зайвою залежністю. Не додавати окрему гілку `Candidate`. Перед загальним вибором Gameplay зберігати наявні перевірки native provenance, валідності source relation/output/aspect/flags, режиму, quarantine та вимог RuntimeCombine щодо viewport; також не дозволяти звичайний шлях на недозволеній ділянці активної post-cinematic exclusion. Вже наявний спеціальний provider-awaiting-endpoint та recovery шлях зберегти з їхнім власним контрактом, не розширювати їх через Candidate. Якщо безпечний фізичний readback не підтверджено, не пропонувати FOV mutation.

   `ResolveCorrectionOwner` може і надалі вибирати Gameplay за Current baseline, але його результат не є єдиною підставою для звичайної фізичної обробки: загальний шлях незалежного Writer після цих самих перевірок використовується для всіх не-owned станів. Candidate не входить до confirmed Dialogue route, cinematic чи recovery. Уникай другого рівноправного розрахунку FOV: owner в обох випадках приводить до того самого `ProcessGameplayPhysicalWriter`, а не до окремої математичної реалізації. Preserve `AlreadyTransformed` guards, enable/mode, pending transition і native physical readback. Наявні `exclusionSuppressed`, `providerAwaitingSetterAtGameplayEndpoint`, `recoveryOnlyEndpoint`, `lateRecoveryFrame` і `nativeProviderOutput` залишаються пріоритетними; не замінювати їх загальним `Candidate → Gameplay` правилом.

2. **`GameplaySample`, `BindNativeWriterFacts`, baseline і candidate cleanup.** У [GameplaySample](../../src/plugin/lifecycle_authority_core.hpp#L1243) залишити заборону записувати baseline за Candidate/Active/Exiting: вона захищає від забруднення нативною траєкторією діалогу і не повинна керувати поточним FOV. `BindNativeWriterFacts` залишає Candidate unclaimed, але не оголошує сам Candidate доказом Gameplay. `RetainCompatibleBaseline` і перевірки epoch/source не послаблювати; `RetireStationaryDialogueCandidateOnGameplayWriter` не змінювати на прийняття Retained. Немає вимоги очищувати Candidate для застосування фізичної корекції: повтор endpoint може залишатися гіпотезою до наступної релевантної події. Наступна коректна descending-траєкторія повинна формувати активний Dialogue із зафіксованою на її початку policy та коректним власним start/reference. Наявний `CandidateTracker::Observe` у `src/dialogue/dialogue_state.cpp:122` при зміні source або target повертає Cancel, а `ProcessDialogueBoundary` на `dialogue_boundary_transaction.hpp:449` скидає стан і не використовує цей самий callback для нового кандидата. Тому в `ProcessDialogueBoundary` після Cancel із причиною SourceChanged або TargetChanged і лише для вже непідтвердженої звичайної гіпотези на тому самому валідованому receiver та generation: якщо поточний callback має валідні source/FOV/target і `nativeTarget < incomingFov - transformEpsilon`, одразу створити новий Candidate з поточним incoming FOV, source, target і receiver binding, як у штатній гілці Inactive. Не активувати новий episode на цьому самому callback: наступний відповідний спад має незалежно підтвердити вхід. Якщо ці умови не виконані, залишити чинне скасування без повторного захоплення. Не застосовувати це правило до підтвердженого episode, provider, cinematic або recovery; не оновлювати Gameplay baseline і не використовувати числовий збіг зі старою ціллю.

3. **`Accept(SetterEvent)` і Writer continuation.** У [confirmedOrdinary](../../src/plugin/lifecycle_authority_core.hpp#L1485) прибрати запис `scope.ordinaryWriterSuspended = !sameEntry` та всі інші функціональні запис/читання цього поля, включно з умовою `ordinaryContinuation` на [2080](../../src/plugin/lifecycle_authority_core.hpp#L2080). Прибрати саме поле зі `ScopeState`; не замінювати його аналогом. У `DialogueGateTrace` і runtime-форматуванні видалити або стабільно показувати відсутність старої причини suspension без введення нового функціонального стану; діагностика має лишатися спостерігачем. `rejectUnrelated`, одноразовий commit скасування непідтвердженого B, revision, перевірки receiver/thread/generation, перевірку вихідної цілі, двох зростаючих відліків та збереження класифікованого B після сторонніх callbacks залишити. При неоднозначному B фаза/політика/owner епізоду не змінюються. Скасування B не має скасовувати A. Не прирівнювати зміну адреси чи один числовий збіг до передачі епізоду.

4. **Episode і мапування.** Зберегти `RetireOrdinaryDialogueEpisode` лише після обробки endpoint фізичним Writer або перед наступним валідним entry за відсутності Writer; не перетворювати факт смерті UObject на передумову. Зберегти вихід до фактичної нативної цілі B у `dialogue::TransformExitSample`; не повертати примусову ціль старого baseline. Нативний ordinary Setter залишається нативним, `ResolveOrdinaryDialogueWriterFov` застосовується один раз до незалежної траєкторії Writer до Gameplay HorPlus; не застосовувати його повторно до PreparedDialogue/ModCorrectedOutput/EffectiveReadback. Зберегти обидві гілки `camera_writer_transaction.hpp`, включаючи Gameplay OFF і AspectRecalculation, а також відновлення aspect і pending mode. Старий повний rollback setter-based трансформації не приймається, бо незалежний native Writer може її обійти.

5. **Provider/Cinematics/recovery, admission і спостерігачі.** Зберегти окремий provider handoff та підтвердження його зв’язку, cinematic generation, isolation receiver/output, recovery/exclusion і atomic aspect handoff; Candidate не може їх відкликати. Зберегти staged new-scope admission/eviction: невалідний новий setter не створює scope та не підвищує revision; валідний може створити scope атомарно; цілеспрямоване скасування B для наявного scope є зміною стану та змінює revision. Зберегти receipt checks. `lifecycle_authority_dialogue_port.hpp`, `lifecycle_authority_writer_port.hpp`, `runtime.cpp` змінювати лише там, де необхідно від’єднати видалений suspended з trace або передати вже наявний Writer-контекст; не змінювати callback ABI, signatures, native hooks, logging/session чи Diagnostics semantics. Агрегація і readback не надають permission і не визначають життєздатності функції.

6. **Захищені та незалежні результати.** При кінематографічному selection/active, recovery pending і непідтвердженій post-cinematic exclusion звичайний gameplay admission не може перебрати writer; існуюча доведена provider continuation використовує власне правило. Навпаки, на тому самому валідному Gameplay receiver непідтверджений ordinary candidate не може вимкнути gameplay correction. Global/Gameplay/Dialogue enables залишаються окремими: `Gameplay OFF` не вимикає валідний Dialogue mapping і не застосовує Gameplay HorPlus; `Dialogue OFF` не вимикає Gameplay; Cinematics не успадковує policy стороннього Dialogue. Кожен фізичний sample трансформується не більше одного разу на кожному рівні.

### Незалежний аудит змін наявних тестів

Порівняно **точні** базові копії трьох файлів у `build-artifacts/dialogue-contract-audit/mutation-tree/tests/plugin` за SHA-256 з маніфестом до задачі: `lifecycle_authority_callback_model.hpp` (`2e9cf9b9729d3e52…`), `lifecycle_authority_transition_model.hpp` (`25f7da3991bf0daf…`) і `lifecycle_authority_m1_harness.cpp` (`69d13c1f3a463cbc…`). Це не припущення за звітом Executor. До базової `runtime_native_adapter_harness.cpp` (`da0d1be721f6d088…`) та `CMakeLists.txt` (`2563831d38dc964b…`) точних копій серед перевірених артефактів не знайдено; mutation-tree runtime harness збігається з поточним, але не з базовим відбитком. Тому повного переліку змін цих двох файлів встановити неможливо. Подальший пошук не доручається.

- [callback model](../../tests/plugin/lifecycle_authority_callback_model.hpp#L247): початковий ordinary setter expected transformed argument, поточний — native; Writer отримав Dialogue owner і сам перевіряє перетворення. Змінено armer input, порядок entry/exit, додано confirm sample і під час changed endpoint — Writer. У `TerminalSetter` для ordinary старий `Setter(base, base)` замінено на `Writer(endpoint, ...)`. Це **фактично втратило перевірку повторного terminal Setter** на цій гілці. Поточний тест не охоплює послідовність із PID 7328.
- [transition model](../../tests/plugin/lifecycle_authority_transition_model.hpp#L603): замінено transformed setter на native + Dialogue Writer; додано другий exit sample, змінено очікувану фазу ordinary rearm. Після endpoint повторний `dialogue-return-setter` тепер виконується лише для provider, а для ordinary замінений `dialogue-return-writer`. Це друге незалежно встановлене усунення з фікстури фактичної runtime-послідовності. Також [Setter](../../tests/plugin/lifecycle_authority_transition_model.hpp#L438) тепер приймає `ForeignSetterIgnored` поряд із accepted: це послаблення перевірки прийняття, область якого ширша за один конкретний виклик. Не доведено, що кожен такий відхилений setter допустимий у кожному сценарії моделі.
- [M1 harness](../../tests/plugin/lifecycle_authority_m1_harness.cpp#L1359): assertions `prepareArgument` і зміненого setter argument замінено на нативний argument + Active; це відображає нове місце застосування policy, але ті assertions більше самі не перевіряють кінцеву корекцію Writer. Старий сценарій повернення власного setter до небазового endpoint перевіряв `RecoveryCompleted`/`None` і очищення owner одразу на Setter; тепер перевіряє `Exiting`, очікування physical Writer або нової entry. Під час заміни сценарію прибрано початкове порівняння саме цього кінцевого переходу й безпосереднього transformed аргументу наступної політики. Новий сценарій перевіряє частину інших умов, але його синтетичний Writer без engine не доводить кінцевого запису. Також synthetic setter для capacity доповнено source і target, а сценарії S4/S5 ізольовано. Це фактичні зміни фікстур; сам попередній PASS не доводить, що кожна зміна виправдана.
- Поточний [runtime native harness](../../tests/plugin/runtime_native_adapter_harness.cpp#L2974) явно очікує для непідтвердженого B `expected(..., policy, false)` до повторного A; [інша гілка](../../tests/plugin/runtime_native_adapter_harness.cpp#L2907) має аналогічну перевірку після скасування. Це суперечить запропонованому тут контракту без глобального suspension для контекстно допустимого Writer. Наразі це **статичне порівняння контрактів**, а не результат нового запуску. Не називати тест помилковим лише тому, що він може впасти; за потреби Analyst має окремо довести невідповідність конкретної assertions продуктовому контракту та отримати від користувача попереднє погодження конкретної зміни. Доти тест залишається без змін і його невдача лишається відкритим критерієм. Не видаляти й не вимикати цей тест.

Заміна setter-output assertions сама по собі може бути логічною за перенесення policy у Writer, але необхідна окрема еквівалентна перевірка **кінцевого фізичного output**; вона не відновлює автоматично втрачений repeated-setter сценарій. Нові регресії заповнюють прогалину, але не є дозволом редагувати старі тести чи заявляти, що історичний повний diff тестів відновлено.

### Попередня послідовність Executor — замінена порядком останнього розділу

1. Історична інструкція; фактичний порядок і межі змін тестів визначає останній розділ. Зафіксувати ідентичність вхідного кандидата та відбитки **всіх існуючих тестових файлів** до роботи. Не змінювати жоден наявний файл тестів, його assertions, fixtures, inputs, expected, tolerance чи умови виконання. CMake/реєстр дозволено доповнити лише реєстрацією нового окремого тесту без зміни наявних tests/команд/умов. Якщо старий тест конфліктує з рішенням або падає, не обходити його: зафіксувати точний output, передати Analyst; зміна тесту лише після незалежного доказу і явного попереднього погодження користувача.
2. Додати новий окремий файл regression harness, а не модифікувати `runtime_native_adapter_harness.cpp` або включені ним наявні test models. Створити окремий target/CTest із новим унікальним ім’ям, не переназначаючи старі target-и. Використати реальні production ports і фізичний engine adapter; імітувати нативний `MOVSS [RBX+0x30]`, виконувати post-store/post-process observers. Якщо існуючі test helpers прив’язані до старого `main`, викласти мінімальну самостійну fixture у новому файлі; не розбивати чи не правити існуючі тести. Чітко позначити симуляцію, а не називати її реальним запуском гри.
3. На незміненому candidate показати RED послідовності PID 7328: 32:9, RuntimeCombine, A `90.6395798 → 70`, B до `90.6557388`, endpoint Writer, повтор B `input=target=90.6557388`, подальші Writer. Кінцевий незалежно обчислений output приблизно `127.3926958°`; запис/спостереження показують поточні `90.6557388°`. Зняти стан baseline trust, фазу, current receiver, кожен FOV і actual native-buffer output. Не вважати виміряний trust встановленим до виконання цього тесту. OFF/ON Diagnostics.
4. Реалізувати пункти 1–5 архітектурного рішення вище. Не перебудовувати signatures, game hooks, journal, графічну інфраструктуру чи таблицю об’єктів. Конкретні guard-и у загальному допуску вивести з наведених поточних перевірок; не додавати candidate-specific дозвіл. Порівняти `GameplaySample` і `camera::GameplayBaseline::Project`: жоден не може отримати `GameplayEligible` тільки через існування Candidate. `correctionOnlyAdmitted` не робить baseline update; `native.writerContext` лишається `TransitionAmbiguous`, якщо окремий baseline admission не підтверджений, навіть коли фізична корекція допустима.
5. У новому файлі перевірити: повторний endpoint zero/one/many, delayed/no Writer і наступний C; Candidate зі stationary sample та початок справжнього нового entry; Candidate не оновлює baseline, а незалежний Writer все ж коригується; незмінний native Setter, Dialogue policy з незалежним double oracle і відсутність double transform; сторонній B без наступного A, допустимий Writer зберігає policy, не приймаючи B за підтверджений exit; узгоджений B підтверджує exit; фізичний completion та наступний episode. Включити інший receiver/thread/generation, known transformed provenance, Cinematic active/selection, provider continuation, recovery/exclusion, settings epochs, Gameplay/Dialogue OFF і перший/наступні samples у всіх Gameplay modes. Перевіряти конкретні кінцеві FOV, mode, phase, policy, baseline trust та зміну revision. Окремо зазначити неможливість розрізнити сторонній Writer з ідентичними доступними фактами.
6. Виконати адресні regressions, негативні контролі проти відсутньої корекції, полутаного baseline, double transform і сторонньої Cinematic correction, а також штатний набір. Повідомити всі PASS/FAIL/SKIP і тестові відбитки до/після. Якщо поточний existing `unconfirmed B` справді FAIL через новий контракт, зупинити лише залежне приймання і передати результат Analyst та користувачу; не змінювати його й не оголошувати PASS на основі нових тестів. Якщо ж є інша production-регресія, усунути її в узгодженій області або передати обґрунтований блокер.
7. Після виконання передати стабільний кандидат Analyst для незалежного системного рев’ю production-шляхів, фактичних нових тестів та незмінності всіх наявних тестів. Production ASI і гра — лише після окремого дозволу та проходження обов’язкових критеріїв. Початкова причина інших давніх невдалих запусків залишається невстановленою.

### Межі аналізу

Точні базові `lifecycle_authority_core.hpp`, `runtime.cpp`, `lifecycle_authority_writer_port.hpp`, `runtime_native_adapter_harness.cpp` та `CMakeLists.txt` не відновлено. Поточні production-шляхи розглянуто без довільного припущення, що змінилися саме вони; exact baseline Writer, Dialogue FOV та Dialogue port і три test models дозволили перевірити описані вище конкретні зміни. Повного посимвольного diff недоступних базових файлів немає. Висновок про неопрацьовані відмінності не підміняється PASS, а Executor не доручається невизначений пошук бази. Робота цього етапу — аналіз і редагування цього плану; production-код, тести, ASI, гра, Git і стаття не змінювалися, тести не запускалися.


## Analyst: окремий етап відновлення тестової бази

**Статус: підготовка Analyst; конкретні зміни тестів ще не доведені та не погоджені.** Це уточнення замінює порядок у попередньому «Покроковому завданні для Executor». Архітектурне рішення та сценарії залишаються матеріалом для наступного етапу, але передача їх на функціональну реалізацію зараз передчасна. Канонічний порядок визначено в [правилах перевірки](../../../../agent-rules/core/validation-review.md#independence-of-existing-tests).

### Порядок і критерії

1. **Незалежний аналіз Analyst.** Для кожної конкретної assertions, fixture, вхідних даних, очікувань або умов виконання встановити відповідний продуктовий чи архітектурний контракт, фактичну перевірку, докази її некоректності та вплив запропонованої правки на регресійні гарантії. Використати вже встановлені точні базові копії та наявні runtime-докази; відсутність повної базової копії окремо позначити. Факт попередньої зміни тесту або конфлікту з кандидатом сам по собі не доводить помилковості тесту. Зокрема, окремо оцінити повторний terminal Setter і очікування щодо непідтвердженого B, не вважаючи нову модель автоматичним доказом некоректності старої.
2. **Конкретний план тестів.** У цьому файлі, без окремого плану, Analyst описує для кожного обґрунтованого тесту точний файл і сценарій, було/має бути, причину, збережені та додані гарантії, незалежні очікування, необхідні нові файли і перевірки. Визначити потрібні регресії для продуктивного сценарію PID 7328 та суміжних гарантій із попереднього розділу. Не пропонувати вимикання чи послаблення перевірки заради PASS. Якщо доказів недостатньо, зафіксувати це як відкритий випадок.
3. **Погодження користувача.** Подати конкретні зміни з доказами на погодження. Дозвіл на формування цього порядку або раніше підготовлене архітектурне рішення не є дозволом змінювати тести. До погодження існуючі файли тестів та умови їх запуску не змінюються.
4. **Окремий тестовий етап Executor.** Лише після погодження Executor вносить виключно погоджені зміни конкретних тестів; production-код на цьому етапі залишається незмінним. Додає необхідні нові регресії в окремих файлах згідно з погодженим планом; реєстрація не змінює і не вимикає наявні перевірки. Якщо для іншого тесту виникла потреба в зміні, спочатку окреме обґрунтування Analyst і погодження користувача.
5. **Перевірка та фіксація бази.** Перевірити і зафіксувати повний склад та відбитки тестової бази, реєстрації/умов виконання і незміненого стану production; навести фактичні результати, артефакти й пропуски. Показати, які перевірки відтворюють наявні дефекти production, зокрема PID 7328, та які саме FAIL є очікуваним результатом. Не перетворювати очікуваний RED на PASS і не змішувати його з помилкою фікстури чи пропущеною перевіркою. За потреби незалежне рев’ю оцінює саме тестовий кандидат і збереження гарантій. База вважається зафіксованою після завершення погоджених змін і потрібної перевірки, а не обов’язково після всіх зелених тестів.
6. **Лише потім — функціональний етап.** Після завершення попереднього етапу та в межах окремого дозволу реалізувати підготовлене архітектурне рішення проти зафіксованої незмінної тестової бази. Звірити її відбитки та умови запуску перед і після. Результати RED/GREEN та інші обов’язкові перевірки оцінювати на ідентифікованому production-кандидаті. Якщо згодом виявлено інший дефект самого тесту, повторити кроки 1–5 для відповідного тесту до продовження залежної реалізації; не змінювати тест інцидентно в процесі виправлення функціоналу.

Поточний запис встановлює послідовність і не стверджує, що аналіз кожного тесту вже завершено. Наявні production-код і тести, ASI, гра, Git, коміти та стаття не змінювалися; перевірки не запускалися.


## Analyst: оцінка змінених тестів і пропозиція відновлення бази

**Статус: пропозиція на погодження користувачу.** Це окремий тестовий етап перед будь-якою функціональною реалізацією. Нижче наведено саме пропоновані зміни, а не дозвіл їх виконувати. Production-код протягом етапу не змінюється.

### Докази та межі порівняння

Без Git порівняно поточні файли з копіями, що побайтно збігаються з [маніфестом до задачі](../../build-artifacts/camera-log-interleaved/dialogue-final-inputs-after.sha256): [callback model](../../build-artifacts/dialogue-contract-audit/mutation-tree/tests/plugin/lifecycle_authority_callback_model.hpp), [transition model](../../build-artifacts/dialogue-contract-audit/mutation-tree/tests/plugin/lifecycle_authority_transition_model.hpp), [M1 harness](../../build-artifacts/dialogue-contract-audit/mutation-tree/tests/plugin/lifecycle_authority_m1_harness.cpp). Точних початкових `runtime_native_adapter_harness.cpp` і `CMakeLists.txt` не знайдено; поточний вміст можна оцінити, але не можна заявляти, що ідентифіковано кожну зміну від бази. Новий пошук не потрібен.

Runtime PID 7328 показав реальне повторення B після endpoint Writer, а потім 97 спостережених native pass-through замість Gameplay HorPlus. PID 22248 показав довге утримання старого episode і suspension після інших Setter; він **не визначає**, якому Setter належить кожен Writer. Ці спостереження не доводять, що початковий setter-based спосіб корекції був правильним на всіх Writer, або що конкретний неоднозначний Writer належить A чи B.

Для ідентифікації матеріалу до погодження поточні SHA-256: callback `5e7c9c181cdb67aed21aa56c2ca16680728de9f41d1bfcef3bff070feff359af`, transition `5ea02778a9bcf22f2cc558ae04639462764e6d6c4806a77cee4f04490ce3b3f5`, M1 `b045730d7c32cda49a0d333ac131943930654522d538e849583a42b328aab00c`, runtime native harness `ae9a124f061729fa4e54379a44ed454a886df16c991110e23c59c3925dd343f2`, test registry `41dafe13ea0710d2a92d0aef64ae8912d611923ebb228eec48f61c1990892c42`, CMake `b89eaedcdb93525573b27a49667f62bcec47fed4104fd3849e29ed977c9af6d3`. Перед передачею на реалізацію перевірити актуальність усіх цих відбитків.

### Висновки щодо перевірених змін

| Зміна | Оцінка за продуктовою поведінкою, початковою перевіркою та доказами | Рішення |
| --- | --- | --- |
| Ordinary Setter: початковий тест вимагав зміненого argument; нові моделі вимагають native argument і корекцію на Writer. | Правильний кінцевий FOV — продуктова вимога; місце підстановки аргументу є механізмом, а не самостійною користувацькою гарантією. Незалежний Writer може не використати підготовлений Setter. Перенесення числової перевірки на фізичний Writer має підставу; воно не виправдовує втрату інших сценаріїв. | Зберегти native Setter і перевірки фактичного Writer, не відновлювати механічно всі початкові `prepareArgument`. Зберегти provider-варіант та захист від подвійної корекції. |
| Ordinary terminal Setter у callback model і transition model замінено на Writer. | Початкові моделі містили terminal Setter; поточні ordinary-гілки його не виконують. PID 7328 підтверджує повторний Setter **після** endpoint Writer і фактичний pass-through. Сам старий тест не доводив перевірки повної цієї послідовності та 97 відліків. | Відновити втрачену функціональну гарантію окремою цільовою регресією T2 з реальним порядком Setter/Writer та кінцевим output; не копіювати навмання старі фази/owner assertions. |
| Загальний `Sequence::Setter` тепер приймає будь-який `ForeignSetterIgnored` як альтернативу accepted. | Початково кожен виклик вимагав accepted; тепер відхилення дозволене всім викликам helper, хоча воно потрібне для конкретного непідтвердженого exit. Це послаблює oracle: невірно відхилений entry/terminal може не провалити перевірку саме факту відхилення. Runtime не встановлює правильність кожного окремого callback, але контракт вимагає відрізняти прийняті та відхилені події. | T1: повернути строгість за замовчуванням і явно дозволити очікуване відхилення тільки в названих сценаріях, з перевіркою точної action/accepted і стану. |
| M1 змінив immediate `None` на `Exiting` до фізичного Writer або нової entry; змінив вимогу трансформованого Setter і зберіг policy snapshot. | Продукт вимагає неперервного кінцевого FOV і наступного діалогу; внутрішня фаза в момент до Writer не є достатнім продуктовым oracle. Стару вимогу `None` лише через Setter не можна механічно оголосити правильною, зокрема для затриманого Writer. Поточна перевірка без фізичного engine не доводить кінцевий output. | Зберегти поточні перевірки внутрішнього стану як обмежені unit-перевірки; додати незалежні фізичні output/наступну entry у T2. Не відновлювати старий `None` як обов’язковий стан. |
| Scope capacity: синтетичному setter додано source і читабельну target; S4/S5 ізольовано. | Фікстура імітує валідного кандидата з необхідними полями, а дві окремі перевірки не повинні залежати від залишкового стану одна одної. Це обґрунтовано для тестованих сценаріїв; не доводить, що всі інші значення/переходи scope покриті. | Зберегти наявні assertions capacity/eviction і S4/S5, не повертати невалідні поля як нібито валідний candidate. |
| Runtime harness: `unconfirmed B passes Gameplay`, output без Dialogue policy. | Це конкретизує проміжний D1-контракт. Початкової точної версії немає; PID 22248 доводить втрату живучості episode, але не походження кожного наступного Writer. Запропонована в попередній редакції unconditional continuation має й протилежний ризик — обробити сторонній відлік policy A. Вважати будь-яке з числових очікувань доведено неправильним лише за поточним кодом/планом не можна. | **Не змінювати ці assertions у пропонованому пакеті.** Окремо узгодити продуктовий контракт неоднозначного Writer та ризик перед тим, як пропонувати їх зміну; наявність очікуваного конфлікту — відкритий критерій, а не автоматичне схвалення переписування. |

Встановлене закріплення помилкової поведінки — не те, що зелений тест довів правильність pass-through, а те, що загальний helper допускає чужий клас результату для довільного Setter і може пропустити некоректне відхилення. Втрата terminal-сценарію є втратою покриття, а не доказом навмисної підміни. Повний diff runtime harness недоступний.

### Пакет для погодження

**T1 — конкретне виправлення oracle.** У [lifecycle_authority_transition_model.hpp:428](../../tests/plugin/lifecycle_authority_transition_model.hpp#L428) змінити `Sequence::Setter` так, щоб за замовчуванням вимагав `result.decision.accepted`. Додати явний параметр очікуваного результату з окремим значенням «непідтверджений exit»: тільки для явно позначеного **першого ordinary exit callback**, зокрема відповідного виклику `Sequence::ExitDialogue` та початкового ordinary `CallbackFixture::ExitSetter` у [callback model](../../tests/plugin/lifecycle_authority_callback_model.hpp#L247), вимагати `accepted == false` і конкретну `ForeignSetterIgnored`, а також незмінний native argument. Для provider та інших викликів зберегти вимогу accepted; зберегти всі числові допуски та інші assertions. До/після названої відхиленої події перевірити, що receiver, phase Active та captured policy episode не змінені; чинні змістовні перевірки не видаляти. Подія, яка має саме скасувати непідтверджений кандидат, перевіряється окремо за своїм фактичним контрактом commit/revision, а не включається в цей дозвіл.

Обґрунтування: базовий helper перевіряв accepted для всіх, поточний дозволяє rejected усім. Наведений вузький контракт перевіряє обидва змістовні випадки без автоматичного узаконення довільних відхилень. Точний runtime окремої названої action не доведений; це тестова модель, тому її статус позначити як модельний. Після правки зафіксувати фактичний PASS/FAIL; непередбачені відхилення не маскувати розширенням allow.

**T2 — окремий тест відновлення Gameplay після Dialogue.** Додати `tests/plugin/dialogue_gameplay_independence_harness.cpp`, не видаляючи існуючі тести. Через production `DialogueBoundary` і `WriterBoundary`, з реальним physical adapter та окремим буфером виходу відтворити 32:9 RuntimeCombine: початковий Gameplay Writer; A `90.6395798 → 70°`; B з підтвердженою exit-траєкторією до `90.6557388°`; endpoint Writer; повторний `B(input=target=90.6557388°)`; щонайменше три подальші Writer на тому самому receiver і з валідними flags/aspect/output. Імітувати native store у вихідне поле `RBX+0x30`, перевірити значення після store та доступних observers. Очікування кожного відповідного Gameplay Writer незалежно обчислювати як `2 atan(tan(FOV/2) × 2)`, приблизно `127.3926958°` на terminal FOV; порівнювати з `double` oracle і визначеним числовим допуском `0.01°`. Перевіряти output, не вимагати, щоби непідтверджений Candidate обов’язково став None або щоб `Retained` штучно став `Current`. Окремо відтворити нуль/один/кілька повторів, наступну валідну entry C, інший receiver, захищені Cinematic/recovery і Diagnostics OFF/ON. Для інших Gameplay modes та вимкнених модулів перевіряти відповідні фактичні продуктові правила, а не застосовувати RuntimeCombine oracle повсюди.

Відновлюється продуктова гарантія з початкових моделей — вихід із Dialogue не позбавляє наступний Gameplay корекції — але уточненим реальним порядком і перевіркою кінцевого output. Імітований store/обмежений adapter не є доказом фактичного рендерингу гри. Очікуваний RED на поточному candidate — обґрунтований прогноз за кодом і журналом, не вже виконаний тест: можливий збій setup або інший результат необхідно дослідити та повідомити, а не називати заздалегідь підтвердженим RED.

**T3 — окрема реєстрація T2.** Додати новий запис `dialogue_gameplay_independence_harness` до [tests/test_harnesses.json](../../tests/test_harnesses.json), не змінюючи чинні записи й execution conditions. У [CMakeLists.txt](../../CMakeLists.txt#L310) підключити target до тих самих runtime adapter dependencies, `/bigobj`, ресурсів та runner containment, які потрібні фактичному adapter harness; додати окремі CTest OFF/ON через наявний `tests/runner/ctest_harness_runner.ps1`. Не змінювати або вимикати існуючі target-и, CTest чи штатний реєстр. Новий harness використовує production adapter, а не математичну копію production-логіки; для приватних callback entry points допускається test-only повторне використання чинного runtime adapter harness у новій translation unit без редагування його файла. Конкретний набір linker/source dependencies береться з наявного запису runtime harness; не включати `runtime.cpp` двічі. CMake і реєстр входять до цього запропонованого тестового пакета, не до production-логіки.

### Виконання після окремого погодження

1. Перевірити відбитки та записати явно, що саме з T1–T3 погодив користувач. Змінювати тільки погоджені файли/реєстрацію; production незмінний і окремо зафіксований за вмістом. Якщо користувач погодить частину, решту не робити за умовчанням.
2. Executor виконує окремий тестовий етап, не редагуючи production, статтю чи Git. Existing assertions, не названі в T1, зберігаються. Не вносити зміни до `runtime_native_adapter_harness.cpp` або M1 у цьому пакеті.
3. Застосувати чинний containment contract перед запуском, перевірити compilation, виконати цільові T1/T2 і потрібні штатні перевірки, зафіксувати output, пропуски, cleanup, ідентичності production і всієї тестової бази. Відокремити очікуваний функціональний RED T2 від дефекту test setup. Записати фактичний результат; за відсутності змоги запустити перевірки не фіксувати базу як перевірену.
4. Винести тестову базу на незалежне рев’ю; після прийняття зафіксувати її зміст/умови виконання як незмінні для наступного етапу. Лише тоді, з окремим дозволом, реалізувати production. Конфлікт щодо неоднозначного Writer потребує окремого визначення продуктового компромісу; жодна частина T1–T3 не погоджує автоматичну зміну D1 assertions.

Поточний аналіз і пропозиція не є твердженням, що всі відсутні початкові перевірки відновлено або що всі тести правильні. Жоден тест не виконувався і жоден test/production файл, ASI, гра, Git або стаття не змінювалися.


## Executor: окремий тестовий етап T1–T3

**На незалежне рев’ю.** Користувач погодив лише T1–T3. Production-код не змінено, подальший ремонт не розпочато.

- T1: строгий accepted за замовчуванням; явний виняток першого ordinary exit із перевіркою action, аргументу та збереження Active/policy. Змінено лише два погоджені model headers.
- T2: додано dialogue_gameplay_independence_harness.cpp із незалежним кінцевим oracle та симульованим native store. T3: додано target, реєстрацію OFF/ON і canonical entries; попередні записи й умови запуску збережено.
- [Цільові результати](../../build-artifacts/dialogue-contract-audit/test-baseline-targets.log): T2 OFF/ON завершилися з 20 невдалими сценаріями кожен. Серед результатів є очікуваний post-terminal pass-through 90.6557° замість 127.393°. Є також відмови next dialogue output, які потребують оцінки Analyst; вони не оголошені підтвердженими production-дефектами. Очікування неоднозначного стороннього Writer не змінювалися.
- [T1](../../build-artifacts/dialogue-contract-audit/test-baseline-t1.log): transition model PASS, generated events FAIL на changed-exit-start, rule=setter accepted. Очікування не послаблено. Потрібне незалежне рішення щодо цього контрприкладу.
- [До](../../build-artifacts/dialogue-contract-audit/test-baseline-before.json) та [після](../../build-artifacts/dialogue-contract-audit/test-baseline-after.json): усі src незмінні. З наявних тестових файлів змінено лише два T1 headers і реєстр; решта без змін. CMake змінено для T3. Компіляція нових і зачеплених harness успішна після виправлення помилок компіляції.
- Повний canonical не виконано в цьому етапі. Збірку ASI, гру, Git, коміти та статтю не чіпали. Тестова база ще не прийнята як PASS.

## Analyst: погоджений контракт Writer і тестовий пакет T4–T5

### Дозвіл і стан

Користувач у поточному повідомленні погодив функціональний контракт неоднозначного Writer, свідомо прийняв залишковий ризик контекстно нерозрізненних сторонніх Writer, погодив T4–T5 та запропоновані зміни діагностичних assertions. Окремо уточнив незалежність Gameplay HorPlus від відмови Dialogue-мапування поза інтервалом. Це погодження стосується наведених нижче змін і не означає завершення тестового етапу чи дозволу Analyst самостійно реалізовувати код. Попередні вимоги плану, що безумовно наказують після першого B пропускати всі Writer без Dialogue policy до повторного A, замінені цим контрактом.

T1–T3 передано Executor на рев’ю; фактичні результати та відкриті питання попереднього розділу збережені. T4–T5 не змінюють погодженого обсягу T1–T3. Перед записом у спільний scope звірити актуальну контрольну точку й власника запису; незалежне рев’ю T1–T3 та подальша робота Executor не є паралельним редагуванням тих самих файлів. Після реалізації T4–T5 оцінюється й фіксується **єдина база T1–T5**, а не окремий успіх нового пакета.

### Погоджений функціональний контракт

1. Під час підтвердженого ordinary Dialogue, за допустимих receiver, scope, thread, generation, output, source relation, settings та provenance, Writer отримує захоплену policy episode і відповідну Gameplay-корекцію за налаштуваннями. Це контекстна класифікація, а не доказ конкретного native Setter, від якого походить кожен sample. Один неоднозначний B сам по собі не відкликає епізод і не призупиняє наступні допустимі Writer до повторного A; selected policy для наступного episode не підміняє captured policy поточного.
2. Нативний аргумент непідтвердженого стороннього Setter залишається незмінним; сама адреса, один callback або числовий збіг не доводять передачу володіння, завершення чи підтверджений exit. За чинним контекстним правилом B класифікується за послідовними допустимими спостереженнями; суперечливі або невалідні дані не руйнують незалежні стани. Нерозрізненний сторонній Writer може тимчасово отримати policy активного episode; це явно прийнятий користувачем ризик.
3. Dialogue mapping застосовується один раз лише до допустимого нативного sample у своєму інтервалі. **Відмова від Dialogue mapping через значення поза його інтервалом не є відмовою від Gameplay HorPlus.** Якщо відповідний Writer незалежно допустимий за Gameplay context, settings, provenance та фізичними перевірками, передати його незмінений Dialogue-вхід у звичайний Gameplay pipeline і виконати дозволену Gameplay-корекцію один раз. Не оновлювати baseline лише на підставі невідомого походження, не обробляти повторно вже скориговані значення та не обходити кінематографічні/provider/recovery guards.
4. Cinematic selection/active, provider continuation, recovery/exclusion, інші camera scopes і неприпустимі receiver/thread/generation зберігають власні межі. `Gameplay OFF` не вимикає підтверджену Dialogue-корекцію, але не застосовує Gameplay HorPlus; `Dialogue OFF` не вимикає незалежний Gameplay. Діагностика не є власником політики або умовою функціонування.

### T4 — конкретні погоджені зміни наявних тестів

Змінювати лише безпосередньо відповідні фрагменти [runtime_native_adapter_harness.cpp](../../tests/plugin/runtime_native_adapter_harness.cpp#L2828), після звірки з актуальним кандидатом T1–T3:

- У `CheckDialogueEpisode`, зокрема гілках `cancellationCase <= 3` та `single B`, замінити очікування **лише Gameplay** для контекстно допустимого Writer у підтвердженому episode на незалежний очікуваний кінцевий FOV із **captured Dialogue policy**, потім дозволений Gameplay transform. Зберегти перевірки нативного аргументу Setter, Active episode, відсутності підтвердження B одним sample, локального скасування кандидата з коректною revision, повторного підтвердження пари B та наступного exit. Не змінювати тестову семантику недопустимого receiver/thread/generation чи provider ownership.
- У `CheckDialogueOwnershipAndGameplayToggle`, сценарій `dialogue-ownership`, після A → B для Writer `95°` і delayed Writer `94°` на тому самому допустимому контексті використовувати captured Reduced, а не `expected(..., false, ...)`; selected Adaptive лишається вибором наступного episode. На 32:9 із synthetic baseline `110°` незалежний еталон відповідно приблизно `138.516102°` і `138.341059°`, не Gameplay-only `130.768757°` / `130.004717°`. Зберегти інший output buffer, native store `[RBX+0x30]`, post-store/post-process, перевірку captured/selected policy, нативного аргументу B та наступного A; не інтерпретувати output buffer як доказ походження Writer. Точний допуск і розрахунок — чинний незалежний double oracle, без production helper.
- Для `107.042°` та інших зразків перевіряти **фактичні межі інтервалу кожної фікстури**. У synthetic baseline `110°` це значення всередині інтервалу entry `70°…110°`; для recorded baseline `90.6382828°` воно поза ним. Поза допустимим інтервалом oracle має очікувати відсутність Dialogue mapping, але застосовувати окремо допустимий Gameplay HorPlus; не очікувати безумовно нативний кінцевий FOV. Не використовувати загальну функцію, що безумовно clamp-ить позаінтервальний sample, як доказ правильності output. Допуск інтервалу брати з встановленого продуктового/функціонального контракту і явно відобразити в незалежному oracle, не викликати production mapping.
- Діагностичні assertions у тому ж `dialogue-ownership`: замінити вимоги `suspendedAfter` та причини `writer-suspended` на перевірку фактичного контекстного допуску, незмінного captured Reduced/selected Adaptive, ідентифікатора Writer та кореляції post-store. OFF має не вимагати trace, ON — перевіряти його наявність і поля; обидва режими перевіряють однаковий кінцевий FOV. Якщо поточні назви trace полів/причин зміняться лише під час майбутнього production repair, у тестовому етапі використовувати наявний спостережуваний інтерфейс без production-змін; очікуваний RED чітко відокремити від помилки компіляції. Не знімати функціональні перевірки, лише замінити assertions, що вимагають відхиленого suspension-контракту.

### T5 — погоджені доповнення регресій

Додати окремі сценарії у **новий** тестовий файл/окремий test-only harness або погоджений новий файл T2 без зміни вже погодженої семантики T1–T3; не приховувати заміну їхніх assertions. Перевірити production ports і фізичний Writer із симульованим native store, незалежний double oracle, output і актуальний стан:

1. A → один неоднозначний B → щонайменше три допустимі Writer без наступного A: Active та captured policy збережені, кожен Writer має контекстно застосовану policy, B не стає підтвердженим exit. Далі дві узгоджені B-події та завершення або наступний підтверджений episode. Окремо варіанти без наступного Writer і delayed Writer; не припускати, що один зразок доводить походження.
2. Вхід усередині та з обох боків поза допустимим інтервалом Dialogue, з увімкненим RuntimeCombine/HorPlus: усередині застосувати належну policy й Gameplay, поза інтервалом — **лише дозволену Gameplay HorPlus** до незміненого Dialogue-входу. Перевірити `Gameplay OFF`, `Dialogue OFF`, валідні режими AspectRecalculation, незастосовність Gameplay при invalid aspect/flags та явно prepared/already-corrected FOV без повторної трансформації. Для Native/режимів, де mapping не змінює значення, не вважати числову рівність доказом відсутності двох викликів; перевірити маршрут або чутливий контроль.
3. Ізоляція іншого receiver, thread, generation, підтверджених Cinematics, provider continuation та recovery/exclusion; збереження стану/permissions і відсутність сторонньої Dialogue-корекції. Повернення в допустимий Gameplay не має залежати від повторного A. Однакові FOV і різні output buffers не є доказом provenance. Ті самі сценарії виконувати Diagnostics OFF/ON, перевіряти native store й доступні observers.
4. Окремо зберегти регресії T2 після endpoint і багатьох повторів Setter, а також сценарій наступної entry C; перевіряти фактичний FOV і policy, а не вимагати штучного `Current` baseline чи конкретного внутрішнього enum там, де продукт цього не потребує. Нові сценарії не заміняють старі provider, scope, receipt, cancellation і lifecycle перевірки.

### Порядок перевірки та межі

1. Executor реалізує погоджені T4–T5 як тестовий етап без зміни production; ідентифікує вхідний T1–T3 candidate та свої зміни. Заявлені нові oracle і сценарії не повинні змінювати існуючі registry/умови інших тестів; потрібні додаткові файли/реєстрацію назвати й зафіксувати. Якщо для непередбаченого тесту потрібна інша зміна, дотриматися окремої процедури Analyst/погодження, а не виправляти його інцидентно.
2. Перевірити цілісну базу T1–T5: compilation, адресні OFF/ON, штатний canonical у дозволеному профілі, фактичні RED/FAIL/PASS/SKIP, containment/cleanup. Очікувані RED — лише конкретно виявлені розбіжності поточного production з погодженим контрактом; не оголошувати всі 20 T2-відмов автоматично очікуваними. T1 `changed-exit-start` і T2 next-dialogue failures потребують незалежної класифікації; не послаблювати expectations чи приховувати їх для PASS.
3. Analyst проводить незалежне рев’ю тестового кандидата й причин усіх відмов, включно з T1–T3 та T4–T5, порівнює реальні source/орacles/registry і гарантії. Після цього зафіксувати повний вміст, execution conditions, hashes тестової бази та незміненого production і явно позначити обґрунтовані поточні production RED. До такої перевірки й фіксації функціональний repair не починається. Подальша production-реалізація не змінює зафіксовані тести; новий дефект тесту проходить окрему процедуру.
4. Runtime PID 22248 підтверджує втрату живучості, PID 7328 — втрату Gameplay після повторного Setter; жоден не доводить походження кожного неоднозначного Writer. Офлайн harness моделює native store та не є ігровим прийманням. Ігрове приймання та production build залишаються окремими наступними етапами.

## Executor — цілісний кандидат T1–T5 на незалежне рев’ю

**Стан: на рев’ю.** Користувач погодив T4–T5 і зміни діагностичних assertions. Production, попередні T1–T3 та інші наявні перевірки поза погодженими фрагментами не змінено. ASI, гру, Git, коміти та статтю не чіпали.

### Зміни та ідентичність

- T4: у runtime adapter змінено погоджені очікування captured policy для неоднозначного Writer; незалежний double oracle враховує межі ±0,25° і зберігає окремий Gameplay transform. Діагностичні assertions перевіряють selected/captured policy, контекст, Writer ID та зв’язок post-store з тим самим Writer.
- T5: до нового T2 harness додано окрему матрицю A → B, затриманих Writer, значень усередині й поза інтервалом, invalid aspect/flags, іншого receiver/thread, наступної entry, Cinematic/recovery та явно prepared/fully corrected provenance. Фізичний шлях використовує production порти та симульований native store. Для provider і stale generation залишаються окремі наявні перевірки, повний комбінований сценарій не доведено.
- Порівняно з [T1–T3 baseline](../../build-artifacts/dialogue-contract-audit/test-baseline-after.json) змінились лише tests/plugin/runtime_native_adapter_harness.cpp та tests/plugin/dialogue_gameplay_independence_harness.cpp. Усі src, CMake та інші файли з baseline незмінні. [Повний список відбитків](../../build-artifacts/dialogue-contract-audit/test-t4-t5-candidate-sha256.json), SHA-256 файла f800fba8e8d755e59d637dedc3cac45bdd805f7146989fa24775006a0614b754.

### Фактичні результати

- [Компіляція і цільові запуски](../../build-artifacts/dialogue-contract-audit/run-all-final.log) завершилися з підтвердженим cleanup. [Результати T4](../../build-artifacts/dialogue-contract-audit/targeted-t4-results.json) — OFF 8 PASS / 7 FAIL, ON 8 PASS / 7 FAIL. RED для cancel-c1/c2 та single-B/ownership відповідають відсутності captured policy на Writer. Наприклад, 95° дає 130,769° замість 138,516°.
- [Цільові результати](../../build-artifacts/dialogue-contract-audit/final-targeted-results.json): T1 model і transition matrix PASS; generated events FAIL на changed-exit-start, event 33, rule=setter accepted. [Контрприклад](../../build-artifacts/dialogue-contract-audit/final-camera_writer_transaction_harness-authority-generated-events.log) містить префікс. Потрібна оцінка Analyst, чи це помилка моделі або production.
- T2/T5 OFF і ON мають однакові підсумки. [OFF](../../build-artifacts/dialogue-contract-audit/final-dialogue_gameplay_independence_harness-off.log), [ON](../../build-artifacts/dialogue-contract-audit/final-dialogue_gameplay_independence_harness-on.log). T2 — 52 PASS / 20 FAIL на режим, зокрема 8 post-terminal gameplay та 12 next dialogue output. Перші відтворюють втрату Gameplay після повторного Setter; наступна entry потребує незалежної класифікації. T5 — 294 PASS / 18 FAIL на режим, усі 18 у сценарії неоднозначного B з policy, що змінює FOV. Це очікуваний RED чинного production за погодженим контекстним контрактом.
- [Штатний test.cmd -NonGraphics](../../build-artifacts/dialogue-contract-audit/canonical-t4-t5.log) зупинився на registry audit. T3 додав target, але audit очікує 60 targets, старий список NDEBUG та старий набір ресурсів. Два нові T2 entries опинилися в n06_m01_contract.runs замість runner, тому штатний runner їх не запускає. Це дефект реєстрації T3. Поза погодженими T4–T5 audit і registry не редагувалися.
- [Окремий неграфічний runner після збірки test_harnesses](../../build-artifacts/dialogue-contract-audit/supplemental-final.log) — 63/64 PASS, 1 FAIL (camera_writer_transaction_harness, changed-exit-start), 1 SKIP підсценарію hardlink_ownership через error 5. WARP пропущено. T2 OFF/ON виконано окремо, оскільки runner їх не включив. Цей прогін не замінює успішний canonical.

### Наступна дія

Analyst має незалежно перевірити T1–T5, класифікувати changed-exit-start та next-dialogue і вирішити дефект реєстрації T3. До прийняття та фіксації тестової бази production repair не починати. Додаткові assertions для отримання GREEN не змінювалися.

## Analyst: незалежне рев’ю тестового кандидата T1–T5

**Рішення: FAIL — реєстрацію і тестову модель потрібно виправити до прийняття бази.** Це не вимога зробити production-перевірки зеленими: обґрунтовані RED проти незміненого production мають залишитися. Нижче наведено пакети T6–T7 на погодження користувача; цей запис їх не реалізує і не дозволяє функціональний repair.

### Ідентичність та межі рев’ю

Прочитано фактичні fixture, assertions, production reducer/Writer, реєстр і runner audit, а також журнали Executor. [Маніфест кандидата](../../build-artifacts/dialogue-contract-audit/test-t4-t5-candidate-sha256.json), SHA-256 `F800FBA8E8D755E59D637DEDC3CAC45BDD805F7146989FA24775006A0614B754`: усі **277/277** перелічених файлів збігаються з поточним вмістом, відсутніх немає. Порівняно з `test-baseline-before.json` та `test-baseline-after.json`: усі **177** перелічених `src/` незмінні; T1–T3 змінили два погоджені model headers, CMake і registry та додали harness; після T1–T3 змінилися лише новий harness і `runtime_native_adapter_harness.cpp` у погодженій T4–T5 області. Це перевірка вмісту згаданих маніфестів, а не доказ побітової незмінності неохоплених ними зовнішніх залежностей чи всього середовища. Окремо повний точний diff двох старих файлів від стану до всієї задачі, як зафіксовано раніше, недоступний.

T1 явно відрізняє перший непідтверджений exit від accepted; T2/T5 використовують production ports, memory fixture і симульований native store. `ExpectedDialogueWriter` обчислює optical reference через `double` і не викликає production FOV helpers; поза entry-інтервалом ±0,25° oracle залишає нативний Dialogue-вхід і окремо застосовує заданий aspect Gameplay. Runtime на 32:9 перевіряється чисельно, але симуляція не є виконанням гри. Звичайні Writer-тести викликають post-store/post-process observers; T5 synthetic `WriterEvent` для PreparedDialogue/ModCorrectedOutput безпосередньо перевіряє порт і змодельований store, не повний runtime post-store ланцюг. Це межа доказу, не твердження про перевірку повного native provenance в грі.

### Класифікація відмов: OFF і ON — одна причина

1. **T1 `changed-exit-start`, event 33 — дефект test oracle, не доведений production-дефект.** [Префікс](../../build-artifacts/dialogue-contract-audit/final-camera_writer_transaction_harness-authority-generated-events.log) уже має класифіковану exit-траєкторію, після чого [модель](../../tests/plugin/lifecycle_authority_callback_model.hpp#L287) змінює її target. Для наведеного baseline `130.311°` перші exit samples приблизно `79.64976 → 81.67621°`; новий target приблизно `105.99360°`, перший новий sample `87.75556°`. За погодженим правилом це перша подія **нового непідтвердженого кандидата**, а не accepted/classified exit. [Production](../../src/plugin/lifecycle_authority_core.hpp#L1548) за тим самим source й іншою target створює нову пару, повертає `accepted=false`, `ForeignSetterIgnored`, не змінює native argument і зберігає captured policy; епізод до того вже у фазі Exiting. [Helper T1](../../tests/plugin/lifecycle_authority_transition_model.hpp#L428) вимагає accepted, а наявний `UnconfirmedExit` жорстко вимагає попередню фазу Active. Перше непідтверджене спостереження після **зміни target під час Exiting** не еквівалентне початку exit з Active. Потрібна вузька окрема expectation T7; не дозволяти всі `ForeignSetterIgnored` глобально і не вважати цей один синтетичний trace доказом усіх можливих змін target у грі.

2. **T2: 8 post-terminal Gameplay FAIL на режим Diagnostics — підтверджена функціональна регресія production у відтвореному сценарії.** При `repeats=1`, HorPlus/RuntimeCombine і Gameplay ON перший перевірений Writer записує `90.6557°` замість `127.393°`. Це узгоджується з PID 7328 і залежністю Candidate → відсутність допуску Gameplay. `Check` завершує конкретну комбінацію на першому FAIL, отже журнал не доводить, що всі три заплановані наступні Writer були перевірені після першої відмови. Умовна fixture та реальний лог — різні рівні доказу. У записі Executor `52 PASS / 20 FAIL` означає комбінації T2, а не індивідуальні assertions.

3. **T2: 12 next-Dialogue FAIL на режим Diagnostics — окремий конкретний production-шлях у модельованій послідовності, причина числово підтверджена, а не помилка незалежного oracle.** Залишений Candidate від B: перший валідний C із source/target, відмінними від B, викликає `CandidateTracker::Observe → Cancel` ([dialogue_state.cpp](../../src/dialogue/dialogue_state.cpp#L122)); [reducer](../../src/plugin/dialogue_boundary_transaction.hpp#L449) скидає його і не захоплює цей самий C sample. Наступний C починає кандидат на `90.6395798 − 2 = 88.6395798°`. Незалежний перерахунок дає Adaptive `68.726786°`, Reduced `78.507801°`, Disabled `88.639580°` проти значень для належного старту `70.602159°`, `80.474290°`, `90.639580°`: вони збігаються з [журналом OFF](../../build-artifacts/dialogue-contract-audit/final-dialogue_gameplay_independence_harness-off.log) з точністю друку. Це переконливий причинний висновок із коду та результатів, хоча сама fixture не виводить candidate baseline окремим логом; реальне виникнення саме цієї послідовності в грі ще не доведено. Native policy не є чутливою до цієї помилки. Наявний архітектурний пункт про recapture першого валідного C після `SourceChanged`/`TargetChanged` уже спрямований на цей дефект; зберегти той самий вхідний sample, receiver/generation і policy, але не активувати episode за одним callback і не забруднювати Gameplay baseline. Не вважати проблемою наявність окремого foreign receiver у fixture без доказу, що він спричинив наведені значення.

4. **T4: 7 FAIL із 15 на кожний режим Diagnostics — відповідність очікуваному RED погодженого контракту для execution paths, що фактично дійшли до numeric assertion.** `cancel-c1/c2` (три підсценарії), три `episode-*` і `dialogue-ownership` очікують captured policy для контекстно допустимого Writer, а поточний gate дає Gameplay-only/без mapping. Наприклад `95°` → `130.769°` проти `138.516°`. Це збігається з [результатами](../../build-artifacts/dialogue-contract-audit/targeted-t4-results.json) та кодом `ordinaryWriterSuspended`; не доводить індивідуального native походження Writer. Test fail-fast означає, що assertions, розташовані після першої відмови конкретного запуску, ще не доведені цим результатом.

5. **T5: 18 FAIL на режим Diagnostics — та сама втрата captured policy після B**, три Gameplay modes × три не-Native policy × Gameplay OFF/ON. Лог завершує кожний failing scenario на першому `Check`; тому PASS або FAIL **не** доводить поведінки кожного пізнішого Writer цієї самої failing-комбінації до виправлення. Інші T5 гілки фактично виконано в межах наведених результатів; не називати їх сукупним ігровим доказом. T4/T5 expectation відповідає погодженому контекстному контракту та явно прийнятому ризику; поза інтервалом Dialogue має пройти незалежно допустимий Gameplay HorPlus.

6. **Canonical — дефект реєстрації T3, не production RED.** [Лог audit](../../build-artifacts/dialogue-contract-audit/canonical-t4-t5.log) показує `registry_targets=61`, `runner_invocations=64`, `missing_inputs=3`: `unexpected_NDEBUG`, `embedded_resource_target_parity`, inventory mismatch. При цьому два T2 entries помилково лежать у `n06_m01_contract.runs`, а штатний [runner](../../tests/runner/test_harness_runner.ps1) читає `.runner`. Окремий supplemental `63/64`, один hardlink skip і невиконаний WARP не є успішним canonical. Після виправлення реєстрації штатний запуск може завершитися очікуваним ненульовим результатом через зафіксовані production RED; треба показати, що audit пройдено й обидва T2 режими реально запущено, а не вимагати штучного зеленого suite.

### Provider та generation: достатність у межах задачі

Наявні [provider/recovery S7](../../tests/plugin/lifecycle_authority_m1_harness.cpp#L1740), provider handoff через production adapter у [runtime fixture](../../tests/plugin/runtime_native_adapter_harness.cpp#L3425), сценарії foreign/stale cinematic generation та [перевірки generation effects](../../tests/plugin/lifecycle_authority_m1_harness.cpp#L755) забезпечують окремі суміжні гарантії. T5 перевіряє межі receiver/thread і cinematic/recovery; прямої повної комбінованої матриці ordinary ambiguous B × provider × stale generation не встановлено. За поточним scope і без конкретного доказу, що погоджена зміна торкається provider-гілки або створює новий спільний шлях stale generation, окрема комбінована матриця не є блокером. Не заявляти натомість, що всі комбінації або native callbacks у грі перевірені. При фактичній зміні provider/generation guard під час наступної реалізації цю оцінку переглянути за конкретним diff.

### Пакети тестових виправлень для погодження користувачем

**T6 — виправлення реєстрації T3 без послаблення audit.** У [tests/test_harnesses.json](../../tests/test_harnesses.json#L2062) прибрати помилково вкладені два entries з `n06_m01_contract.runs`, повернувши туди тільки чотири `zoom-in/zoom-out × off/on`; додати рівно два entries `dialogue_gameplay_independence_harness` з аргументами `off` та `on` у верхньорівневий `.runner`. Зберегти всі 64 попередні runner entries, їх порядок, аргументи та умови; нова кількість — 66. Зберегти окремі вже додані CTest OFF/ON та entry target T2.

У [tests/runner/test_cmd_audit.ps1](../../tests/runner/test_cmd_audit.ps1#L55) додати **лише** `dialogue_gameplay_independence_harness` до адресного дозволеного списку NDEBUG і expected resource users: harness включає той самий runtime adapter, що існуючий native fixture. Зберегти глобальну заборону NDEBUG та решту перевірок. Підвищити конкретні inventory expectations `60 → 61` і `64 → 66`, включно з умовною legacy parity-перевіркою кількості target, не видаляючи duplicate/missing/unknown checks. Додати явну перевірку, що новий target зареєстрований один раз, має рівно один runner `off` і один `on`, обидва використовують саме цей harness, а N06 має свої чотири початкові аргументи. Додати новий target до адресної перевірки збігу 59 production-adapter sources та правила одноразового включення runtime owner; перевіряти фактичний include у новому harness без послаблення перевірок двох наявних adapter targets. Не змінювати production code, існуючі source sets, наявні test runs, глобальні compile flags чи тестові expectations. Зафіксувати before/after 64 попередніх runner entries та їх ідентичність; перевірити, що audit проходить і штатний runner справді доходить до T2 OFF/ON навіть за очікуваного functional RED. Якщо runner зупиняється на першому FAIL до T2, виконати окремі цільові прогони і чітко показати, що registry містить обидва режими; не змінювати stop-on-failure семантику наявного runner заради демонстрації.

**T7 — виправлення очікування changed-target у T1.** У [lifecycle_authority_transition_model.hpp](../../tests/plugin/lifecycle_authority_transition_model.hpp#L428) додати окремий явний `SetterExpectation` для першого **retarget** sample, коли попередня phase — Exiting: `accepted=false`, action `ForeignSetterIgnored`, native argument без змін, той самий receiver, captured policy та підтверджений episode збережені; перевірити, що новий непідтверджений кандидат відображає поточний source/target, не вважати його класифікованим. У [callback model](../../tests/plugin/lifecycle_authority_callback_model.hpp#L287) застосувати саме це очікування тільки до `event/changed-exit-start`; наступний `changed-exit-confirm` і endpoint зберігають явні строгі expectations за погодженими правилами. Наявний перший `UnconfirmedExit` з Active і default accepted залишити строгими. Перевірити revision/контракт коректно для реального state change: `accepted=false` не означає no-op, якщо новий candidate цілеспрямовано збережений. Додати чутливий контроль, що довільний rejected entry або чужа помилка не проходить як допустимий retarget, не повертати глобальне `accepted || ForeignSetterIgnored`. Не змінювати production, інші модельні edges або числовий oracle. Якщо наступний крок виявить ще одну модельну суперечність, надати конкретний контрприклад Analyst; не дописувати автоматичні винятки.

### Наступна дія

Отримати окреме погодження користувача для **T6–T7**, оскільки вони змінюють наявні файли audit/test models. Потім Executor реалізує лише погоджений тестовий пакет на незміненому production, запускає необхідні цільові та canonical перевірки з containment, документує registry identity, результати/пропуски/cleanup та нові hashes. Analyst повторно перевіряє змінені гарантії й класифікацію RED, після чого фіксується цілісна тестова база T1–T7 і лише тоді можливе окремо дозволене функціональне виправлення. Не виправляти тести для приховування 8 post-terminal або 12 next-Dialogue розбіжностей.

Рев’ю виконано без повторного запуску тестів. Production-код, тести, ASI, гра, Git, коміти і стаття не змінювалися.

## Executor — пакет T6–T7 та цілісний кандидат T1–T7

**Стан — готовий до незалежного рев’ю тестової бази.** Production-код не змінено, функціональне виправлення не розпочато.

### Реалізація та ідентичність

- T6: два T2 запуски перенесено з N06 у верхньорівневий runner. Audit перевіряє 61 target, 66 запусків, N06 × 4, окремі T2 OFF/ON, адресні NDEBUG/resource та 59 adapter sources, одноразове включення runtime owner. Глобальна заборона NDEBUG і решта audit збережені.
- T7: окреме очікування RetargetExit тільки для changed-exit-start. Перевіряються Exiting, незмінний аргумент і captured policy/baseline, новий непідтверджений кандидат, зміна revision та ForeignSetterIgnored. Негативні контрприклади для Active, іншого source/target, action та аргументу відхиляються. Інші edges не змінено.
- [Ідентичність](../../build-artifacts/dialogue-contract-audit/t6-t7-identity.json) підтверджує 64 попередні runner entries у тому самому порядку, без зміни аргументів. Решта registry, включно з source sets, незмінна. Із 277 файлів змінилися лише чотири погоджені тестові файли, усі 177 src/ незмінні. Нових source/test файлів не виявлено.
- [Маніфест кандидата](../../build-artifacts/dialogue-contract-audit/test-t1-t7-candidate-sha256.json), SHA-256 4F5DC5E49F714920D82F96F8AC2FDADFEEE218B1F7013D43305090CB3856EC14.

### Перевірки

- [Штатний test.cmd -NonGraphics](../../build-artifacts/dialogue-contract-audit/t6-t7-canonical-verified.log): registry audit PASS, 61/61 target, 66 запусків, обидва T2 реально виконано. 64 PASS / 2 FAIL запусків, обидва T2. Штатний exit 1 через production RED, cleanup підтверджено. WARP пропущено в неграфічному профілі. Один hardlink_ownership SKIP через Windows error 5.
- T2 OFF/ON: 52 PASS / 20 FAIL на режим. Залишаються 8 post-terminal Gameplay та 12 next-Dialogue розбіжностей, класифікованих у рев’ю Analyst. T5: 294 PASS / 18 FAIL на режим, неоднозначний B. Fail-fast обмежує перевірку наступних кадрів у кожній комбінації.
- [Цільові T1 і T2](../../build-artifacts/dialogue-contract-audit/t6-t7-targets/final-targeted-results.json): transition model та generated events PASS, T2 OFF/ON exit 1. Нових неочікуваних FAIL у виконаних перевірках не виявлено.
- [T4](../../build-artifacts/dialogue-contract-audit/t6-t7-targets/targeted-t4-results.json): OFF та ON по 8 PASS / 7 FAIL, результати ідентичні попередньому прогону. [Зведення цільового запуску](../../build-artifacts/dialogue-contract-audit/t6-t7-targets-final.log). Усі запуски виконано з контрольованим завершенням дерева процесів.
- Функціональні очікування не пом’якшувалися для GREEN. ASI, гру, Git, коміти та статтю не чіпали. Наступний етап — незалежна оцінка Analyst і фіксація бази за його рішенням.

## Analyst: завершальне рев’ю та фіксація тестової бази T1–T7

**PASS для тестової бази; production-кандидат має відкриті RED і не є ігрово прийнятим.** T6–T7 відповідають погодженому вузькому обсягу. Конкретних невирішених дефектів тестової бази в перевіреній межі не встановлено. Наступна дія — передача Executor на production repair за порядком нижче; це рев’ю не змінює код і не є production build чи ігровою перевіркою.

### Ідентичність і незалежно перевірені зміни

- Зафіксована база — [manifest T1–T7](../../build-artifacts/dialogue-contract-audit/test-t1-t7-candidate-sha256.json), SHA-256 `4F5DC5E49F714920D82F96F8AC2FDADFEEE218B1F7013D43305090CB3856EC14`. Незалежно перераховано всі **277/277** файлів: відсутніх або змінених немає. Порівняння з manifest T1–T5 показує рівно чотири змінені файли: `tests/plugin/lifecycle_authority_callback_model.hpp`, `tests/plugin/lifecycle_authority_transition_model.hpp`, `tests/runner/test_cmd_audit.ps1`, `tests/test_harnesses.json`. Усі **177** перелічених `src/` збігаються з переданою базою; незареєстрованих source/test файлів перевірених розширень не виявлено. Це фіксація складу manifest і перевірених дерев `src/` та `tests/`, а не засвідчення кожної зовнішньої залежності чи всієї машини.
- [Збережені 64 runner entries](../../build-artifacts/dialogue-contract-audit/t6-t7-before-runner.json) незалежно порівняні з поточним `.runner` після видалення лише двох нових T2 entries: збіг за порядком, аргументами та іншими полями. Нові entries рівно `dialogue_gameplay_independence_harness off/on`; N06 знову містить початкові чотири zoom × diagnostic cases. Audit зберігає checks дублікатів, відсутніх і невідомих target, заборону глобального NDEBUG, адресні NDEBUG/resource users, parity 59 adapter sources та одноразове включення runtime owner. Поточні inventory — 61 target/66 runner invocations. T6 не вимикає попередні перевірки.
- [RetargetExit](../../tests/plugin/lifecycle_authority_transition_model.hpp#L457) застосовано лише до `changed-exit-start`: вимагає `accepted=false`, точну action, Exiting до/після, native argument, незмінні receiver/policy/baseline, нові source/target/first/previous, некласифікований endpoint і зростання revision. Вбудовані негативні контролі підставляють Active, інший source, target, action та змінений argument і вимагають відхилення кожного. Default accepted та окрема перевірка першого UnconfirmedExit з Active збережені; глобальний дозвіл довільного rejected setter не повернуто. Generated-events PASS показує проходження цих assertions на виконаних шляхах, але не є доказом усіх native траєкторій у грі.

### Результати і зафіксовані production RED

[Штатний NonGraphics](../../build-artifacts/dialogue-contract-audit/t6-t7-canonical-verified.log): registry audit PASS, 61 target, 66 запусків; **64 PASS / 2 FAIL**, обидва — T2 OFF/ON, exit 1, process-tree cleanup підтверджено. Один hardlink subcase SKIP через Windows error 5; WARP/graphics subcase не виконано. [Цільові результати](../../build-artifacts/dialogue-contract-audit/t6-t7-targets/final-targeted-results.json): transition model, callback model, transition matrix і generated events PASS; T2 OFF/ON — очікуваний RED. [T4](../../build-artifacts/dialogue-contract-audit/t6-t7-targets/targeted-t4-results.json) — по 8 PASS / 7 FAIL у кожному режимі. T2 — по 52 PASS / 20 FAIL: 8 post-terminal Gameplay та 12 next-Dialogue; T5 — по 294 PASS / 18 FAIL: контекстна policy після B. OFF/ON — повтори тих самих функціональних причин, а не окремі дефекти. Fail-fast обмежує твердження про пізніші assertions у кожному failing сценарії; застосовуються межі попереднього рев’ю.

Ці RED — очікувані результати зафіксованої бази проти поточного production, не дозвіл змінювати oracle і не ігровий PASS. Повний canonical має exit 1 і не називається зеленим. Provider і stale-generation мають окремі наявні перевірки з межами, наведеними в попередньому рев’ю; нової комбінованої матриці без конкретного ризику не вимагаємо.

### Звірка архітектурного рішення і порядок Executor

Погоджене рішення охоплює всі три встановлені механізми RED: (1) загальний допуск фізичного Gameplay Writer без залежності від непідтвердженого Candidate — post-terminal; (2) захоплення того самого першого допустимого C sample після `SourceChanged`/`TargetChanged` у candidate reducer без активації одним callback — next-Dialogue; (3) скасування необмеженого ordinary Writer suspension та контекстна policy підтвердженого episode — T4/T5. Поза Dialogue-інтервалом незмінений вхід іде через незалежно допустимий Gameplay HorPlus; це не право обходити Cinematic/provider/recovery guards. Погоджений залишковий ризик невідрізненного стороннього Writer зберігається. Додаткової архітектурної гілки лише для `changed-exit-start` не потрібно: T7 виправив test oracle для допустимого непідтвердженого retarget.

Після передачі Executor і в межах дозволеного функціонального scope:

1. Звірити manifest бази, registry/execution conditions та production вхід; жоден зафіксований test/audit/реєстр не змінювати. Якщо виявиться інший дефект тесту або відбитки не збігаються, зупинити залежну роботу й застосувати окрему процедуру Analyst/погодження; не коригувати expectation для GREEN.
2. У `Accept(WriterEvent)` прибрати заборону загального допустимого фізичного Gameplay-шляху лише через ordinary Candidate, залишивши самостійні provenance/source/aspect/flags/viewport checks і пріоритет Cinematic/provider/recovery/exclusion. Не підвищувати `Retained` до `Current` за числовою близькістю і не допускати Candidate до Gameplay baseline. `BindNativeWriterFacts`, `GameplaySample`, `ResolveCorrectionOwner` та фізичний Writer узгодити з цією відмінністю; не вводити новий candidate-specific трансформ або таймер.
3. У `ProcessDialogueBoundary` для непідтвердженого ordinary Candidate після `SourceChanged`/`TargetChanged` зберегти той самий валідний descending callback як початок нового candidate з новими source/target/receiver/generation та baseline; наступний узгоджений спад окремо підтверджує активацію. Не застосовувати recapture до confirmed episode/provider/cinematic/recovery, не переносити Gameplay baseline за одним числовим збігом.
4. У ordinary episode прибрати `ordinaryWriterSuspended` як безстрокову передумову continuation. Відхилений Setter залишається native, не переносить ownership і сам не завершує episode; контекстно допустимий Writer отримує captured policy, а прийнята exit-пара та endpoint зберігають власні перевірки. Передати вихід Dialogue mapping до єдиного фізичного Gameplay pipeline без double correction; sample поза Dialogue-інтервалом за потреби все одно отримує незалежно допустимий Gameplay HorPlus. Зберегти enable/epoch/identity, Gameplay OFF, AspectRecalculation/RuntimeCombine, provider, Cinematics, recovery і допустимий неодночасний diagnostic path. За необхідності узгодити production trace без зміни тестової бази.
5. На новому production-кандидаті виконати адресні T1–T7, T4 OFF/ON і штатний дозволений NonGraphics canonical з containment та cleanup. Критерії: зафіксовані T2 72/72 комбінації і T5 312/312 на кожен diagnostic mode без раніше встановлених RED; T4 15/15 OFF і ON; T1 generated/transition PASS; усі 66 canonical invocations PASS або зафіксований допустимий environment SKIP без нового FAIL; registry audit PASS; усі попередні гарантії та тестовий manifest незмінні. Якщо з’явиться інша відмова, класифікувати її за конкретним шляхом, не перераховувати автоматично як очікуваний RED або як дефект тесту. WARP/graphics skip вказати, не видавати за виконаний. За зміни scope або виявлення конкретної нової залежності — передати Analyst контрприклад.
6. Зафіксувати ідентичність production-кандидата й результати, передати на незалежне рев’ю. Production ASI, інсталяція та гра — окремі подальші дії за відповідним дозволом; попередній runtime PID 7328 та прийнятий контекстний ризик не вважаються остаточно підтвердженими виправленими до ігрового приймання.

Рев’ю read-only щодо production і тестів; перевірки повторно не запускалися. ASI, гра, Git, коміти та стаття не змінювалися.

## Executor — production repair за погодженим контрактом T1–T7

**Стан — кандидат на незалежне рев’ю.** Користувач погодив production repair у поточному повідомленні. ASI, гру, Git, коміти та статтю не чіпали.

### Реалізація

1. У [Lifecycle Authority](../../src/plugin/lifecycle_authority_core.hpp) фізична Gameplay-корекція може виконуватися за незалежно перевірених native provenance, source, aspect, flags і viewport навіть за ordinary Candidate. Сам Candidate не стає Gameplay baseline. Незалежний доказ Gameplay role зберігає попереднє завершення кандидата; непідтверджений scalar його не завершує. Збережені guards Cinematic, provider, recovery, exclusion і межа фізичного Writer.
2. У [Dialogue boundary](../../src/plugin/dialogue_boundary_transaction.hpp) зміна source/target непідтвердженого кандидата може захопити поточний валідний descending sample як початок нового кандидата. Receiver і generation прив’язуються заново; активація потребує наступного узгодженого спостереження. Інші причини скасування збережено.
3. В Authority неоднозначний Setter більше не встановлює безстроковий Writer suspension. Зберігається контекстний допуск captured policy та захист ідентичності, provenance і generation. Незавершений exit початкового Setter зберігає семантику першого native sample до підтвердження exit. Поза Dialogue-інтервалом Gameplay transform залишається незалежним. Legacy поле suspension залишено для сумісності наявної проєкції та тестів, функціональне рішення на нього не спирається.

### Перевірки

- Вхідний [T1–T7 manifest](../../build-artifacts/dialogue-contract-audit/test-t1-t7-candidate-sha256.json) мав погоджений SHA-256 4F5DC5E49F714920D82F96F8AC2FDADFEEE218B1F7013D43305090CB3856EC14. Перед редагуванням збіглися 277/277.
- [Ідентичність кандидата](../../build-artifacts/dialogue-contract-audit/production-repair-identity.json) підтверджує зміну лише двох зазначених production headers. Усі зафіксовані тести, audit, registry та умови виконання незмінні. [Manifest кандидата](../../build-artifacts/dialogue-contract-audit/production-repair-candidate-sha256.json) SHA-256 C60E0F2E0360FFE3BC27353461CD764873E3A6C24D603DD320A1E50BBF9EFF09.
- [Перший canonical](../../build-artifacts/dialogue-contract-audit/production-repair-canonical.log) виявив регресії суміжних T1 corrective bindings та першого exit Writer. Уточнено межу retirement за незалежним доказом і стан непідтвердженого exit. Тести не змінювалися.
- [Фінальний NonGraphics canonical](../../build-artifacts/dialogue-contract-audit/production-repair-canonical-v2.log) — registry audit PASS, 66/66 PASS, 0 FAIL. T2 72/72 і T5 312/312 у кожному режимі Diagnostics. WARP не запускався. Один hardlink_ownership SKIP через Windows error 5.
- [Цільові перевірки](../../build-artifacts/dialogue-contract-audit/production-repair-targets.log) — T1 transition, callback, generated events PASS; T4 15/15 OFF і 15/15 ON. [Результати](../../build-artifacts/dialogue-contract-audit/production-repair-results/targeted-t4-results.json). Контрольоване завершення процесів підтверджено.
- Допоміжний повторний запуск використав попередні шляхи t6-t7-targets і перезаписав їхні вихідні файли. Попередні результати T6–T7 збережені в [canonical log](../../build-artifacts/dialogue-contract-audit/t6-t7-canonical-verified.log) і [зведенні](../../build-artifacts/dialogue-contract-audit/t6-t7-targets-final.log); поточні цільові результати скопійовано до production-repair-results.

Офлайн перевірки використовують production шляхи із симульованими native входами та store. Ігрове приймання і production build не виконувалися. Залишковий ризик контекстно нерозрізненого стороннього Writer залишається погодженим. Наступна дія — незалежне рев’ю Analyst.

## Analyst: незалежне рев’ю production repair

**FAIL — конкретний блокер порушує погоджену живучість Dialogue.** Кандидат не готовий до production ASI build та ігрового приймання. Усі 66 штатних NonGraphics запусків пройшли лише щодо зафіксованих очікувань; одне з них не охоплює узгоджену поведінку першого непідтвердженого exit від того самого Setter і фактично вимагає Gameplay-only результат. Це помилка мого попереднього прийняття тестової бази: T1–T7 потребує конкретного доповнення й повторної фіксації, а не загального скасування всіх попередніх результатів.

### Блокер: нова залежність Writer від повторного same-source Setter

У [ordinaryContinuation](../../src/plugin/lifecycle_authority_core.hpp#L2075) додано умову `!(ordinaryExit.source == dialogueCallbackSource && !ordinaryExit.classified)`. Детермінований контрприклад на фактичному шляху: ordinary Dialogue Active, receiver/thread/generation і provenance допустимі, захоплена Reduced, A — source входу; A один раз подає висхідний native sample у напрямку валідної нової target. У [SetterEvent](../../src/plugin/lifecycle_authority_core.hpp#L1540) це утворює `ordinaryExit.source=A`, `classified=false`, episode лишається Active. Далі будь-яка кількість допустимих Writer до іншого Setter потрапляє під новий gate: `ordinaryContinuation=false`, Dialogue mapping не застосовується, хоча policy й episode залишаються активними. Жоден сам Writer не підтверджує пару, а нативна гарантія другого Setter відсутня. Отже, пропуск може тривати необмежено; це відтворює клас попередньої проблеми suspension через іншу умову, хоч legacy `ordinaryWriterSuspended` більше не є функціональним gate.

Погоджений [контракт](#analyst-погоджений-контракт-writer-і-тестовий-пакет-t4t5) надає контекстно допустимим Writer captured policy під час підтвердженого episode, а непідтвердженому Setter не надає права змінити ownership чи завершити episode. Він не встановлює виняток для того самого source A. Прийнятий користувачем ризик неоднозначної атрибуції не доводить походження Writer, але не дозволяє блокувати всю корекцію до непідтвердженого майбутнього callback.

Чутливість конкретна: [перший canonical Executor](../../build-artifacts/dialogue-contract-audit/production-repair-canonical.log) зафіксував `dialogue-exit-start-writer`, raw `79.6498°`, 32:9, synthetic baseline `130.311°`, Reduced: test очікував Gameplay-only `118.107°`, перша реалізація дала приблизно `149.588°`. Незалежний оптичний розрахунок для captured Reduced і цих параметрів також дає приблизно `149.588°`. Після доданого gate модельна assertion стає зеленою, але її [очікування](../../tests/plugin/lifecycle_authority_transition_model.hpp#L687) `HorPlus(start), Gameplay` суперечить погодженому контракту. Це статичний контрприклад і вже наявний результат першого тестового прогону, а не заявлений новий ігровий запис. Його наявність не доводить, що вся перша реалізація була правильною: вона окремо провалила corrective bindings.

### Інші перевірені шляхи та межі

- Candidate correction: відновлена окрема умова **незалежно доведеного** Gameplay role для terminal retirement; простий змінений scalar не є таким доказом. Це відповідає відмовам першого `corrective bindings` та їхній перевірці у [corrective cases](../../tests/plugin/lifecycle_authority_corrective_cases.hpp#L130). Для correction-only Candidate актуальні native/source/aspect/flags/viewport і фізичний readback, а `GameplaySample` окремо не приймає Candidate як baseline. Збережені видимі guards Cinematic, recovery, exclusion і provider; попередній ретроспективний PASS не переноситься автоматично на цей новий gate.
- Recapture в [dialogue_boundary_transaction.hpp](../../src/plugin/dialogue_boundary_transaction.hpp#L463) робить новий Begin лише при `SourceChanged/TargetChanged`, валідному receiver і descending відносно target; baseline = поточний sample, активна policy ще не захоплюється, і наступний узгоджений sample потрібний для Activate. Окремий confirmed-episode шлях у Authority обробляється раніше. Поточні T2 і T5 PASS на перевірених послідовностях; незареєстроване походження всіх native подій це не доводить.
- Поле `ordinaryWriterSuspended` залишене у проєкції/trace і лише скидається; пошук поточних `src/` не виявив його читання в функціональному рішенні. Проте блокер вище створює **новий** функціональний gate з еквівалентною проблемою живучості у same-source випадку. Не видавати видалення читання legacy поля за доказ усунення всіх шляхів suspension.
- На розглянутих шляхах збережено явні guards Cinematic/provider/recovery/exclusion, параметри Gameplay OFF/режимів, перевірки identity/generation і bypass вже скоригованих значень. Поза Dialogue entry-інтервалом корекція самого Dialogue не повинна забороняти окремо допустимий Gameplay HorPlus. Офлайн результати не встановлюють повного нативного походження або всіх візуальних переходів.

### Ідентичність і перевірки кандидата

Зіставлено [T1–T7 manifest](../../build-artifacts/dialogue-contract-audit/test-t1-t7-candidate-sha256.json) SHA-256 `4F5DC5E49F714920D82F96F8AC2FDADFEEE218B1F7013D43305090CB3856EC14` та [production manifest](../../build-artifacts/dialogue-contract-audit/production-repair-candidate-sha256.json) SHA-256 `C60E0F2E0360FFE3BC27353461CD764873E3A6C24D603DD320A1E50BBF9EFF09`. Усі 277 перелічених файлів production-кандидата збігаються з поточним вмістом; щодо тестової бази змінилися лише два названі production headers, зафіксовані тести/registry/audit не змінені. Це не охоплює зовнішні залежності поза manifest.

[Фінальний canonical](../../build-artifacts/dialogue-contract-audit/production-repair-canonical-v2.log) повідомляє 66/66 PASS, один hardlink SKIP/error 5, WARP пропущено; [T4](../../build-artifacts/dialogue-contract-audit/production-repair-results/targeted-t4-results.json) — 15/15 OFF і ON. Ці факти достовірні в межах сценаріїв та збережених логів, але не перевіряють наведену суперечну продуктову вимогу. Перезапис допоміжних файлів T6–T7 зафіксований Executor; первинний [canonical T6–T7](../../build-artifacts/dialogue-contract-audit/t6-t7-canonical-verified.log), [зведення](../../build-artifacts/dialogue-contract-audit/t6-t7-targets-final.log) та попередня незалежна фіксація дають достатньо доказів ідентичності бази й історичних RED для цього рев’ю. Не стверджувати відновлення перезаписаних деталей кожного окремого targeted log.

### Пропонований пакет T8 і наступний production repair

Потрібне погодження користувача за [канонічною процедурою](../../../../agent-rules/core/validation-review.md#independence-of-existing-tests), оскільки встановлено некоректну **наявну** assertion. До погодження та окремої тестової реалізації тестова база T1–T7 залишається незмінною; production repair не продовжувати за її помилковим Gameplay-only очікуванням.

1. **T8, конкретний тест:** у `Sequence::ExitDialogue` замінити тільки ordinary `dialogue-exit-start-writer` expectation з `HorPlus(start), CorrectionOwner::Gameplay` на незалежно обчислені `HorPlus(EnterSample(start)), CorrectionOwner::Dialogue`: це captured Reduced до підтвердження нового exit. Зберегти native Setter argument, expectation `UnconfirmedExit`, інші lifecycle/provider/exit assertions і всі існуючі режими та допуски. До наявного окремого `dialogue_gameplay_independence_harness.cpp` додати цільову регресію: A Active, той самий A подає перший висхідний exit sample з новим target; **без другого Setter** три допустимі Writer на тому самому receiver/thread/generation. Перевірити captured policy та кінцеві окремі native stores за незалежним double oracle у Diagnostics OFF/ON, з увімкненим та вимкненим Gameplay; зберегти всі T1–T7 сценарії. Додати чутливий контроль для іншого B, підтвердження другого A sample та вже скоригованого/позаінтервального input із незалежним Gameplay HorPlus, не вимагаючи додаткової неспорідненої матриці provider.
2. Executor після окремого погодження реалізує T8 **лише в тестовому етапі**, production незмінний; компілює та виконує цільові перевірки й штатний погоджений профіль із containment. Зафіксувати фактичний RED gate на поточному production, відрізняючи його від test setup/інших FAIL, незмінність production, склад тестів і cleanup. Analyst незалежно перевіряє й повторно фіксує цілісну базу T1–T8; жодна тестова assertion не послаблюється для GREEN.
3. Лише на повторно зафіксованій тестовій базі Executor у production прибирає **саме** залежність `ordinaryContinuation` від `ordinaryExit.source == dialogueCallbackSource && !classified`, не замінюючи її таймером, іншим indefinite gate або передачею ownership через один sample. Перший непідтверджений Setter залишається native й не підтверджує exit; Writer застосовує captured policy за наявними receiver/thread/generation/provenance/context guards. Другий узгоджений sample підтверджує exit, endpoint/retarget і відхилення сторонніх викликів зберігають власні гарантії. Усі інші два виправлення, corrective bindings, Gameplay OFF, baseline admission і Cinematic/provider/recovery зберегти; поза Dialogue-інтервалом Gameplay HorPlus застосовується окремо, якщо допустимий.
4. На незмінній базі T1–T8 виконати адресні OFF/ON, раніше погоджені T1–T7 і штатний NonGraphics canonical; окремо перевірити конкретний same-A сценарій, відсутність double correction, policy snapshot і те, що `changed_scalar_alone_does_not_terminate_candidate` лишається PASS. Зафіксувати hashes, проходження або причини пропусків та cleanup; передати стабільний кандидат на незалежне рев’ю. Production ASI build і гра — лише після PASS та відповідного дозволу.

У цьому рев’ю production-код, тести, ASI, гру, Git, коміти та статтю не змінено. Тести повторно не запускалися.

## Executor — погоджений тестовий пакет T8

**Стан — кандидат на незалежне рев’ю Analyst.** Користувач погодив виключно T8. Production repair не продовжено. ASI, гру, Git, коміти та статтю не чіпали.

### Зміни

- [Transition model](../../tests/plugin/lifecycle_authority_transition_model.hpp) очікує captured Dialogue policy для першого непідтвердженого exit Writer. Native Setter та інші очікування збережені.
- [Dialogue harness](../../tests/plugin/dialogue_gameplay_independence_harness.cpp) додає T8: три окремі native stores після першого rising Setter A без наступного Setter. Перевіряються всі три числові результати за незалежним оптичним oracle. Контролі охоплюють інший B, підтвердження другим A, позаінтервальний sample та prepared/corrected provenance. Матриця охоплює три Gameplay modes, чотири policy, Gameplay OFF/ON та Diagnostics OFF/ON.
- [Ідентичність](../../build-artifacts/dialogue-contract-audit/t8-identity.json) підтверджує 277 файлів, зміну лише двох погоджених тестових файлів. Усі 177 src/ незмінні, registry, audit, решта тестів і умови виконання незмінні. [Manifest T1–T8](../../build-artifacts/dialogue-contract-audit/test-t1-t8-candidate-sha256.json) SHA-256 5AA6F379CB674D8FE81FAEB4AA6396F7445EF3EE1A0974F3339DE04FCE8313C6.

### Результати

- [Фінальний NonGraphics canonical](../../build-artifacts/dialogue-contract-audit/t8-canonical-final.log): registry audit PASS, 63/66 PASS, 3 FAIL, exit 1. Два FAIL — T8 OFF/ON, третій — T1 camera writer transition на changed expectation. Cleanup підтверджено.
- T8 — 102/120 PASS, 18 RED на кожен Diagnostics mode. Усі RED — same-A pending exit, три не-Native policy × три Gameplay modes × Gameplay OFF/ON. Усі три stores виконано та порівняно. Наприклад Reduced без Gameplay: 73,3023° замість 82,0103°. Контрольні сценарії пройшли.
- T1 transition RED: dialogue-exit-start-writer очікує 149,588°, отримано 118,107°; expected Dialogue, actual Gameplay. Generated events PASS. Це та сама підтверджена контекстна залежність, не нова помилка oracle.
- T2 72/72 і T5 312/312 на режим. [Цільові T1/T2](../../build-artifacts/dialogue-contract-audit/t8-targets/final-targeted-results.json) та [T4](../../build-artifacts/dialogue-contract-audit/t8-targets/targeted-t4-results.json) — T4 15/15 OFF і ON. [Зведення](../../build-artifacts/dialogue-contract-audit/t8-targets.log) містить фактичні exit codes.
- Один hardlink_ownership SKIP через Windows error 5. WARP пропущено в NonGraphics. Жодних інших FAIL у виконаному наборі не виявлено.

Офлайн сценарії використовують production шлях із симульованими native входами та store. Наступна дія — адресне незалежне рев’ю і повторна фіксація T1–T8. Лише після цього можливе окремо дозволене production-виправлення.

## Analyst: адресне незалежне рев’ю і фіксація T1–T8

**PASS тестової бази; production repair залишається відкритим.** T8 відповідає погодженому пакету, конкретних блокерів тестової бази в межах цього рев’ю не встановлено. База готова до адресного усунення залежності `ordinaryContinuation` від непідтвердженого same-source exit; production-кандидат до цього виправлення не готовий до ASI чи ігрового приймання.

### Перевірка змін і оракула

- У [transition model](../../tests/plugin/lifecycle_authority_transition_model.hpp#L687) перший ordinary exit Writer очікує `HorPlus(EnterSample(start))` і owner Dialogue; native Setter, явне `UnconfirmedExit` та інші розгалуження збережено. `EnterSample` обчислює проєкційний еталон через тестові `Projection`/`Degrees` і не викликає production Dialogue mapping. На synthetic `130.311°`, Reduced, 32:9 очікування `149.588°` відповідає незалежному оптичному розрахунку; Gameplay-only `118.107°` не задовольняє узгоджену policy.
- У [T8 harness](../../tests/plugin/dialogue_gameplay_independence_harness.cpp#L160) A залишається Active після першого rising sample; без нового Setter обчислюються та зберігаються три окремі Writer samples (`73.30233°`, `75°`, `85°`) через production callback і симульований native store. Масив `actual` ініціалізується трьома викликами `store` до спільного `Check`; незалежний oracle викликається для кожного значення. [Канонічний журнал](../../build-artifacts/dialogue-contract-audit/t8-canonical-final.log) містить `store=0`, `1`, `2` для кожної з 18 failing комбінацій окремо в OFF та ON: усі три фактично виконані та порівняні, не лише заплановані. Це симульований store, а не native інструкція чи відображення кадру в грі.
- Матриця T8: 3 Gameplay modes × 4 policies × Gameplay OFF/ON × 5 сценаріїв = 120 на кожен Diagnostics mode. Рівно 18 RED на mode — scenario 13 same-A для Adaptive/Reduced/Disabled у всіх modes та обох станах Gameplay; Native і контролі не дали FAIL. Контролі охоплюють інший B, підтвердження exit другим A, позаінтервальний FOV із незалежним Gameplay і PreparedDialogue/ModCorrectedOutput без повторного mapping. Для synthetic provenance цей портовий сценарій не є доказом повного runtime post-store шляху. 102 PASS не доводять походження будь-якого Writer в грі.

### Ідентичність і збережені докази

[Зафіксований manifest T1–T8](../../build-artifacts/dialogue-contract-audit/test-t1-t8-candidate-sha256.json) має SHA-256 `5AA6F379CB674D8FE81FAEB4AA6396F7445EF3EE1A0974F3339DE04FCE8313C6`. Незалежно перевірено **277/277** поточних файлів за його записами — розбіжностей чи відсутніх немає. Порівняно з manifest production repair, змінилися лише `tests/plugin/lifecycle_authority_transition_model.hpp` та `tests/plugin/dialogue_gameplay_independence_harness.cpp`; усі 177 охоплених `src/`, інші зафіксовані тести, CMake/registry/audit та умови запуску не змінилися. Це не доказ незмінності залежностей поза manifest.

[Пізніший canonical](../../build-artifacts/dialogue-contract-audit/t8-canonical-final.log) містить повторну компіляцію нового harness, registry audit PASS, 63/66 PASS та три очікувані FAIL: T8 OFF/ON і transition model на першому exit Writer. На кожен diagnostic mode T8 має 102 PASS/18 RED; T2 і T5 не дали додаткових FAIL. Один hardlink subcase SKIP через error 5, WARP у NonGraphics не виконувався; process-tree cleanup підтверджено. [T4](../../build-artifacts/dialogue-contract-audit/t8-targets/targeted-t4-results.json) — 15/15 OFF і ON; generated events PASS, transition model RED. Увага до часової ідентичності: окремі [адресні T8 логи](../../build-artifacts/dialogue-contract-audit/t8-targets/final-dialogue_gameplay_independence_harness-off.log) записані до фінальної зміни фікстури на перевірку трьох stores. Вони підтверджують попередній RED першого sample, але **доказ усіх трьох stores** — пізніший canonical, а не ці адресні логи. Повторний прогін заради дублювання доказу не потрібний.

### Наступна дія і критерії

Executor на зафіксованій незмінній тестовій базі T1–T8 адресно прибирає залежність `ordinaryContinuation` від `ordinaryExit.source == dialogueCallbackSource && !classified`, не вводячи таймер, повторний Setter або інший механізм призупинення. Зберігає native argument першого Setter, непідтверджений exit/ownership, captured policy, всі receiver/thread/generation/provenance guards, незалежний Gameplay HorPlus поза інтервалом Dialogue та попередні candidate/Gameplay/provider/Cinematics/recovery виправлення.

Приймання repair: T8 **120/120** на кожен Diagnostics mode; T1 PASS; T2/T4/T5 залишаються PASS; canonical **66/66 без функціональних FAIL**, із чесним переліком environment SKIP та WARP; відбитки тестової бази й умови виконання незмінні, containment і cleanup підтверджені. Відмінності від цього критерію класифікувати за фактичними даними, не редагувати тест задля GREEN. Далі — незалежне рев’ю production-кандидата; ASI build і гра залишаються окремими подальшими діями.

У цьому рев’ю production-код, тести, ASI, гру, Git, коміти та статтю не змінено; тести повторно не запускалися.

## Executor — адресне production-виправлення T8

**Стан — кандидат на адресне незалежне рев’ю Analyst.** Користувач погодив виправлення в поточному повідомленні. ASI, гру, Git, коміти та статтю не чіпали.

- Перед змінами [вхідний manifest](../../build-artifacts/dialogue-contract-audit/test-t1-t8-candidate-sha256.json) збігся за SHA-256 5AA6F379CB674D8FE81FAEB4AA6396F7445EF3EE1A0974F3339DE04FCE8313C6, усі 277/277 файлів збіглися.
- У [Lifecycle Authority](../../src/plugin/lifecycle_authority_core.hpp) вилучено лише умову, що виключала ordinaryContinuation для непідтвердженого exit того самого source. Умови receiver/thread/generation/provenance, provider, cinematic, recovery та логіка класифікації exit незмінні. Нового gate не додано.
- [Ідентичність](../../build-artifacts/dialogue-contract-audit/t8-repair-identity.json) підтверджує зміну одного production header. Усі тести T1–T8, registry, audit і умови виконання незмінні. [Manifest кандидата](../../build-artifacts/dialogue-contract-audit/t8-repair-candidate-sha256.json) SHA-256 60E5C6D42AF6BECB278B72B85034690CFAEAA406B26AF02CCA137B4A430E07A9.
- [NonGraphics canonical](../../build-artifacts/dialogue-contract-audit/t8-repair-canonical.log) — registry audit PASS, 66/66 PASS, 0 FAIL, exit 0. T2 72/72, T5 312/312, T8 120/120 на кожен Diagnostics mode.
- [Цільові перевірки](../../build-artifacts/dialogue-contract-audit/t8-repair-targets.log) — T1 transition/callback/generated PASS, T4 15/15 OFF і ON, T2 OFF/ON PASS. [Результати](../../build-artifacts/dialogue-contract-audit/t8-repair-targets/final-targeted-results.json). Process-tree cleanup підтверджено.
- Один hardlink_ownership SKIP через Windows error 5. WARP не запускався. Офлайн перевірки використовують симульовані native входи та store; ігрове приймання не виконано.

Наступна дія — незалежне рев’ю цього production-кандидата. Збірка та гра залишаються окремими етапами.

## Analyst: адресне незалежне рев’ю фінального production repair T8

**PASS.** Конкретних блокувальних дефектів у межах адресної зміни не виявлено. Кандидат готовий до production ASI build і подальшого окремого ігрового приймання; це не є твердженням про перевірену сумісність у грі.

### Фактична зміна та поведінка

Зіставлено [manifest зафіксованої бази T1–T8](../../build-artifacts/dialogue-contract-audit/test-t1-t8-candidate-sha256.json) SHA-256 `5AA6F379CB674D8FE81FAEB4AA6396F7445EF3EE1A0974F3339DE04FCE8313C6` і [manifest кандидата](../../build-artifacts/dialogue-contract-audit/t8-repair-candidate-sha256.json) SHA-256 `60E5C6D42AF6BECB278B72B85034690CFAEAA406B26AF02CCA137B4A430E07A9`. Незалежно перераховано всі **277/277** файлів кандидата: відсутніх або невідповідних немає. Порівняння manifest показує єдиний змінений файл `src/plugin/lifecycle_authority_core.hpp`; тестова база, реєстрація та умови виконання збережені.

Для точного порівняння попередню версію header реконструйовано **лише в пам’яті**, вставивши назад два рядки вилученого same-source gate у єдине відповідне місце поточного файла. SHA-256 отриманого вмісту `78BB8D608877690E7ABF5EADFDF3F1D084768B9496C319C4E691ABD4E39ABFCD` збігається з попереднім manifest. Отже, в перевіреному файлі зміна справді обмежена видаленням `!(ordinaryExit.source == dialogueCallbackSource && !ordinaryExit.classified)`; додаткового gate, таймера чи іншого шляху призупинення ця зміна не вводить. Реконструкція не записувалася на диск.

У [ordinaryContinuation](../../src/plugin/lifecycle_authority_core.hpp#L2075) непідтверджений same-source exit більше не відкликає контекстну Dialogue policy. Перший Setter і надалі не підтверджує exit лише фактом source/одного sample; класифікація послідовності, captured policy, ownership і endpoint/наступна entry визначаються незміненими Setter/episode шляхами. Залишилися межі ordinary route, provider/arming, receiver, thread, generation, output, source relation, identity та provenance; перетворення явно ModCorrectedOutput/EffectiveReadback не повторюється. Поза інтервалом Dialogue незмінений Dialogue-вхід може пройти незалежно допустимий Gameplay pipeline. Попередні Candidate recapture, baseline admission і Gameplay correction не змінено — це підтверджується точним вмістом diff, а не лише GREEN. Контекстно нерозрізненний сторонній Writer як і раніше може отримати policy episode; користувач явно прийняв цей ризик.

### Результати і межі доказу

[Штатний NonGraphics](../../build-artifacts/dialogue-contract-audit/t8-repair-canonical.log): registry audit PASS, **66/66 PASS**, 0 FAIL; по `T8 cases=120 failures=0` для Diagnostics OFF і ON, загалом `dialogue gameplay independence failures=0` у кожному режимі (T2/T5/T8). [Цільові результати](../../build-artifacts/dialogue-contract-audit/t8-repair-targets/final-targeted-results.json): transition/callback/generated моделі й T2 OFF/ON PASS; [зведення T4](../../build-artifacts/dialogue-contract-audit/t8-repair-targets.log) — 30 PASS / 0 FAIL, тобто 15/15 для кожного diagnostic mode. Один hardlink subcase SKIP через Windows error 5; WARP у NonGraphics не запускався. Журнали повідомляють контрольоване завершення процесів/cleanup. Повторно тести не запускалися: зміна й ідентичність відповідають наявним доказам.

T8 і суміжні офлайн-фікстури використовують production adapters та симульовані native входи/store. Вони підтверджують перевірені функціональні сценарії, не доводять усіх ігрових callback-послідовностей, фактичного графічного рендерингу або усунення всіх давніх нестабільних запусків. Після окремого production build необхідно ідентифікувати фактичний ASI, а ігрове приймання Dialogue та Gameplay OFF/ON Diagnostics залишається окремим етапом.

У рев’ю production-код, тести, ASI, гру, Git, коміти та статтю не змінено.

## Production ASI — збірка прийнятого кандидата

**Готово до ігрового приймання.** Штатний `build.cmd` завершився з кодом 0 у production-профілі, startup timeline і dialogue discovery вимкнено. [Журнал збірки](../../build-artifacts/dialogue-contract-audit/t8-production-build.log) підтверджує компіляцію, компонування та публікацію ASI. Завершення контрольованого дерева процесів підтверджено.

- [Прийнятий manifest](../../build-artifacts/dialogue-contract-audit/t8-repair-candidate-sha256.json): `60E5C6D42AF6BECB278B72B85034690CFAEAA406B26AF02CCA137B4A430E07A9`. До та після збірки всі 277/277 файлів збіглися, розбіжностей немає.
- Артефакт [STALKER2CameraTweaks.asi](../../STALKER2CameraTweaks.asi), у корені репозиторію.
- Версія ресурсу файлу 4.1.0.0, продукту 4.1.0, відповідно до поточного CMakeLists.txt.
- Розмір 3 794 432 байти.
- SHA-256 `D9E0A63DB98E3BAB7E682FCD5440D21F3F3929D7EB57A262930C1F6CD1F7513F`.
- Опублікований ASI побайтово збігається з результатом production CMake. Код, тести й конфігурацію збірки не змінено.

### Сценарії ігрового приймання

1. На однаковій сцені перевірити Native, Adaptive, Reduced і Disabled. Adaptive та Reduced мають давати різний ступінь наближення там, де це передбачає траєкторія. Native зберігає нативний zoom, Disabled прибирає діалогове наближення.
2. Змінити режим через Overlay і hotkeys до діалогу та під час нього. Поточний episode зберігає захоплену політику, наступний використовує нову. Перевірити швидкі послідовні зміни.
3. Перевірити вхід, проміжне наближення, вихід і наступний діалог, зокрема плавність корекції під час виходу без повторного Setter. Не має бути подвійної корекції або завислого zoom.
4. Перевірити Gameplay HorPlus поза діалогом, переходи до катсцен і назад, а також повторний вхід у діалог. Повторити ключові сценарії з Diagnostics OFF та ON після перезапуску.

Гру не запускали, ASI у гру не встановлювали. Офлайн-перевірки не замінюють ігрового приймання.


## Ігрове приймання — перевірка журналів

Користувач повідомив, що візуально все працювало чудово. Перевірено надані журнали в `Stalker2/Binaries/Win64`. Запис стосується цього сеансу, Diagnostics ON, початкова політика Adaptive, Gameplay RuntimeCombine, Cinematics Auto/GameplayHorPlus.

- Основний журнал: 2381 рядок, SHA-256 `45DF9065DABDA67A3847FDE59D342A9DF660DCD02D767A21EE761819C5885D1B`.
- Overlay: 345 рядків, SHA-256 `E783389D2DD9061925B6753442D88938E4AB80FE2C8B5BC87515E70602FC21A7`.
- Обидва журнали містять PID 21616 і 29072. Обидві ініціалізації повідомили AVAILABLE для Gameplay, Cinematics, Dialogue, Hotkeys, Diagnostics і ZoomObserver. Обидва runtime identity та встановлений ASI відповідають прийнятому SHA-256 `D9E0A63DB98E3BAB7E682FCD5440D21F3F3929D7EB57A262930C1F6CD1F7513F`. Причину появи другого PID журнал не встановлює.
- Для PID 29072 зафіксовано 8 переходів Candidate → Active, 7 Active → Exiting, 66 ordinary-admitted та 7 exit-unconfirmed у gate trace. Підсумки Camera State містять 11284 post-store транзакції та 11284 корельовані post-process спостереження. У останньому підсумку identity/readback mismatches, droppedQueueFull, droppedContended та eventsWithoutWorker дорівнюють 0.
- Є два CINEMATIC_RECOVERY_COMPLETED, сім успішних записів RUNTIME_SETTING_PERSISTENCE та події показу/приховування й отримання вводу Overlay. У наданих журналах немає LOG_RECORDS_DROPPED або явних записів FAIL/FATAL/EXCEPTION/ERROR.
- Межі: gate trace показує запропоновані аргументи, а не кожен кінцевий native store. Збіг чисел у boundary provenance не доводить ідентичності об’єктів. Журнали не встановлюють повного числового порівняння всіх режимів та не підтверджують штатне завершення процесів. Візуальне приймання ґрунтується на повідомленні користувача.
## Analyst: індикатор Dialogue після вимкнення та повторного увімкнення — Diagnostics OFF

### Завершення обмеженого дослідження за рішенням користувача

**Стан: відомий непідтверджений недолік індикатора; не є блокером релізу. Дослідження завершене в установлених межах.** Користувач обмежив перевірку аналізом коду й автоматизованими перевірками, виключив додаткові запуски гри, нову діагностику, спеціальну ASI та повторне дослідження журналів. Попередні пропозиції нижче про додаткове зіставлення runtime/UI більше не є наступною дією і не ставлять умов для релізу.

Перевірено [EnableGate](../../src/plugin/lifecycle_authority_core.hpp#L2787): вимикання знімає armed/epoch/prepared, але не встановлює `RearmPending`; повторне увімкнення саме по собі теж не змінює фазу. Поточний [ordinary pathway](../../src/plugin/lifecycle_authority_core.hpp#L1485) класифікує exit, endpoint і наступну entry; [спільний reducer](../../src/plugin/dialogue_boundary_transaction.hpp#L401) може увійти до `RearmPending` при поверненні поблизу baseline і завершити його за нативною ціллю або скасувати за відповідних умов. Гілки мають різні передумови, тому правила одного механічно не переносяться на інший. [Проєкція Overlay](../../src/overlay/presentation/feature_presentation.cpp#L122) показує Waiting для `RearmPending` при увімкненому модулі й наявних потрібних фактах. Аналіз не встановив конкретної допустимої послідовності off/on та наступного підтвердженого episode, за якої поточний код саме помилково утримує цей статус. Відсутність наскрізної перевірки не є доказом правильності чи дефекту.

Виконано легкі наявні non-graphics перевірки з наявного `build-artifacts/cm/test-suite/tests`, послідовно через `tests/runner/process_tree_supervisor.psm1`: `recovery_rearm_harness` — PASS, `feature_presentation_harness` — PASS, exit 0, timeout 10 с, cleanup verified для кожного. Перша перевіряє локальні рішення recovery, друга — проєкцію синтетичних snapshots; жодна не відтворює повний ланцюг off/on → наступний діалог → фактичний намальований статус, тому це не доказ усунення симптому. Наявні executable використані без нової компіляції; повну побайтову відповідність усіх їхніх вхідних файлів не підтверджували.

Додатковий адресний виклик `runtime_authority_cutover_harness adaptive off` завершився exit 1 на assertion `setter with a changed native target must cancel the same scope's Candidate`, до перевірки потрібної послідовності. Виконуваний файл датований 24.12 01:41, заголовок Authority — 01:39, але повну ідентичність його входів не встановлено. Очікування стосується candidate retarget і не перевіряє статус RearmPending після off/on; без окремого аналізу не класифікуємо його як дефект поточного production або тесту та не пов'язуємо з ігровим симптомом. Наявний запис canonical 66/66 не включає цей адресний запуск. Перед цим помилково викликано інший, legacy `runtime_native_adapter_harness` з аргументом `adaptive off`; він повернув `Unknown case`, що є помилкою вибору harness, а не результатом тесту. Для обох викликів timeout був 15 с, cleanup verified. Через заданий scope і відсутність зв'язку з індикатором новий аудит цього assertion або повторні прогони не розпочиналися.

Production-код, наявні тести, ASI і гру не змінювали й не запускали. Повідомлене спостереження збережено, першопричина не встановлена; жоден із результатів не підтверджує повної відсутності проблеми. Додаткові дії, runtime-докази чи погодження від користувача для закриття цього дослідження не потрібні.

**Висновок: причина повідомленого симптому не встановлена; дефект індикатора і його відсутність за доступними доказами не підтверджені.** Повідомлення користувача про неоновлення індикатора та візуально правильну камеру є важливим ігровим спостереженням, але без точного тексту/стану індикатора і моменту відносно завершення поточного та початку наступного діалогу неможливо визначити, чи суперечив він поточній семантиці. Візуально правильне кадрування саме по собі не доводить, що в цей момент застосовувалася саме політика Dialogue, а не нативна поведінка або Gameplay HorPlus. Це не скасовує спостереження користувача.

### Джерела та межі журналів

Файли з точними назвами `STALKER2CameraTweaks(20261224-134531).log` і `STALKER2CameraTweaksOverlay(20261224-134531).log` у перевірених доступних розташуваннях, зокрема директорії гри, не знайдені. Не можна припускати, що інші файли є їхніми копіями, або встановлювати їхню ідентичність за подібним часом.

Окремо прочитано наявні **неназвані копії сеансу** у `Stalker2/Binaries/Win64`: `STALKER2CameraTweaks.log`, SHA-256 `A424384DA64F56213CD85B9C60A4650223E7B56CC5D8DA4ABBEACD8409FFE4FA`, та `STALKER2CameraTweaksOverlay.log`, SHA-256 `B41E418D32D2BF61CCBA198626880244D22655CB6F037F1D4221D4FB74A5272A`. Обидва містять PID 18576, час 15:37–15:45, Diagnostics OFF; ідентифікатор ASI `D9E0A63DB98E3BAB7E682FCD5440D21F3F3929D7EB57A262930C1F6CD1F7513F` відповідає прийнятій збірці. Це доказ про прочитані файли, не доказ їх тотожності запитаним.

У runtime-журналі о 15:42:02.855 зафіксовано Active з Reduced, о 15:42:04.659 — `dialogue=0/Reduced`, о 15:42:07.363 — перехід до виходу зі збереженою Reduced. О 15:42:12.672 наступний вхід має Native за вимкненого модуля; о 15:42:16.180 зафіксовано `dialogue=1/Reduced`; о 15:42:18.332 — вихід Native; о 15:42:21.187 наступний вхід має Reduced. Це свідчення змін налаштування і зареєстрованих переходів, а не доказ реально намальованого статусу чи фактичних значень фінального FOV. Overlay-журнал фіксує видимість вікна, але не текст індикатора, семантичний snapshot або результат кожного перемальовування. Diagnostics OFF не надає тут детальних даних про armed, receiver та окремий Writer. Тому жоден із цих записів не встановлює першопричину повідомленого симптому.

### Поточна семантика і шлях до екрана

- У [Authority](../../src/plugin/lifecycle_authority_core.hpp#L2787) `Enabled=false` знімає armed і очищає підготовлене Dialogue-значення на scopes; повторне `Enabled=true` саме по собі не захоплює заново політику для вже активного episode. Вибір режиму та `Enabled` — різні речі: режим `Disabled` є політикою, а не вимкненням модуля. Нова прийнята активація має захопити актуальну політику. Це наявний контракт/поведінка, а не твердження, що будь-який незмінний індикатор у наступному діалозі правильний.
- [ReadOverlayLifecycle](../../src/plugin/lifecycle_authority_core.hpp#L771) бере фазу та captured policy зі scope останнього Writer; для Active/Exiting `activeDialogueCorrection = dialogueEnabled && dialogueCorrectionArmed`. Це відображення стану Authority, а не пряме вимірювання пікселів або кінцевого FOV. Відсутній scope дає Inactive. Залежність від останнього Writer — межа спостереження: при зміні receiver теоретично можливе відображення іншого scope; із наявних доказів не встановлено конкретної досяжної послідовності, яка спричинила цей симптом, тому це не оголошується дефектом чи підставою змінювати ownership.
- [ProjectDialoguePresentation](../../src/overlay/presentation/feature_presentation.cpp#L122) за справних hook/даних при `Enabled=false` показує Ready з поясненням про вимкнену корекцію. При `Enabled=true` і Inactive — Ready для вибраного режиму; Candidate — Starting; Active та armed — Active із **captured**, а не нововибраною policy; Active та disarmed — Ready з поясненням «Зміни почнуть діяти з наступного діалогу»; Exiting — Ending; RearmPending — Waiting. Відсутні факти/можливості мають окремі стани недоступності. Active означає активну політику, зокрема Native, а не обов’язково числову зміну FOV.
- Отже, вимкнення всередині Active відразу припиняє заявляти активну Dialogue-корекцію; повторне увімкнення в тому самому episode не повинно саме по собі показувати Active. Під час виходу можливий Ending, після завершення — Ready, після наступної валідної активації з armed — Active і нова captured policy. Поза діалогом off/on змінює відповідні пояснення Ready; наступний валідний episode має активувати вибрану policy. Якщо Active не з’явився і в наступному підтвердженому episode, це потребує окремої перевірки, а не пояснюється самою відкладеною дією налаштування.
- В [runtime](../../src/plugin/runtime.cpp#L9828) семантичний snapshot кожного читання отримує lifecycle безпосередньо під camera gate, потім долучає окремий опублікований camera snapshot. [PublishAuthorityCameraState](../../src/plugin/runtime.cpp#L7315) формує snapshot і за зміни семантики планує сповіщення після звільнення gate; прийнята зміна налаштування додатково викликає [NotifyOverlayCameraStatePublished](../../src/plugin/runtime.cpp#L9770) незалежно від відмінності camera snapshot. Прийнятий Setter і Writer публікують стан; відхилений/ігнорований Setter може не публікувати його одразу.
- [Composition](../../src/overlay/composition/composition_runtime.cpp#L2456) для видимого Overlay коалескує wake, передає запит UI-потоку; той позначає redraw і рендерить без frame clock або чекає його наступного тіку. При повторному відкритті потрібен новий рендер. [Renderer](../../src/overlay/presenter/renderer_runtime.cpp#L2283) читає семантику в кадрі; після зміни налаштування через сам Overlay повторно читає її в тому самому кадрі перед [проєкцією статусу](../../src/overlay/presenter/renderer_runtime.cpp#L2457). Успішний кодовий шлях не доводить, що конкретний wake, рендер чи відображення відбулися в сеансі.
- Diagnostics OFF/ON змінює обсяг діагностичних записів і спостережень, але в перевірених гілках не є умовою вибору `dialoguePhase`, `activeDialogueCorrection`, сповіщення про зміну налаштування чи проєкції індикатора. Окремої runtime-перевірки паритету саме намальованого індикатора тут немає; однакова поведінка реального UI з ON/OFF не доведена лише читанням коду.

### Тестові докази та подальший крок

**Уточнення користувача:** індикатор показував «очікую». Якщо йдеться про локалізований статус Dialogue **«Очікування»**, його відображає саме `RearmPending` із поясненням «Обробка діалогів знову стане доступною після відновлення камери», а не згаданий вище стан Ready. Це уточнення не встановлює, чи справді Authority залишалася в `RearmPending`, чи інтерфейс показав старий кадр, і як довго стан зберігався. У [діалоговому reducer](../../src/plugin/dialogue_boundary_transaction.hpp#L401) recovery може завершитися на підтвердженому зразку нативної цілі або скасуватися при зміні джерела; недостатній/недоступний цільовий зразок залишає очікування. [Ізольований recovery harness](../../tests/dialogue/recovery_rearm_harness.cpp#L23) перевіряє ці локальні рішення, але не доводить актуальність відображення після перемикання Enabled. У confirmed ordinary episode існує також окрема контекстна гілка Authority, тому механічно приписувати саме цей reducer події в грі не можна. Очікування під час фактичного відновлення може відповідати поточній семантиці; постійне очікування під час наступного реально активного діалогу потребувало б пояснення як можлива неактуальна проєкція, пропущене сповіщення або інший перехід Authority. У прочитаному Diagnostics OFF журналі немає достатніх фазових і UI-даних для вибору між ними.

**Подальше уточнення користувача:** «як коли, міг залишитись і в рамках діалогу». Отже, симптом спостерігався непослідовно й міг тривати під час діалогу; не можна зводити його лише до очікуваного Ready після вмикання. Сам по собі перебіг ігрового діалогу не доводить, який episode і scope у цей момент підтвердила Authority, тому першопричина залишається відкритою. Перевірені журнали фіксують кілька наступних переходів `Candidate → Active`, але не стан тексту в ці моменти, а тому не встановлюють ані коректність, ані дефект відображення.

**Надано шляхи до журналів:** користувач вказав поточні `STALKER2CameraTweaks.log` та `STALKER2CameraTweaksOverlay.log` у директорії гри. Повторно обчислені SHA-256 повністю збігаються з двома вже дослідженими файлами, наведеними вище; нових записів у цих файлах немає. Тому повторно вимагати файли з попередніми назвами немає підстав. Окремих доказів стану Authority і намальованого статусу в момент симптому в цих журналах немає. Для встановлення першопричини потрібне мінімальне зіставлення цих станів у момент прояву; спосіб збору ще не обрано і факт наступного запуску не вважається сам по собі достатнім доказом.

[Feature presentation harness](../../tests/overlay/feature_presentation_harness.cpp#L160) перевіряє окремі синтетичні snapshots: Inactive, Active, відсутню policy, Active без armed, RearmPending і Enabled OFF. [Camera correction gate harness](../../tests/plugin/camera_correction_gate_harness.cpp#L132) перевіряє disarm та повторне ввімкнення на рівні activation. [Runtime native adapter](../../tests/plugin/runtime_native_adapter_harness.cpp#L2698) перевіряє читання Active і зміну **режиму** через settings API з wake та збереженням captured policy, а також окремо EnableGate/epoch; це не тотожне повному ланцюгу Enabled OFF → ON → вихід → наступний episode → фактичний намальований статус. [Composition presenter harness](../../tests/overlay/composition_presenter_state_harness.cpp) перевіряє загальний механізм wake/coalescing, не конкретний екранний Dialogue-сценарій. PASS цих ізольованих перевірок не доводить відсутність помилки наскрізного відображення; їхня наявність і очікування самі по собі також не доводять дефект тестів.

Історична пропозиція подальшого зіставлення Authority, snapshot, wake та фактично намальованого статусу скасована рішенням користувача завершити обмежене дослідження без додаткових runtime-доказів. Наявні тести залишаються незмінними; процедура обґрунтування і погодження будь-яких майбутніх змін до них зберігається. На тому етапі тести повторно не запускалися, production-код, тести, ASI, гру, Git і статтю не змінено.

## Закриття задачі — рішення користувача

**Завершено.** Користувач підтвердив позитивне ігрове приймання основної функціональності з Diagnostics OFF та ON і доручив закрити план без додаткових досліджень, запусків тестів і гри. Це приймання ґрунтується на повідомлених ігрових спостереженнях та раніше зафіксованих матеріалах, а не на новому незалежному прогоні. Ідентифікація прийнятого ASI, докази збірки, незалежного рев’ю та T1–T8 збережені вище.

- **Залишковий індикатор Dialogue.** Непослідовне відображення «Очікування» під час діалогу після off/on залишається відомим непідтвердженим недоліком із невстановленою причиною; користувач визначив, що він не блокує реліз. Ні дефект індикатора, ні його відсутність не доведено; нові runtime-докази не вимагаються.
- **Відкладена перевірка тестової бази.** Під час адресного дослідження окремий `runtime_authority_cutover_harness adaptive off` повернув exit 1 на `setter with a changed native target must cancel the same scope's Candidate`, до перевірки потрібного сценарію індикатора. Причина FAIL і повна відповідність виконуваного файла всім актуальним входам не встановлені. Цей виклик не входив до зафіксованого canonical 66/66. Розглянути його під час майбутнього передрелізного аудиту всієї тестової бази; не класифікувати як дефект тесту або production без незалежних доказів. Помилковий виклик іншого legacy harness з `Unknown case` був помилкою вибору harness, а не тестовим результатом.
- **Межі перевірок.** Журнали не доводять повного числового порівняння всіх режимів чи фактично намальованого статусу. Офлайн-фікстури мають симульовані native входи/store; canonical NonGraphics не включав WARP, один hardlink subcase мав SKIP через Windows error 5. Незалежні результати та їхні конкретні межі залишаються в попередніх записах. Раніше прийнятий залишковий ризик контекстно нерозрізненних сторонніх Writer зберігається; давні причини нестабільних запусків та Overlay latency не вважаються встановленими лише завдяки цьому прийманню.

План закритий; незавершених дій для поточної задачі немає. Під час закриття production-код, тести, ASI, гру, Git, коміти та статтю не змінювали; нових перевірок і запусків не проводили.
