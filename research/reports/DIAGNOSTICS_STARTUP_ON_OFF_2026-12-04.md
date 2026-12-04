# Diagnostics і рання ініціалізація гри

4 грудня 2026 року. Продовження лише за гілкою Diagnostics. Попередній [звіт про запуск](ASI_GAME_STARTUP_AND_UPSCALER_2026-12-04.md) зберігає вихідні докази, а його ширший план контролю відкладено.

## Ігрові докази

| Diagnostics | Зафіксовані ігрові PID | Підсумок |
| --- | --- | --- |
| ON | 23456 → 17840 та 8856 → 26252 | 2,600 і 2,359 с між заголовками startup. Перші PID пройшли `CAMERA_CORE_READY`, але не зареєстрували підключення presenter або вводу. Скидання апскейлера повідомив користувач. |
| OFF | 20876 | Усі три наявні журнали містять лише цей PID. Є готовність камери, перший кадр Overlay та активація вводу. Скидання не було за спостереженням користувача. |

Основні журнали ON та OFF ідентифікують той самий ASI 4.0.1 (`54E0ACC49135…`) та executable (`2BD3F115B959…`). Видимі налаштування збігаються: Gameplay RuntimeCombine, Cinematics Auto / GameplayHorPlus, Dialogue Adaptive. Окремий launcher PID у записі Steam для OFF не є другим Shipping PID. Другий успішний запуск OFF є спостереженням користувача, окремий PID із журналом для нього не прив’язано. Тому доведено розбіжність у порівняних запусках, причинність і загальну частоту ще не встановлено.

За QPC від `INITIALIZATION_WORKER_START` до `CAMERA_CORE_READY` минуло близько 1,76 та 1,81 с у ранніх ON PID і 1,79 с за OFF. Це одиничні вимірювання, які не показують великої сукупної затримки ON у цьому відрізку. Коротке накладання процесів залишається можливим наслідком, а його вплив на скидання не підтверджено.

## Поточні відмінності

Старий [аудит](DIAGNOSTICS_PRODUCTION_INDEPENDENCE_AUDIT_2026-12-03.md) описував релізний код до зрівняння інсталяції. У досліджуваній збірці загальний startup запускає Overlay discovery за його власним налаштуванням, потім встановлює Diagnostics, готує камеру і публікує готовність. Основний logger, startup journal, Overlay owner та hotkey worker спільні.

| Межа | Що змінює ON |
| --- | --- |
| Машинні патчі з поточним Adaptive | Основні Writer, aspect, ENTER/EXIT, production armer, Zoom IN/OUT, Dialogue Setter, post-store, post-helper, чотири cinematic consumers і post-setter використовують спільний шлях інсталяції. OFF журнал прямо підтверджує post-store, post-helper, consumer validation і post-setter. Написи `availability=ini-gated` та `outputReadback=enabled` у повідомленнях про capability не є статусом увімкнення збору. |
| Dialogue.Enabled=false | Поточний production startup використовує `constexpr bool dialogueRequested = true`. Primary hook потрібен також для runtime увімкнення. Гілка суто діагностичного встановлення при `dialogueRequested=false` у цій конфігурації збірки недосяжна. |
| Підготовка ресурсів | ON виділяє буфер Cinematic continuation на 512 samples і запускає окремий Camera State worker до ініціалізації Authority. Потік опрацьовує bounded queue і чекає stop event між проходами по 50 мс. ON створює іменовані Win32 events для FOV capture і U2 capture. OFF не виділяє цей буфер і не запускає цей потік або ручні controls. |
| Робота в нативних callbacks | ON додає читання полів гри й TLS у Writer PRE, резервування optional observation, повторний захід під `CameraCorrectionGate` у POST, readback полів після helper та кореляцію. Dialogue до функціональної обробки читає діагностичний snapshot і перевіряє U2 event з нульовим timeout. Armer, consumer і post-setter можуть вести capture за відповідних умов. Це додаткова робота на ігрових потоках, включно з конкурентним доступом до gate. |
| Журнали та Overlay | ON додає деталізацію етапів резолвінгу та встановлення, таймінги, лічильники, window/refresh traces і діагностичну публікацію. Порядок вибору HWND, створення приватного renderer і підключення вводу не має розгалуження, яке вмикає ці функції через Diagnostics. Історичні ранні ON PID не дійшли до renderer. |

Джерела: [ініціалізація ресурсів](../../src/plugin/runtime.cpp#L10380), [інсталяція observers](../../src/plugin/runtime.cpp#L10572), [Writer PRE](../../src/plugin/runtime.cpp#L7770), [Writer POST](../../src/plugin/runtime.cpp#L6814), [Dialogue callback](../../src/plugin/runtime.cpp#L5847), [контракт U2 та FOV events](../../src/diagnostics/cinematic_consumer_observation.hpp).

## Підтверджений дефект і межа виправлення

У попередньому порядку `InstallDialogueBoundary` уже активував основний hook, а `ManualU2Controls::Initialize` пізніше записував звичайний `HANDLE` з ініціалізаційного потоку. `Consume` читає той самий handle на ігровому потоці в ON до `ProcessNative`. Callback бере `CameraCorrectionGate`, а пізній запис не був захищений цим gate або атомарною публікацією. На рівні коду це гонка, якщо Setter виконається в цьому інтервалі. Сигналізувати event для виникнення гонки не потрібно. Крім того, шлях відмови інсталяції cinematic consumers міг закривати U2 handle, який належить Dialogue callback.

Цільова правка готує U2 control до ввімкнення Dialogue hook, публікує лише валідний handle через release/acquire, а закриття прибирає з обробника відмови cinematic observers. Керований shutdown закриває handle після drain native callbacks. Відмова створення лишає control недоступним. Зміна не зачіпає правила корекції чи набір активних hooks для порівнюваної конфігурації.

Сам факт гонки не доводить, що ранній Setter виконався в цьому інтервалі в PID 23456 або 8856. Збережені дані доводять інсталяцію hook, але не виконання такого callback під час публікації handle. Тому правка усуває конкретний ON-ризик. Початковий симптом залишається відкритим до перевірки виправленого артефакту.

Інший реальний механізм впливу, якщо U2 правка не усуне симптом, — ON-only робота Writer до і після фізичного store під спільним camera gate. Worker і allocation починаються ще раніше, але сам worker працює із чергою та логом і не викликає нативну графічну ініціалізацію. Черговість подальшої ізоляції визначатиметься тим, чи був Writer або Setter фактично виконаний у ранньому PID. Без такого доказу вимикати observers, додавати затримки або міняти правила камери підстав немає.
