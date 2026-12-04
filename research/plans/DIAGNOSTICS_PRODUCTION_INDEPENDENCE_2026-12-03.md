# План ізоляції Diagnostics та перевірки production

## Актуальний затверджений напрям

### Відбір операційного журналу

Обсяг уточнено на всі журнали. Переглянуто runtime, конфігурацію, overlay composition/presenter і startup. Окрім camera events, за OFF повторювані успішні DComp root attachment/detachment, синхронізація геометрії та внутрішня передача input/cursor віднесені до ON. Видимість Overlay, початкова готовність, помилки та відмови залишаються операційними подіями. У PID 6752 `attached=0` відповідає штатному прихованню, а помилки зміни attachment обробляє окремий `Disable`.

Після ігрового приймання PID 6752 зміни обмежено публікацією журналу. За Diagnostics OFF внутрішні Candidate transitions, проміжні setter samples і ідентифікатори Writer не ставляться в операційну чергу. Входи та виходи активного Dialogue і recovery залишаються як семантичні події. Camera State публікується без змін, а його операційний запис не повторює Dialogue phases. За ON деталізація Candidate, samples та identity зберігається. Втрати черги, доступність hooks, зміни settings і помилки залишаються видимими.

Відхилення Authority за OFF записується один раз до наступного успішного callback. Native cutover fixture перевіряє цей випадок, відсутність Candidate та sample-спаму за OFF, доступність подробиць за ON, а також фізичні результати Dialogue. Canonical non-graphics suite — 64/64 PASS, focused production CTest — 13/13 PASS. Один hardlink-підвипадок пропущено, WARP не запускався. Production ASI 4.0.1 зібрано, в гру не встановлено.

### Ігрове приймання PID 6752

Користувач повідомив, що візуально все працювало як потрібно. Журнал підтверджує звичайний production ASI `EDBB0ED37B8E891641F72627F0CCCA1FB69D4F940F20F9286343C1E4DD0F6740`, Diagnostics OFF, Gameplay RuntimeCombine і успішне встановлення Writer post-store/post-helper, Cinematic consumers та Dialogue post-setter. Зафіксовано `Candidate → Active` і recovery для Dialogue Adaptive, Reduced та Disabled. При повному вимкненні Dialogue зафіксовано native pass-through з `prepared=0`, після перевірки модуль знову увімкнено. У журналі відсутнє повідомлення про втрату операційних записів. Native Dialogue mode і катсцени цим записом не підтверджені. Копію збережено в `build-artifacts/tests/dialogue-candidate-evidence/pid-6752.log`.

Зупинено ітеративну локалізацію Dialogue Zoom. Мета — спільна конфігурація native patches і функціонального шляху для Diagnostics OFF/ON. Existing production armer, camera effects, bounded optional observation, робота без журналу й захист від часткової відмови залишаються обов'язковими. Діагностичний збір та I/O залишаються умовними. Виконання охоплює production installer, native callbacks, Authority та наявні native і non-graphics regression suites. Збірку готувати після реалізації й перевірок. Жива еквівалентність потребує окремої перевірки, минулі fixture PASS її не встановлюють.

У production startup за обох режимів однаково резолвляться та встановлюються post-setter, Writer post-store/post-helper і Cinematic consumer hooks. Production armer і required hooks залишаються незалежними від Diagnostics. Дослідницькі capture controls створюються лише за ON, а відмова їх ініціалізації не знімає native consumer patches. Збір і публікація додаткових readback залишаються умовними та відділеними від функціонального коміту. Optional hook failure локальний для observer.

Перевірки: canonical non-graphics 64/64, окрема production cutover матриця 16/16 з фізичними camera effects у OFF/ON, CTest fault cases 3/3 з ізольованими збоями логу, worker і optional Writer hook. Один hardlink-підвипадок пропущено, WARP не запускався. Звичайний ASI зібрано, жива перевірка залишається необхідною. Ці тести не відтворюють попередній ігровий Dialogue Zoom counterexample.

### Аудит залишкових залежностей

У таблиці наведено production-групи викликів. Гілки `RUNTIME_LEGACY_LIFECYCLE_CHARACTERIZATION` та спеціальні discovery-профілі є окремими characterization шляхами і не входять до звичайного ASI. Повний машинний інвентар пошуку збережено локально в `build-artifacts/tests/diagnostics-callsite-inventory.txt`.

| Місце | Різниця OFF/ON і відповідальність | Функціональний вплив та перевірка |
| --- | --- | --- |
| [Конфігурація](../../src/config/config_repository.cpp) і [startup](../../src/plugin/runtime.cpp#L10170) | INI визначає extended tracing та його worker. | Налаштування камери однакові. Відмова diagnostic worker локальна, fault CTest. |
| [Резолвер Writer](../../src/plugin/runtime.cpp#L8836), [startup hooks](../../src/plugin/runtime.cpp#L10380) | Post-store, post-helper, post-setter і consumer patches резолвляться та встановлюються в обох режимах. | Єдина спроба встановлення після required hooks. Fault test і мутація, що повертає ON-only Writer install, виявлені. Окремі помилки resolver і native hook як і раніше призводять до локальної деградації observer. |
| [Production armer](../../src/plugin/runtime.cpp#L4425) | Загальний callback читає native facts і передає їх Authority. Extended capture обмежений ON. | Функціональний armer не залежить від прапора. Native і recovery fixtures пройшли. |
| [Dialogue Setter](../../src/plugin/runtime.cpp#L5720) | OFF та ON читають однакові source/receiver/FOV/target, ON додатково створює trace snapshot. | Один `ProcessNative` і спільна XMM1-підготовка. Перевірені режими Dialogue у cutover CTest. Різниця вихідного runtime-багу не відтворена fixture. |
| [Writer PRE/POST](../../src/plugin/runtime.cpp#L7610), [Writer port](../../src/plugin/lifecycle_authority_writer_port.hpp) | ON створює необов'язковий readback frame і обробляє POST. | Authority обирає FOV до readback; observation storage bounded та не утримує scope. Мутація, що скасовує OFF FOV, відхилена тестом фізичного запису. |
| [Authority](../../src/plugin/lifecycle_authority_core.hpp), [settings](../../src/plugin/runtime_settings.hpp) | ON може створювати optional readback records і публікувати корельовані telemetry witnesses. | Окремі IDs і storage, без функціонального revision і admission. Scope-pressure, capacity, settings, transitions і differential fixtures пройшли. |
| [Cinematic ENTER/EXIT](../../src/plugin/runtime.cpp#L4690), [consumer observers](../../src/plugin/runtime.cpp#L3997) | ON веде trace, capture control та correlative readback; callbacks встановлені в обох режимах. | Функціональна корекція проходить через Authority до кореляції. Збої capture controls не відкликають patches. Точна еквівалентність сторонніх native інструкцій у грі не встановлена. |
| [Overlay](../../src/overlay/composition/composition_runtime.cpp), [renderer](../../src/overlay/presenter/renderer_runtime.cpp) | ON вмикає обмежені повідомлення про discovery/refresh. | Основний owner, dispatch і settings спільні. Додаткові locks, wake і timing лишаються непрямими відмінностями, усунення всіх наслідків планування не доведено. |
| [Операційний журнал](../../src/plugin/runtime.cpp#L9767) та [queue](../../src/diagnostics/camera_state_writer_log.hpp) | Увімкнений завжди, ON має окремий деталізований worker. | Failure/open, formatting та переповнення ізольовані у перевірених fixtures. Втрати queue повідомляються. Повна доставка не гарантується bounded queue. |
| [Shutdown](../../src/plugin/runtime.cpp#L1300), [SafeMidHookEntry](../../src/plugin/runtime.cpp#L2113) | ON додатково закриває trace/capture. Усі hooks проходять спільне закриття та drain. | LastError відновлюється на callback boundary. Reset і fault fixtures пройшли. Винятки та зовнішні ресурси не дають математичної гарантії всіх розкладів. |

Мутації виконано на тимчасовому зміненому source і відновлено його з побайтової копії. ON-only `InstallOptionalWriterObservers` відхилився `runtime_authority_fault-log-open` через відсутність спроби OFF. Примусове повернення native Writer argument лише за OFF відхилилося цим самим тестом через фізичний FOV. Це демонструє чутливість до двох конкретних мутацій і не є доказом покриття всіх hooks або всіх можливих залежностей.

Після відновлення source повторено canonical non-graphics 64/64 та focused CTest 13/13, включно з трьома startup fault cases і OFF/ON cutover. Зібрано звичайний production ASI 4.0.1. Один hardlink subcase пропущено, WARP не запускався. Поведінка окремих observer patches на всіх реальних native paths і повна незалежність від thread scheduling залишаються межами offline-підтвердження.

## Звичайна збірка та межа optional readback

Ігровий PID 21028 завантажив звичайний ASI `6325618E5E419D485A078E4B8022251C5543C5A69F16A7DBDA21CE70450E920A` з Diagnostics OFF та Dialogue Adaptive. Ініціалізація Writer і Dialogue успішна. Журнал містить 93 candidate-captured, 89 setter-source-changed і три stationary-gameplay-writer. Записані setter input/start/target становлять 110,967°, `prepared=0`. Active не опубліковано, повідомлень про втрату черги немає. Лог лишається вибірковим і не встановлює походження відсутньої траєкторії. Зв'язок LastError зі збоєм не підтверджено. Копія — `build-artifacts/tests/dialogue-candidate-evidence/pid-21028.log`.

Операційний журнал працює незалежно від Diagnostics та повідомляє `CAMERA_OPERATION_LOG_DROPPED`, коли bounded queue втрачає записи через заповнення або конкуренцію. Повідомлення друкується worker-ом, а не camera callback. Перевірено переповнення черги та застосування Gameplay setting, а також появу повідомлення в production cutover fixture з Diagnostics OFF і ON. `test.cmd -NonGraphics` пройшов 64/64, один підвипадок пропущено, WARP не запускався. Звичайний ASI зібрано. Подальший audit функціонального паритету триває, оскільки початковий ігровий дефект і різницю optional patches ще не усунуто.

### Збереження native LastError

`SafeMidHookEntry` виконує native callbacks, серед яких є diagnostics ON-only. Виклики Win32 усередині callback можуть змінити last-error value потоку гри, а SafetyHook зберігає регістри й flags, але не це значення. Тест `evidence-exception-boundary` відтворив порушення до виправлення (`native hook must preserve LastError after callback`). Wrapper тепер зберігає та відновлює LastError для звичайного повернення, винятку та відмови admission. Це виправлення загальної межі native callback. Причинний зв'язок із відсутністю Dialogue Zoom не встановлено.

Після виправлення canonical non-graphics набір пройшов 64/64, включно з native adapter OFF/ON, один підвипадок пропущено, WARP не запускався. Звичайний production ASI зібрано. Повна незалежність функцій від Diagnostics залишається непідтвердженою, оскільки optional patches усе ще різняться за ON/OFF і початковий Dialogue Zoom не відтворено в тестах.

За останнім рішенням підготовка збірки йде через звичайний production-профіль. Порівняння окремих експериментальних ASI відкладено. Першопричину початкової ігрової втрати Dialogue Zoom за Diagnostics OFF ще не встановлено.

Два підтверджені дефекти Authority виправлено спільною зміною. Необов'язкові readback windows мають власне сховище фіксованої місткості всередині Authority. Вони більше не утримують scope, не витрачають ідентифікатори функціональних подій і не змінюють lifecycle revision. Резервування відбувається після коміту Writer, а native Observe та Close обходяться без виділення пам'яті й без копіювання Projection. Поточний корельований readback доступний для публікації Camera State. [Причинні шляхи та межі виправлення](../reports/DIAGNOSTIC_OBSERVATION_AUTHORITY_BOUNDARY_2026-12-03.md)

Production ASI зібрано. `test.cmd -NonGraphics` повернув 0, пройшли 64/64 запусків, зокрема 121 assertion у Lifecycle Authority та 232 ізольовані native-adapter процеси для OFF/ON. Один підвипадок пропущено, WARP не запускався.

### Ігровий запис PID 22564

Обидва журнали ідентифікують звичайний ASI `6BEA45D5E00E31D19641EF396849B4F5BEE1EA143D4C68B47CBFA7CEAEA11E70` та один ігровий образ `2BD3F115B959A8EEE7E5C4B42B0142DD0025BD437E1014F92DFC60B9AFEE5479`. Основний журнал містить окремий PID 24872 із записами запуску. PID 22564 запущено з Diagnostics OFF, Dialogue Adaptive та Gameplay RuntimeCombine. Required Writer і Dialogue setter встановились.

PID-журнал містить 97 операційних записів `CAMERA_STATE_COMMITTED`. Після початкового `Inactive` о 14:04:01 з 14:04:44.981 по 14:04:46.035 опубліковано 48 пар `Candidate → Inactive`. Усі записи показують `generation=0` та `coordinator=Gameplay`, жоден не показує `Active`. Це проєкція scope останнього Writer. Вона показує повторні скидання або зміну спостережуваного scope до видимої активації. Журнал не містить джерела, причин рішення setter/Writer чи значень FOV, тож точну гілку скидання, фізичну корекцію та візуальний результат цього проходу за ним встановити неможливо.

### Розмежування setter, Writer та проєкції

### Ретроспектива робочого Dialogue Zoom

У `9e8ebdc` (v1.0.0) основний callback читав поточний sample з XMM6, callback source з RSI і ціль з RSI+0x2c, а під час активної корекції змінював XMM1 до нативного Setter. У `54212ee` (v3.2.2) ті самі факти передавалися в `ProcessDialogueBoundary`; Candidate та його source/target tracker уже існували. Діагностичне спостереження recovery у цій версії не було передумовою виклику reducer. У `658ec36` (v4.0.0) з'явилися Authority, source-scoped receiver binding і post-setter hook. `f4b6bc6` (v4.0.1) змінив recovery і перевірку меж патча. Поточний порт додатково захоплює receiver з RCX та native start із RSI+0x30. Перенесення підтвердженої функціональної операції в тіло post-setter callback за цим порівнянням не встановлено.

Post-setter resolver вимагає `CALL [RAX+608h]` і наступний `UCOMISS XMM6,[RSI+0x2c]`. У Windows x64 stub SafetyHook зберігає GPR, RFLAGS і XMM0–XMM15 та відновлює їх перед переходом у trampoline. Це статичний контракт збереження, а не доказ еквівалентності фактичного native control flow. Місце relocated CALL та його return address, другий patch після CALL і розміщення trampoline залишаються конкретними машинними відмінностями ON/OFF. У PID 14676 спостерігався `DialogueLifecycleObserved` і перетворення Writer 91,0011° → 127,667°, але збережене зведення не містить повної послідовності Setter та машинного control flow. PID 12112 показав інші вхідні значення при OFF, а вибірковий журнал не охоплював усі setter callbacks. Тому причину залежності встановити з цих даних неможливо. Порівнювати різні сеанси як один контрольований машинний експеримент не можна.

- Звичайний setter створює Candidate з допустимого FOV та читабельної нативної цілі. Повторний setter із тим самим callback source та семантично тією самою ціллю (допуск 1°) переходить в `Active` після накопиченого спуску понад 0,01°. Tracker скасовує Candidate при зміні джерела або цілі, розвороті понад 0,01°, трьох стабільних семплах або непридатному семплі. Reducer також скидає Candidate при недійсному input/target, exclusion чи виході з Gameplay. Setter scope походить із RCX, адреса callback source — з RSI. [Reducer](../../src/plugin/dialogue_boundary_transaction.hpp) · [Tracker](../../src/dialogue/dialogue_state.cpp)
- Writer зв'язує scope і receiver із RSI, а output — із RBX. Writer може завершити Candidate за незалежним Gameplay або terminal evidence, при заміні source, інвалідації provider, а також коли його FOV і Candidate (включно з target) збігаються з поточним Gameplay baseline у межах 0,02°. Для останньої гілки додатково потрібні валідна прив'язка Candidate до receiver/epoch/generation і відповідність aspect. Інший Writer може просто перемкнути проєкцію на свій scope без зміни попереднього Candidate. [Writer](../../src/plugin/lifecycle_authority_core.hpp)
- У post-Cinematic контексті `ENTER` відкликає Dialogue і provider claims, а recovery може передати підтверджену arming trajectory в `Active`. Нативний provider setter має окремий допуск через завершену recovery, підтверджений join та довірений Gameplay baseline. Shutdown очищає scopes. У записі PID 22564 немає переходу покоління, який пояснював би повторювані пари через ці Cinematic шляхи. [Native Cinematic port](../../src/plugin/lifecycle_authority_cinematic_port.hpp)
- Збережене зведення PID 14676 показує Adaptive на тому самому receiver до й після звичайного діалогу. Воно підтверджує успішну корекцію з Diagnostics ON, але не містить симетричного набору фактів OFF. Наявні журнали не визначають точну відмінність ON/OFF на Candidate admission.

У звичайний операційний журнал додано `DIALOGUE_LIFECYCLE` із межею (`setter` або `writer`), причиною переходу, scope, receiver, source, output, thread, revision, FOV та нативною ціллю на setter. `CAMERA_STATE_COMMITTED` відтепер фіксує writer scope/receiver/output навіть при зміні лише ідентичності проєкції. Записи проходять через наявну bounded queue й не змінюють рішення Authority. Для нового причинного запису достатньо одного проходу проблемного діалогу на звичайному ASI з OFF. Правила активації залишено як є до конкретного контрприкладу.

`test.cmd -NonGraphics` пройшов 64/64 запусків, зокрема 232 native-adapter процеси для OFF/ON. Тест зі справжнім setter trampoline перевіряє окремі причини `native-target-changed`, `stationary-gameplay-writer` і `native-fov-descent` у звичайному журналі. Він перевіряє розрізнення цих шляхів і не є відтворенням невстановленої ігрової причини. Вихідні журнали PID 22564 та 24872 збережено в локальному `build-artifacts/tests/dialogue-candidate-evidence/` перед наступним запуском гри.

### Ігровий запис PID 20804 з перемиканням Dialogue

Новий PID 12112 із ASI `39DD6575E73FD8EE232D30E7C1EBB520CC381961936244DD14CEF8055E060266`, Diagnostics OFF, показав 159 setter transitions з input/start/target 110,967°, 80 створень Candidate та 79 скасувань через інший source. Один Writer скасував Candidate на Gameplay baseline. Записів `setter-sample` або `authority-rejected` немає. Номери queue records ідуть послідовно, але це не підтверджує відсутність пропусків перед enqueue чи відкинутих queue entries, бо sequence призначається лише успішним записам. Однакові input і target на callback без зміни стану теж не потрапляють у журнал. Результат не визначає, чи взагалі потрібна траєкторія дійшла до hook. Копія журналу `build-artifacts/tests/dialogue-candidate-evidence/pid-12112.log`.

Поточний `DIALOGUE_LIFECYCLE` у записі PID 20804 охоплює лише успішно прийняті setter callbacks, які змінили фазу. Тому сталі або відхилені семпли та виклики, що завершилися до Authority, не представлені. Значення 110,967° характеризують саме записані transitions і не доводять відсутність інших входів.

Required hook стоїть безпосередньо перед `CALL [RAX+608h]`. Adapter читає receiver з RCX, source з RSI, компонент з RSI−0x28, target з RSI+0x2c, start з RSI+0x30, поточний семпл з XMM6 і вихідний аргумент XMM1. Допуск включає callback admission, correction gate, stopping, перевірку receiver/vtable та цілі, перевірки event і source в Authority. За ON додатковий hook стоїть на наступній інструкції `UCOMISS XMM6,[RSI+2Ch]`, після повернення setter. Його resolver і patch spans валідуються, а native fixture виконує primary CALL з optional post-setter і без нього. Вона перевіряє продовження та гілку порівняння на модельованих даних, але не доводить еквівалентність усіх регістрів, flags і подальшого native control flow в грі. Причинний зв'язок між optional patch та симптомом не встановлено.

Звичайний операційний журнал розширено для callback, у якому target і XMM6 розходяться, а також відхилень Authority та невдалої валідації receiver/target. Він зберігає native start, target і XMM6. Ранні виходи до захоплення контексту не входять у цю поверхню. Queue є bounded і може пропускати записи. Конкретна причина втрати зуму залишається відкритою.

Звичайний ASI `CAD8FC5DA031F6CB55B67FD22F0BDEE8A455F7517CC4958A613705699BD34F26`, Diagnostics OFF впродовж проходу. О 14:29:13 runtime застосував `Dialogue.Enabled=false` та зберіг зміну (рядки 372–373). О 14:29:27 відновив `true` (718–719). До вимкнення було 87 Candidate, з яких 85 скасував інший setter source та 2 — stationary Gameplay Writer. За вимкненої корекції відповідні числа 86, 84 та 2. Усі ці переходи відбулися в одному scope `0x24ad93ed9c0`, на тому самому потоці та generation 0. Writer output object лишався `0x24921c99cf0`.

В усіх зафіксованих setter-переходах input, native target і переданий аргумент становлять 110,967°, `prepared=0`. Записані Writer-скасування підготували ту саму Gameplay-корекцію 110,967° → 142,049° в обох положеннях Dialogue. Жодної опублікованої фази Active. Це встановлює механізм повторів саме на одному scope й пояснює відсутність різниці після вимкнення: в обох положеннях мод не підготував Dialogue-корекцію. Поки невідомо, чому в цьому проході зафіксовані setter-переходи не отримали нативної цілі наближення. Саме чергування setter source не доводить втрату справжньої траєкторії зі спуском. Успішний PID 14676 за ON мав інший Writer input (91,0011°) після допуску Dialogue. Точний зв'язок між цими різними входами та Diagnostics залишається невстановленим. Вихідний журнал збережено локально як `build-artifacts/tests/dialogue-candidate-evidence/pid-20804.log`.

Статус 3 грудня 2026 року. Аудит прийнято. Три відмови ізольовано, операційний журнал і focused матриця пройшли перевірки. Ігровий Dialogue Zoom лишається відкритим. База порівняння — релізний v4.0.1 (`f4b6bc6`). [Аудит](../reports/DIAGNOSTICS_PRODUCTION_INDEPENDENCE_AUDIT_2026-12-03.md)

## Історичні пункти й критерії до зміни пріоритету

Таблиця нижче зберігає початковий обсяг для історії. Діють критерії з розділу «Актуальний затверджений напрям».

| Пункт | Обсяг | Критерій закриття |
| --- | --- | --- |
| Ігровий Dialogue Zoom | Зберегти точний релізний ASI і наявні докази. Паралельно локалізувати спільний шлях втрати зуму, включно з відсутнім callback, відмовою admission та перезаписом корекції. | Встановлена причина на production-послідовності, чутлива регресія і підтвердження виправлення. Для ігрового прояву зіставити той самий сценарій та конфігурацію до й після. |
| Ізоляція | Недоступний log sink, відмова або виняток optional hook, помилка форматування worker. Перевірити аналогічні межі інших компонентів. Зберегти функціональний production armer. | Відмови залишають required capability та фізичні ефекти працездатними. Тест підтверджує і саму відмову, і незалежне продовження функції. |
| Операційний журнал | Після commit записувати істотні налаштування, зміну capability, lifecycle/recovery та обмежені причини відмов. | Працює за OFF, повтори обмежені, запис не бере участі в рішенні, а форматування/I/O не подовжує утримання gate. Виміряти витрати на camera callback і перевірити виняток, відсутній sink та backlog. |
| Якість тестів | Використати наявні production cutover fixture, comparator, generator і mutation testing. | OFF/ON та ON із недоступним observer мають збігатися **і** окремо задовольняти незалежні очікування для lifecycle, регістрів, фізичних writes та committed settings. Цільові мутації дають RED. |

## Історичний порядок попереднього дослідження

Наведені нижче кроки збережено як історію. Активний обсяг визначено у розділі «Актуальний затверджений напрям». Повторне встановлення симптома та паралельна локалізація Dialogue Zoom не входять до поточної задачі.

1. Відтворити підтверджені fault paths у production fixture до правок. Спочатку isolated log open та worker formatting, потім optional install/rollback у тому самому механізмі, яким ініціалізується required path. Для кожного тесту зафіксувати конкретний сигнал відмови, а не загальний ненульовий код.
2. Паралельно звірити ідентичність v4.0.1 і логи гри. Перший контрольний ігровий прохід на базовому артефакті прив'язати до вікна прояву. Окремо перевірити співіснування з другим camera модом. Не трактувати PASS ізоляції як виправлення Dialogue.
3. Локалізувати відмови на наявних межах. Зберегти required armer та commit усіх required hooks перед optional install. Витрати I/O та форматування вивести з критичного camera callback path. Загальна перевірка охоплює взаємодії з Overlay, INI, input і teardown. Новий універсальний шар не потрібен.
4. Розширити наявний comparator. Використати незалежні очікувані policy values, ownership, aspect/readback і фізичні effects. Adaptive перевіряти з Gameplay FOV, відмінним від 90°, із чіткою очікуваною різницею від нативного виходу. Legacy лишається історичним/диференційним джерелом. Звітувати окремо про legacy, production component, production integration і live.
5. Перевірити чутливість тестів чотирма мутаціями: пропущена FOV корекція, FOV залежить від Diagnostics, optional failure відкликає required capability, пропущене функціональне оновлення стану. Після відновлення коду повторити production матрицю та canonical non-graphics suite. Сумісність і візуальні результати перевірити окремими живими проходами.

Гру, релізний ZIP і версію не змінювати на етапі відтворення. Запуски fixture мають зовнішнє обмеження часу й перевірку завершення процесів.

## Результат першого відтворення

Зібрано `runtime_authority_cutover_harness` зі звичайною production-гілкою. Два fault probes виконано окремими процесами через `Invoke-TestProcessTree` з лімітом 8 секунд.

| Запуск | Результат на v4.0.1 |
| --- | --- |
| `fault-log-open` | RED. У власному каталозі копії fixture файл журналу заблоковано каталогом з однойменною назвою. Production `Initialize` повернув `ERROR_OPEN_FAILED`, а fixture — 85. |
| `fault-worker-format` | RED. У діагностичну чергу додано запис і відмовлено в алокації під час фактичного drain. `std::terminate` перехоплено тестовим exit handler, код 86. |
| `off` і `on` | PASS для наявного production cutover сценарію. |

Усі процеси завершені без таймаутів. Scratch-каталог — `build-artifacts/tests/diagnostics-fault-c7ec71d0`. Для повтору `fault-log-open` потрібні копія fixture в окремій папці, каталог `STALKER2CameraTweaks.log` та INI з вимкненими Overlay і Diagnostics. Другий probe запускається окремим процесом, оскільки очікуваний дефект завершує процес.

## Ізоляція відмов

- Optional install відтворено на фактичному `Initialize`. Fixture підставляє лише адреси контрольованого машинного Writer і виняток створення post-store hook. RED мав код 87. Після винятку required Writer і recovery capability були відкликані навіть за успішного повернення з `Initialize`.
- Required camera hooks тепер встановлюються перед optional probes. Для місць, які треба декодувати до патча, startup зберігає результат резолвера й перевіряє фактичні spans перед пізнішим встановленням. Production armer лишається частиною потрібного Cinematic/provider шляху.
- Відмова main logger тепер локальна. Worker перехоплює помилку форматування, публікує недоступність спостереження та повертає код відмови без завершення процесу.
- Усі три fault probes — GREEN. Кожен перевіряє `Initialize`, required Writer і Gameplay recovery capability. Реальний SafetyHook trampoline та нативний `MOVSS` записали **126,8699°** при вхідних **90°**. Worker fault ін’єктується після startup і до виконання цього Writer. Звичайний cutover OFF/ON також пройшов. Усі п’ять процесів завершено без таймаутів. У тестовому образі справжні ігрові адреси Cinematic і Dialogue відсутні, тому startup fault probes підтверджують фізичний ефект саме Writer.
- Canonical `test.cmd -NonGraphics` — **64/64 PASS**, один hardlink-підвипадок пропущено, WARP поза прогоном. Native adapter виконав 232 окремі запуски. Журнал — `build-artifacts/cm/test-suite/diagnostics-isolation-nongraphics.log`. Production-ціль `STALKER2CameraTweaks` також зібрано в ізольованому CMake tree, без встановлення в гру. Завершення дерев процесів перевірено.

## Dialogue Zoom та решта перевірок

Встановлений у грі ASI збігається з релізним ZIP за SHA-256. Його збережено для порівняння. Нового запису з прив’язкою до вікна прояву немає. У наявних PID 22760 та 6428 паралельно стартував Slop yCam. Присутність другого мода не встановлює причину. Локалізація чекає релевантних callback facts на базовому артефакті.

## Операційний журнал і перевірка чутливості

Production публікує короткий запис після зміни камери, налаштувань, recovery або результату aspect write. Запис береться з committed state. Callback додає компактний запис у bounded queue через try-lock. Форматування та I/O виконує наявний hotkey worker. Незмінний стан дедуплікується. Інсталяція компонентів та persistence мають власні записи. Прапор Diagnostics керує покадровими даними окремо.

У постійний CTest набір включено три startup fault probes. Ізольована копія fixture отримує власні лог та INI, runner перевіряє cleanup. Порівняльні запуски використовують production Authority і кожен окремо перевіряє незалежний результат. Для звичайного Dialogue із baseline 110° setter має підготувати 90° в Adaptive, 100,15589° в Reduced, 110° в Disabled і залишити 70° із вимкненим модулем. Це перевірка аргументу production callback та committed state, без твердження про ігровий запис чи показаний кадр.

Чотири тимчасові мутації production-шляхів перевірено в окремих процесах cutover fixture. Для кожної зміни записано точну причину RED.

| Мутація | Сигнал |
| --- | --- |
| Пропущено підготовку FOV у setter | Adaptive впав на очікуваному аргументі. |
| Підготовка аргументу залежить від Diagnostics | OFF впав на значенні, ON пройшов із 90°. |
| Optional install exception відкликає required Writer | Startup fault probe повернув 87 і зафіксував втрату Writer. |
| Пропущено коміт політики Dialogue | Перевірка readback setting впала до створення діалогу. |

Результати мутацій у `build-artifacts/tests/parity-mutations-41674426/results.log`. Вихідний файл відновлено після прогону й звірено за SHA-256.

### Межі production-матриці

- Focused CTest — **13/13 PASS**. Окремі OFF/ON запуски зіставили нормалізовані виходи восьми сценаріїв. Чотири пройшли звичайний Dialogue з різними політиками; три перевірили три режими Gameplay; один підтвердив підготовлений ENTER для NativeHorPlus. Наявна cutover-пара додатково перевіряє GameplayHorPlus, provider Reduced, recovery та Writer trampoline. Окремі production assertions перевіряють коректність аргументів, settings і lifecycle, а RuntimeCombine перевіряє фізичний aspect readback.
- Фінальний canonical `test.cmd -NonGraphics` — **64/64 PASS**, один hardlink-підвипадок пропущено, WARP поза прогоном. Журнал — `build-artifacts/cm/test-suite/diagnostics-parity-nongraphics.log`. Завершення дерев процесів підтверджено.
- Сто повторів однакового committed state не створили потоку дубльованих записів. При заповненні операційної черги camera setting змінився і повернувся в committed readback, а черга зафіксувала відкидання запису. Перевірено, що камері не потрібно чекати форматування чи I/O. Повну вартість callback і ігровий frame pacing окремо не вимірювали.
- Нову production ASI зібрано в ізольованому дереві. У гру її не встановлювали. У focused-фікстурах Cinematic і Dialogue мають докази підготовлених аргументів і стану. Фізичний store через trampoline у startup fault probes належить Writer.
- Контроль Dialogue на встановленому v4.0.1 потребує одного проходу без Slop yCam, Diagnostics ON, Dialogue Adaptive, ігровий FOV 110°, звичайний діалог із Gameplay. Відсутність setter у відтвореному вікні та відмова Authority при наявному setter мають різні наступні кроки. Очікування проходу не блокує офлайн-ізоляцію та comparator.

### Ігровий запис PID 14676

3 грудня, 13:08–13:12. Завантажено релізний v4.0.1, Diagnostics ON, Dialogue Adaptive, Gameplay RuntimeCombine. У `STALKER2CameraTweaks.log` (SHA-256 `f0b0966438a841f7ceb53cf3d01624998221505ed71e96fc58cf24cf919a72e9`) встановлення Dialogue hook підтверджене на рядку 34. Одноразовий performance summary на рядку 109 передував першому Writer, тому його нуль не описує сам діалог.

На тому самому receiver підтверджено Gameplay **110,967° → 142,049°** (рядок 223), `DialogueLifecycleObserved` під час входу (283), діалоговий Writer input **91,0011°** і **127,667°** після store та helper (334–364), потім повернення до Gameplay **142,049°** (429). Стабільне значення на вході Writer узгоджується з Adaptive для FOV близько 111°. Загалом 3 324 корельованих транзакції, 922 з `DialogueLifecycleObserved`, 0 readback mismatches і 0 queue drops (436). Це підтверджує роботу корекції на спостереженій межі Writer у цьому проході. Враження гравця та кінцевий показаний кадр залишаються окремими доказами.

Slop yCam також завантажився в PID 14676, а його окремий журнал зафіксував прив’язку до камери гравця. Цей прохід показує співіснування з працюючим FOV на Writer, але не є контролем без Slop yCam чи з Diagnostics OFF. Причина початкової втрати зуму лишається відкритою.

### Порівняння релізного шляху Dialogue з поточним кодом

Вихідна ігрова поведінка за повідомленням гравця: OFF не дає зуму, ON дає. PID 14676 додатково підтверджує застосування Adaptive та корельований FOV у конфігурації ON. Додаткове ручне підтвердження цієї поведінки не входить до поточного кроку.

| Межа | Що встановлено |
| --- | --- |
| Required install | Реліз установлює primary Dialogue `CALL [RAX+608h]`, Writer і production armer за OFF та ON. Ігровий OFF PID 6428 підтверджує успішне встановлення primary hook. ON додає post-setter, post-store, post-helper та cinematic consumer patches. Релізний інсталятор готує деякі optional hooks до завершення required install, поточний код дає пріоритет required spans. [Інсталятор Dialogue](../../src/plugin/runtime.cpp#L6005) |
| Setter та armer | Setter передає validated receiver, callback source, component, thread, native start/target і XMM6 до Authority та змінює XMM1 за її дозволом. Окремий return observer зчитує результат і доповнює bounded capture за наявності активного запису. Він не створює Candidate або Active і не передає readback до Authority. Production armer викликає Arm/Armer до розгалуження діагностичної обробки. [Setter](../../src/plugin/runtime.cpp#L5660) · [Return observer](../../src/plugin/runtime.cpp#L4265) · [Armer](../../src/plugin/runtime.cpp#L4410) |
| Writer, provenance й admission | Writer port формує facts із source/output/thread, raw FOV, aspect/flags та viewport. Наступність і допустимість Gameplay визначає Authority з committed scope. Поля policy/epoch, підготовлені під ON у runtime Writer, цей порт не копіює в функціональні facts. [Runtime Writer](../../src/plugin/runtime.cpp#L7510) · [Склад facts у порту](../../src/plugin/lifecycle_authority_writer_port.hpp#L40) · [Admission](../../src/plugin/lifecycle_authority_core.hpp#L2103) |
| Побічні ефекти readback | ON додає коміти observation/closure, оновлення revision, read-only Camera State і сповіщення Overlay. Корельований post-store/post-helper результат має власний provenance. Шлях setter, admission та рішення Writer не використовують ці readbacks для дозволу корекції. Може змінитися час і порядок зовнішніх callbacks через додаткові hooks та публікації. Конкретну послідовність, що спричиняє OFF-збій, не встановлено. [Readback publication](../../src/plugin/runtime.cpp#L6472) · [Коміт observation](../../src/plugin/lifecycle_authority_core.hpp#L854) |

Поточні зміни ізолюють відмови журналу й observer install та змінюють порядок їх підключення. Production Authority, Dialogue port, Writer port і Dialogue boundary transaction збігаються з `f4b6bc6`. Успішне встановлення required hooks у відомому OFF запуску не дає прив’язати його симптом до вже виправленого rollback. Початковий дефект не має підтвердженого виправлення.

Розширено production fixture: реальний SafetyHook trampoline переносить `CALL [RAX+608h]`; контрольований native setter записує XMM1 у receiver, Writer викликається між setter samples. Return observer встановлюється лише за ON. Попередня версія fixture обходила реколокацію та нативний запис через прямий виклик із готовим контекстом. Парні запуски для початкової версії цього native fixture дали **4/4** на runtime з `f4b6bc6` і **4/4** на поточному runtime. Логи під `build-artifacts/tests/dialogue-release-replay-de9b7df8`. Fixture задає native receiver, vtable і послідовність викликів, тому не може підтвердити фактичне проходження тих самих меж у рушії. Це розширення покриття, а не червона регресія початкового збою.

Фінальна fixture на поточному runtime додала точну послідовність `UCOMISS → JNE → JNP` і production resolver для return patch. Вона перевіряє результат нативного розгалуження і запис setter в обох режимах. Focused CTest **13/13 PASS**, завершення процесів перевірено. Production-файли після тимчасового порівняння відновлено з перевіркою хешів. Нових функціональних змін, ASI для гри чи запиту на повторне ручне відтворення цей крок не додає.

Окремо виконано [декомпозицію механізмів Diagnostics](../reports/DIALOGUE_DIAGNOSTICS_MECHANISM_ISOLATION_2026-12-03.md). Знайдено непряму залежність scope admission від pending readback та шлях, на якому виняток optional closure може перервати наступний Writer. Обидва висновки статичні й самі собою не пояснюють спостережений напрямок OFF/ON. У звіті визначено порядок ізоляції патчів, callback bodies, observation commits, публікації та Overlay wake. Ізоляційні варіанти ще не збиралися.

### Агрегація повторів у всіх журналах — у роботі

Погоджена область: спільна агрегація послідовних ідентичних змістовних записів для основного журналу та окремого журналу Overlay, за Diagnostics OFF і ON, без зміни функціональних шляхів. Серії мають зберігати перший і останній час, кількість та необхідні ідентифікатори, публікуватися під час тривалої роботи і завершуватися при штатному shutdown.

Перевірено поточні межі: основний журнал використовує `NativeLogSink` і `NativeLogFile`, окремий журнал Overlay — безпосередньо `NativeLogFile`; Camera State перед записом додатково проходить через власну чергу та коалесцер із діапазонами ідентифікаторів. Записи обох файлів зараз синхронні, а `NativeLogFile` також відповідає за безпечне відкриття та обмеження розміру. Тому механічна агрегація форматованих рядків або зміна лише одного sink не задовольнить контракт. Потрібно окремо визначити неблокувальну передачу записів, обмеження черги, періодичне завершення серій і коректне завершення worker без втрати кореляції. Реалізацію, перевірки та збірку ще не виконано.

#### Проміжна реалізація та виявлене обмеження

Спільна політика точного порівняння, накопичення кількості та часових міток, інкрементальної публікації й завершення серії підключена до двох журналів. Наявний coalescer Camera State не змінено. Контрольний non-graphics набір: 64/64 PASS, один hardlink-підвипадок пропущено, WARP не входив; `log_repetition=PASS`. Компіляція production ASI та публікація в корінь репозиторію завершилися успішно, але після цього supervisor зупинив процес, який очікував закриття вікна; очищення дерева підтверджено.

**Критерій ізоляції ще не виконано:** періодична публікація зараз виконує синхронний запис через `g_logger->flush()` у HotkeyLoop, а також у потоці власника Overlay. Повільний файловий запис може затримати гарячі клавіші або Overlay; спільна mutex sink додатково може затримати інший потік логування. Тому зібраний ASI не слід вважати завершеним результатом і встановлювати в гру. Потрібно перенести публікацію поза ці функціональні потоки та перевірити відмови, обмеження черги, порядок і штатне завершення; після цього повторити регресії та збірку. Поточні PASS не доводять цей критерій.

#### Уточнення асинхронної межі — дослідження в роботі

Перевірка вихідного коду показала, що одного перенесення періодичного `flush()` недостатньо. `LogImmediate` спочатку форматує повідомлення в `std::ostringstream` у потоці виклику; `CameraCorrectionGate` лише відкладає дію до звільнення gate, але виконує її в тому самому потоці. Основний `NativeLogSink` утримує mutex під час форматування й `WriteFile`, а Overlay використовує окремий mutex навколо синхронного запису. Таким чином обидві межі потребують неблокувального передавання роботи, а не лише зміни місця `flush()`.

Наявний `spdlog::thread_pool` сам по собі не відповідає повному контракту: його enqueue бере mutex, аргументи runtime вже перетворюються на текст до enqueue, а деструктор надсилає terminate через блокувальну чергу й необмежено виконує `join()`. Нову поведінку ще не реалізовано. Попередній ASI залишається неприйнятним для встановлення. Потрібні обмежена неблокувальна передача з безпечним часом життя аргументів, видимі лічильники втрат та окреме обмежене завершення працівника, після чого fault-injection і повний повтор перевірок.

#### Реалізована неблокувальна передача журналів

Попереднє застереження про синхронний `flush()` у HotkeyLoop та потоці Overlay усунуто: ці періодичні виклики прибрано. Основний журнал і окремий журнал Overlay використовують власні worker і ту саму політику `LogRepetition`; файли залишилися окремими. Форматування, агрегація, відкриття й запис файлу виконуються worker. Потік виклику передає копію повідомлення через обмежену чергу (1024 записи, до 16384 байтів payload), використовуючи `try_lock`; worker не утримує цей mutex під час форматування або I/O. Локальне формування вихідного повідомлення збережено. Переповнення й конкуренція відображаються через `LOG_RECORDS_DROPPED`, а відмова відкриття чи запису — через повідомлення Windows debug output. На диску, який недоступний або не повертає запис, файл не може гарантувати доставку повідомлення про власну відмову.

Worker періодично публікує серії, зберігаючи час, загальний лічильник і кількість нових повторів. Порядок успішно прийнятих записів та межу втрат збережено; дані Camera State залишили свій окремий coalescer та ідентифікатори. Штатне завершення надсилає worker сигнал без очікування диска; якщо I/O завис, worker утримує власний стан і файл до свого завершення. Overlay застосовує аналогічне завершення при закритті свого журналу.

Перевірка остаточного коду: `build-artifacts/tests/async-log-release-suite.log` — canonical non-graphics **64/64 PASS**, один hardlink-підвипадок пропущено, WARP не запускався. `async_log_blocked_write_overflow_and_failure=PASS` перевіряє заблокований запис, неблокувальну передачу та завершення logger, переповнення з повідомленням про втрати і відмову запису. Наявні adapter-перевірки Diagnostics OFF/ON пройшли; вони не є ігровою перевіркою з реально уповільненим диском. Process-tree cleanup підтверджено. Звичайний production `STALKER2CameraTweaks.asi` зібрано, FileVersion 4.0.1.0 / ProductVersion 4.0.1; у гру його не встановлювали. Злиття файлів журналів залишається наступним окремим етапом.

### Життєвий цикл журналів і компактність — дослідження триває

Підтверджено: `NativeLogSink` основного і Overlay-журналів використовує `NativeLogFile`, а Startup-журнал безпосередньо використовує `OpenProcessLogFile`; усі три можуть створити відповідний `.PID.log` при sharing violation. Наявний `NativeFile::Open` відкриває файл з ексклюзивним записом і обрізає його, тому не забезпечує ані спільний запис пов'язаних процесів, ані append після завершення попереднього процесу.

Архівний звіт `ASI_UPDATE_RUNTIME_FAILURE_ANALYSIS_2026-11-16.md` підтверджує перекриття PID 20020 та 25220, але не містить доказу причинного зв'язку цих запусків, батьків процесів або restart token. Локальний `Stalker2.exe` (SHA-256 ADD5CADD387863AE6AED4F194A40F26637C53FB0D3C914309E68347B8851D30C) є BootstrapPackagedGame, містить CreateProcessW, WaitForSingleObject та GetExitCodeProcess; це не встановлює, хто ініціює повторний запуск після аварії і чи зберігається ідентичність launcher. Читання Windows process event logs поточними правами відхилено. Не встановлено маркер, що відрізняє ручний новий запуск від автоматичного перезапуску після аварії. PID, сам факт аварії, загальний батьківський Steam та інтервал часу не є достатніми. За відсутності перевіреного маркера розрізнення перезапис і append можуть мати однакові спостереження при протилежних правильних результатах; змінювати ownership файлів на цій підставі небезпечно. Життєвий цикл і усунення PID-файлів лишаються незавершеними.

Окремо реалізовано дозволені зміни компактності: незмінний periodic Camera State summary не виводиться повторно; загальний агрегатор публікує довгі серії раз на 10 секунд замість щосекунди та виводить читаємий UTC час замість Unix milliseconds. Значення й ідентифікатори порівнюються точно. Canonical non-graphics: 64/64 PASS, один hardlink-підвипадок пропущено, WARP не запускався, process-tree cleanup verified; `build-artifacts/tests/log-compact-partial-suite.log`. Це частковий результат попередньої задачі компактності: повноцінна оптимізація Camera State, аналіз причин втрат, узгоджена консолідація та сесійне відкриття не завершені. Нову production ASI не готували.

#### Уточнення про перезапуск від користувача

Користувач повідомив, що повторний процес запускає сама гра або її launcher. Це корисна межа пошуку, але вона не визначає конкретний виконуваний файл, батьківський PID, канал передачі ідентифікатора запуску або спосіб збереження цього зв'язку після аварійного завершення. У встановленому bootstrap `Stalker2.exe` шлях успішного CreateProcessW далі очікує процес через WaitForSingleObject, читає GetExitCodeProcess та повертається; перевірений фрагмент не підтверджує повторний запуск після crash. CrashContext одного з локальних звітів містить ProcessId та CommandLine, але не містить доказу батька чи ідентифікатора попереднього запуску. Підтвердженого зв'язку між двома процесами з інциденту 16 листопада ці дані не встановлюють.

Перед зміною truncation/append потрібні причинні дані фактичного повторного запуску: ідентичність launcher/restart процесу, батьківські PID і час створення для обох ігрових процесів, а також, за наявності, спеціальний restart token. Якщо обидва варіанти запуску не мають відмінного доступного сигналу, мод не зможе гарантовано визначити намір користувача лише з PID і тих самих launcher даних; потрібен явний ідентифікатор від launcher або рішення щодо поведінки в неоднозначному випадку. Ні часовий поріг, ні сам факт попередньої аварії такого доказу не дають.

#### Попереднє правило 30 секунд — замінено на 15 секунд

Користувач замінив вимогу доведення походження процесу практичним правилом: повторний запуск у межах 30 секунд належить до тієї самої сесії й дописує наявні журнали. Це погоджена евристика; два незалежні запуски в цьому вікні також можуть бути об'єднані, а повторний запуск пізніше — вважатися новою сесією.

На момент запису реалізацію ще не було виконано. Необхідно, щоб рішення про сесію було спільним для основного, Overlay та Startup: Startup може не отримувати записів годинами, тому окрема перевірка часу останнього запису кожного файлу зітре його при повторному запуску, навіть якщо основний журнал нещодавно оновлювався. Також координувати очищення та відкриття при одночасній ініціалізації процесів, не допускаючи truncation після того, як інший процес уже дописав дані, і зберегти fail-closed перевірки файлів та неблокувальність функціональних потоків. Наявний PID-fallback і поточна поведінка відкриття поки залишаються без змін.


#### Реалізація сесії журналів: 15 секунд

Користувач уточнив поріг до 15 секунд. Єдина константа `LogSessionWindowSeconds` визначає його для основного журналу, Overlay та Startup. Спільне рішення використовує найновішу дату запису трьох файлів; при активному процесі сесія зберігається незалежно від давності запису. Міжпроцесний mutex захищає рішення й підготовку трьох файлів від одночасного очищення. Після перевірки файлів вони відкриваються для спільного дописування без production PID-fallback. У рядках збережено PID і джерело; Startup використовує асинхронний sink, щоб підготовка файлової сесії не виконувалася в потоці Overlay. При фактично виконаному очищенні Runtime записується `RUNTIME_CLEANUP completed`, без вигаданого повідомлення про завершення аварійного процесу.

Регресія `log_session_15_seconds_and_overlap=PASS` перевіряє межу 15 секунд, приклад 2,827 секунди, застарілий Startup при свіжому основному журналі, нову сесію, активний процес, одночасні старти та примусове завершення попереднього процесу з подальшим дописуванням усіх трьох файлів. Canonical non-graphics: 64/64 PASS, один hardlink-підвипадок пропущено, WARP не запускався; process-tree cleanup verified. Журнал `build-artifacts/tests/log-session-15s-release-suite.log`. Також пройшла перевірка заблокованого запису, переповнення та відмови асинхронного logger. При недоступному диску повідомлення про файлову відмову надходить у Windows debug output; записи, які ще перебувають у черзі в момент аварійного завершення процесу, не гарантовано записані. Часове правило за рішенням користувача є евристикою: самостійні запуски в межах вікна можуть об'єднатися. У грі новий ASI ще не перевірено.

З попередньої задачі компактності виконано обмеження повторних summary та читабельні часові мітки; історичні `LOG_RECORDS_DROPPED` не містили причини, тому їх неможливо однозначно віднести до переповнення чи конкуренції. Нові повідомлення розділяють ці причини, а короткі обмежені повтори try-lock зменшують чутливість до миттєвої конкуренції. На момент цього запису повторний payload Camera State ще залишався невирішеним. Згодом користувач прийняв консолідацію й виключив подальше дослідження глобального порядку подій із поточної задачі.

Фінальна production-збірка після вищезазначених перевірок успішна: `STALKER2CameraTweaks.asi`, FileVersion 4.0.1.0, ProductVersion 4.0.1. Її не встановлювали в гру. Два завершальні виправлення попереджень компілятора не змінюють поведінку.


### Фінальна агрегація та втрати журналу

Консолідацію трьох окремих журналів та спільний поріг 15 секунд прийнято користувачем. Дослідження походження процесів і глобального порядку подій не відновлювали.

Camera State зберігає одну логічну серію: перший повний payload публікується при появі, далі кожні 10 секунд — лише компактний `CAMERA_STATE_DIAGNOSTIC_REPEAT` із кількістю, діапазоном event/transaction ID та часом першої й останньої подій. Серія завершується при зміні змісту чи кінці worker; FOV порівнюється побітово і записується з точністю round-trip, рівні тексти причин порівнюються за змістом. Перша поява кожного типу аномалії/втрат фіксується на наступному проході worker, без очікування загального підсумку. Наявний загальний агрегатор зберігає точне порівняння.

Окремо проаналізовано ігровий журнал PID 25840: серед 291 `DIALOGUE_LIFECYCLE`, 54 `DIALOGUE_BOUNDARY_PROVENANCE`, 50 `ZOOM_IN`, 51 `ZOOM_OUT` і 21 `CAMERA_STATE_COMMITTED` не виявлено сусідніх однакових payload після виключення службових sequence/revision/writer ID; значення, що змінюються, не відкинуто. Незмінний periodic summary більше не повторюється щосекунди.

Попередній sink використовував try-lock, тому конкуренція producer/worker могла відкинути запис за наявності вільної черги; переповнення, завеликий запис, недоступний sink та виняток також були окремими шляхами втрат. Старі маркери `LOG_RECORDS_DROPPED count=1` не містили категорії, тому фактичну причину кожного історичного випадку визначити неможливо. Черги sink, Camera State й операційних подій замінено на обмежені неблокувальні черги з одним споживачем та bounded CAS retry; ємності не збільшували. Маркери зберігають облік категорій втрат; повна черга або недоступний диск не блокують функціональність.

Перевірено production worker: 100 однакових Camera State подій дають один повний payload і один компактний підсумок із коректними першою/останньою транзакціями та UTC; перша аномалія сповіщається раніше десятисекундного summary. Тест перевіряє однобітну зміну FOV, змістове порівняння причин, 400 одночасних Camera State подій без втрат, межі черги й точний облік перевантаження. П'ять ізольованих запусків startup fixture — 6000 записів без втрат; у кожному примусове блокування запису, переповнення, oversized record, помилка запису, неблокувальне завершення та 15-секундні сесії PASS. `build-artifacts/tests/log-startup-repeat.log`.

Canonical non-graphics `build-artifacts/tests/log-aggregation-verified-suite.log`: 64/64 PASS, один hardlink-підвипадок пропущено, WARP не запускався; process-tree cleanup verified. Перевірки OFF/ON входять до набору. Звичайний production ASI версії 4.0.1 зібрано в корені репозиторію; у гру не встановлювали. Результат не встановлює причину конкретних історичних некласифікованих втрат і не замінює ігрову перевірку фінального артефакту.

### Oversized Cinematic continuation trace — виправлено 4 грудня

Джерело `LOG_RECORDS_DROPPED oversized=1` локалізовано в `LogCompletedCinematicContinuationTrace`: до виправлення BEGIN, усі до 512 SAMPLE-рядків та END формували один payload. `NativeLogSink::MaximumRecordBytes` дорівнює 16384 байтам; на межі Cinematic EXIT спочатку публікується короткий writer summary, а потім весь continuation trace. Попередній Diagnostics ON журнал показав єдину oversized-втрату саме перед `CINEMATIC_EXIT`; відсутність trace BEGIN/SAMPLE/END узгоджується з відхиленням цього цілого payload. Окремі BEGIN/END і writer summary мають фіксований короткий розмір. Повний контрольний trace із 512 рядками у старому суцільному форматі відтворює payload близько 255 KB, що суттєво перевищує ліміт sink.

Trace тепер передається як BEGIN, упорядковані chunk-записи зі збереженими `generation`, межами `first_sequence`/`last_sequence` та `count`, повними SAMPLE-рядками, і END. Chunk limit — 8 KiB; глобальний ліміт sink не змінювався. Якщо виклик іде з-під camera correction gate, всі trace-записи залишаються однією відкладеною logging-дією, яка публікує їх послідовно після звільнення gate.

Регресія в `runtime_native_adapter_harness` будує повні 512 sample-ів із граничними числовими значеннями, проходить виробничий formatter, перевіряє межі BEGIN/END, кожен chunk, кореляцію діапазонів та порядок/повноту всіх samples. Для контрольної серії formatter сформував 34 записи, найбільший — 8070 байтів; реконструйований старий суцільний payload — 255395 байт. Перевірка проходить за обох значень Diagnostics, але сама серіалізація не змінює функціональний runtime.

Canonical `test.cmd -NonGraphics`: **64/64 PASS**, регресія `cinematic-trace-log-sizing` PASS для OFF та ON; один hardlink-підвипадок пропущено, WARP не входив до прогону. `git diff --check` PASS. Звичайний ASI зібрано, FileVersion 4.0.1.0 / ProductVersion 4.0.1. Production build і публікація повідомили про успіх; bounded supervisor завершився за timeout уже після запису `Published`, але cleanup дерева процесів підтверджено. SHA-256 збірочного ASI та опублікованого в корені файлу збігаються (`FB73F1373090D309201406DDE527296EE5C42B8561A953B34E3A0E2143DEF494`), тому артефакт перевірений.

### Керування Diagnostics через Overlay — окреме погоджене завдання

Додати перемикач наявного `Diagnostics.Enabled` до Overlay як збережене налаштування, що набуває чинності після перезапуску. У знімку налаштувань розділити значення конфігурації, незмінний стан Diagnostics поточної сесії та доступність його ініціалізованих ресурсів; перемикач не повинен викликати `diagnostics::SetEnabled` або перебудовувати runtime. Відображати Disabled, Active або відповідне повідомлення про застосування після перезапуску; помилку/неповну ініціалізацію показувати як недоступність, а не Active. Додати короткий опис для всіх 18 локалей.

Перевірити чотири комбінації збереженого та runtime стану, перемикання туди-назад без зміни поточної сесії, запис `Diagnostics.Enabled` у INI та читання нового значення під час повторного завантаження конфігурації. Після інтеграції виконати localization audit, цільові та canonical non-graphics тести, `git diff --check` і production build ASI 4.0.1. Не встановлювати ASI у гру та не змінювати камеру, hooks або механізми логування.

#### Виконання 4 грудня

Перемикач додано до Overlay. Він змінює лише `Diagnostics.Enabled` у збереженій конфігурації та проходить наявний механізм INI persistence; runtime hooks, observers і workers не перемикаються. Знімок Overlay окремо несе збережене значення, `diagnostics::Enabled()` поточної сесії та доступність ініціалізованих ресурсів. Перед показом `Active` перевіряються trace storage, Camera State logging worker і наявні стани writer/cinematic diagnostic observers; повернення збереженого значення до стану поточної сесії прибирає повідомлення про перезапуск.

Додано короткий локалізований опис розширеного журналювання, використання для аналізу проблем і технічної підтримки та застосування після перезапуску, а також стани Disabled, Active, enable/disable after restart і runtime unavailable для 18 мов. За наявним процесом оновлено вбудовані підмножини шрифтів та glyph contract для нових символів каталогів.

Цільові перевірки охоплюють усі чотири пари збереженого/runtime стану, відмову ініціалізації, обидва цикли OFF→ON→OFF і ON→OFF→ON без зміни фактичного стану поточної сесії, запис Diagnostics=false/true у INI та повторне читання значення під час завантаження конфігурації.

Localization audit: 18/18 локалей, однакова повнота ключів, placeholder/UTF-8 та вбудовані glyph assets — PASS. Canonical non-graphics suite: **64/64 PASS**; один hardlink-підвипадок пропущено через `unavailable_error=5`, WARP не входив до цього прогону. `git diff --check` — PASS без помилок форматування.

Production ASI зібрано для профілю `production`, версія 4.0.1; `FileVersion=4.0.1.0`, `ProductVersion=4.0.1`. Опублікований у корені репозиторію файл збігається зі збірочним артефактом за SHA-256: `ED3DF0721E63461F9064D992A8FBB426FFF8B3DD8F66095C58035863052085A4`. У гру не встановлювався. Перевірка відображення в самій грі не виконувалася.

### Системна перевірка життєвого циклу ресурсів

Простежити публікацію, використання та звільнення ресурсів за шляхами startup, часткової відмови та shutdown. Межі перевірки: runtime й native callbacks, capture controls, workers та queues, Overlay/input/graphics, логери. Зберегти виправлення U2. Зміни вносити лише для конкретних порушень власності або порядку. Приймання: цільові регресії, canonical suite та звичайний production ASI 4.0.1. Встановлення в гру поза задачею.

| Компонент | Висновок і зміна |
| --- | --- |
| Native hooks, callbacks, Authority, Runtime Settings | Встановлення і rollback перевірено окремо від використання. При reset admission закривається й очікує завершення допущених callbacks. За неповного drain ресурси залишаються в їхнього власника. Налаштування читаються через цей бар’єр та camera gate. Підтверджених додаткових змін у цих контрактах немає. |
| Observers, U2 і FOV capture | Збережено атомарну публікацію U2 до активації Dialogue та звільнення з боку належного власника. FOV capture публікується через окремий release/acquire capability і використовується під camera gate. Rollback перед публікацією та контрольоване завершення після drain перевірено як різні шляхи. |
| Workers, Hotkeys, черги | Контролер володіє worker handles і stop event. Потоки читають опубліковані входи та завершуються до закриття stop event. Черги публікують готовий slot через release/acquire; споживачі не читають зарезервований, але ще не опублікований запис. |
| Overlay HWND, input, D3D11/DComp | Відмова ядра могла залишити запущеного Overlay owner чекати готовності. Тепер runtime одноразово запитує термінальне завершення. Сам owner знімає спостерігачі, зупиняє compositor clock, дренує input, звільняє графіку та знищує своє вікно через наявний finalizer. |
| Startup journal | Потік журналу міг стартувати до закріплення ASI. Тепер асинхронні записи й необов’язкова реєстрація timeline починаються після pin. Stop раніше міг пропустити закриття через зайнятий lock, а пізній Flush міг знову відкрити журнал. Stop закріплено як кінцевий стан під тим самим lock; останнє посилання на logger звільняється поза ним. |
| Асинхронні журнали | Файловий handle залишався відкритим після фактичного виходу worker, якщо фасад sink був іще живий. Тепер файл закриває worker на кожному шляху виходу. Черга, wake event і стан живуть до виходу останнього власника; StopAsync не очікує диск. |
| Читач мови та INI | Функції читання й звільнення публікуються одним незмінним набором. Налаштування використовують наявну серіалізацію, staging і заміну файла. Нових підтверджених дефектів цього класу не знайдено. |

Уточнення до попереднього ON/OFF звіту: гілка окремої інсталяції Dialogue observer при вимкненій корекції недосяжна у поточному production startup, де `dialogueRequested` є `constexpr true`. Корекцію можна вимкнути, а функціональний hook залишається спільним для ON та OFF.

Цільові регресії пройшли у поточному canonical suite. Перевірено, що колізія імені U2 не забирає чужий сигнал, зупинений startup journal не відкривається пізнім Flush, невдалий pin не запускає асинхронний журнал, відмова ядра надсилає сигнал зупинки Overlay рівно один раз, а файловий worker закриває файл при штатній зупинці та відмові запису ще за життя фасаду sink. Fixture відмови ядра перевіряє передачу сигналу, а не запуск ігрового Overlay.

`test.cmd`: 64/64 PASS, 236 ізольованих запусків основного native adapter з Diagnostics OFF/ON, WARP виконано, один hardlink-підвипадок пропущено через `unavailable_error=5`. Завершення дерев процесів перевірено. Журнали перевірки та збірки: `build-artifacts/tests/resource-lifecycle-canonical.log` і `build-artifacts/tests/resource-lifecycle-production.log`.

Звичайний production ASI 4.0.1 зібрано, SHA-256 кореневого і збірочного файлів збігаються: `22FB8E1FACB780E94A3621AB33110CBBEDF85D0895A364F515C3A12983FB7ADA`.

#### Ігрове приймання — задачу запуску гри закрито

За результатами ігрової перевірки користувача після системних виправлень production ASI 4.0.1 пройшов п’ять послідовних запусків:

| Запуск | Diagnostics | Налаштування апскейлера | Ігрові PID у журналі |
| --- | --- | --- | --- |
| 1 | ON | Збережено | 1 |
| 2 | OFF після вимкнення через Overlay | Збережено | 1 |
| 3 | Повторний OFF | Збережено | 1 |
| 4 | ON після увімкнення через Overlay | Збережено | 1 |
| 5 | Повторний ON | Збережено | 1 |

Початковий симптом не відтворився в жодному з п’яти запусків. Перемикання Diagnostics через Overlay в обох напрямках і застосування збереженого значення після перезапуску підтверджено. Задачу запуску гри закрито за результатами цього приймання. Перевірка охопила збірку з усім набором виправлень, тому причинний внесок окремого виправлення не встановлено.

### Аудит готовності компонентів під час ініціалізації

Окрема перевірка після повідомлення Nexus про порядок появи Overlay, курсор, контролер та плавність камери на старішій версії. Простежити запуск мода до фактичної готовності компонентів, найбільшу увагу приділити переходу між вікнами та початковому володінню вводом. Приймання для підтверджених дефектів: точкова правка, цільові регресії, canonical suite і production ASI 4.0.1. Попереднє ігрове приймання апскейлера лишається закритим.

Підтверджено дефект переходу між HWND під час асинхронного підключення вводу. Зміна вибраного вікна до обробки install message раніше завершувала весь Overlay. За втрати початкового HWND запит також міг залишитися Pending до появи наступного вікна. Тепер owner скасовує запит лише до того, як потік ігрового вікна почне встановлення. Якщо потік уже взяв запит, він публікує результат і будить owner. Наступне вікно отримує власний запит, а install message має номер покоління. Справжня відмова прив’язки до живого актуального вікна залишається локальною відмовою Overlay.

| Компонент | Фактична межа готовності й результат аудиту |
| --- | --- |
| ASI та конфігурація | Attach створює init worker. Worker закріплює ASI, відкриває лог, завантажує INI і готує Authority та канали settings API. Сам факт завантаження ASI не публікує готовність. Якщо worker не стартує, готовність лишається закритою. Після часткової відмови ядра запущений Overlay отримує сигнал завершення. |
| Camera Core, Gameplay, Cinematics, Dialogue, Zoom | Authority готова до активації нативних компонентів. Writer і Cinematics мають власні межі публікації, Zoom активує capability лише після встановлення пари. Dialogue перевіряє залежні можливості Cinematics і Gameplay recovery. Callback використовує поточні native facts та перевірки конкретної операції. Без валідного viewport, ідентичності камери чи дозволу відповідна корекція не допускається. Готовність графіки Overlay не є передумовою камери. |
| Diagnostics і Hotkeys | За ON додаються capture, readback і діагностичний worker. Основні hooks установлюються спільним шляхом. Hotkey worker запускається після публікації settings API і встановлення компонентів, а комбінації для камери потребують дозволеного контексту та foreground процесу гри. |
| Discovery і presenter | Discovery може початися раніше за Camera Core. Presenter чекає явної готовності ядра і придатного видимого HWND. Ознаки HWND підтверджують кандидата для вікна, а не стадію запуску рушія. Першу поверхню публікують після успішного приватного D3D11/DComp commit. Overlay не підміняє factory, swapchain або Present гри. |
| Input binding, фокус і курсор | Subclass установлюється на потоці HWND. Публікація renderer та навіть перший кадр самі не дають права захопити ввід. Знайдено й виправлено описаний вище перехід між поколіннями HWND. У прихованому стані нативні повідомлення вводу передаються грі. Вікно Overlay показується без активації, а захоплення потребує явного відкриття меню та готового видимого кадру. Окремого маршруту перехоплення XInput або ініціалізації контролера в production Overlay не знайдено. |
| Startup notification | Потребує runtime, presenter та input binding, а також відповіді проби ігрової мови або існуючого fallback. Мовна проба надходить на потік HWND, використовує перевірену пару функцій читання й звільнення та має захист від винятків. Видимий toast не відкриває меню і не надає права захоплення вводу. Наявність HWND сама не доводить, що нативні системи гри вже завершили старт. |

Схожі патерни перевірено в парі Zoom hooks, транзакції Cinematics, публікації Camera Core, готовності видимого кадру та startup toast. У цих місцях запуск або створення ресурсу відокремлено від дозволу на його використання. Інших підтверджених дефектів порядку в перевірених шляхах не знайдено.

Звіт Nexus описує 3840×1600, LG C2, USB XInput та вимкнений Steam Input. Він підтверджує спостереження користувача, але не містить журналу з послідовністю HWND, режимами вводу й даними презентації кадрів. Виправлення переходу між HWND може пояснити недоступність Overlay за певного порядку старту. Зв’язок із появою курсора, необхідністю кліку для активації контролера та плавністю камери не встановлено. Успішні п’ять запусків із попередньої задачі цих сценаріїв не перевіряли.

Перевірки: спільна з production машина станів пройшла сценарії скасування запиту для попереднього вікна, прийняття запиту наступного вікна, очікування завершення вже початого встановлення та локальної відмови. Також пройшов наявний Win32 fixture для subclass. Повний `test.cmd` — 64/64 PASS, включно з WARP; один hardlink-підвипадок пропущено через `unavailable_error=5`. Завершення процесів перевірено. Звіт прогону: `build-artifacts/tests/startup-readiness-canonical.log`. Ігровий порядок подій і візуальну плавність ця регресія не відтворює.

Звичайну production-збірку 4.0.1 підготовлено. SHA-256 кореневого файла і збірочного артефакту збігаються: `9E79119B8440115F265A6C4FA301D56219EA4EEDA579FA62B247D87412EC9C39`. Журнал: `build-artifacts/tests/startup-readiness-production.log`. Збірку в гру не встановлювали.

### Нативний ввід, фокус і курсор Overlay

Виконано погоджені виправлення з [аудиту нативного вводу](../reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md#реалізація). Допуск вводу прив’язаний до актуального HWND, нативного фокуса та підтвердженої презентації меню. Курсор повертається за наявності фактичної зміни, focus та activation завершують нативну обробку перед новим допуском, а subclass знімається на потоці вікна. Для Diagnostics ON/OFF ці рішення спільні.

Сценарій керування контролером до першого кліку з повідомлення Nexus не входив до приймання, зафіксованого нижче. Причинний зв’язок із цим повідомленням не встановлено.

Цільові Win32-регресії та canonical suite завершено, 64/64 запусків PASS включно з WARP, один hardlink-підвипадок пропущено через відмову в доступі. Підготовлено звичайний production ASI 4.0.1, SHA-256 `A7DCC434AD7CDFD194CA669CFCFE4570471711EA15F152EB9E306C3819E53792`. Збірку в гру не встановлювали. [Реалізація та перевірки](../reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md#перевірки-та-збірка).

Після подальших виправлень Overlay Native Input Lifecycle користувач прийняв останню збірку у двох сценаріях. Після завантаження збереження камера реагує на мишу без додаткового кліку. Під час руху камери курсор залишається у вікні гри, а панель завдань не з’являється. Поява панелі завдань виникла під час цієї серії правок Overlay і не відтворилася у фінальній збірці. [План і статус приймання](OVERLAY_NATIVE_INPUT_LIFECYCLE_2026-12-04.md#user-gameplay-acceptance).
