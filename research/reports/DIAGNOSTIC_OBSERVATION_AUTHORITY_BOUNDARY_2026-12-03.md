# Межа між функціональною Authority і необов’язковим readback

3 грудня 2026 року. Окремо від експерименту Dialogue Zoom. Висновки нижче підтверджені за кодом релізної Authority. Нових production-виправлень у цьому записі немає.

## Підтверджені дефекти

1. **Pending observation може заблокувати Dialogue admission.** При `MaxScopes == 64` функція `MakeScopeRoom` відкидає зі списку придатних до звільнення будь-який scope із pending observation. Новий `SetterEvent` відхиляється до класифікації, якщо функціонально придатний scope був єдиним. Мінімальний причинний стан: 63 scopes ще потрібні lifecycle, один scope уже можна звільнити, але незакритий token досі на нього посилається. З тим самим функціональним станом без token admission проходить. Проблема не залежить від ліміту самих observation records. [Admission](../../src/plugin/lifecycle_authority_core.hpp#L1417) · [Reclamation](../../src/plugin/lifecycle_authority_core.hpp#L2179)

2. **Optional closure і reservation можуть перервати Writer.** Перед наступним функціональним Writer runtime закриває старий thread-local token. `Close → Accept` копіює всю projection. Виняток під час копії потрапляє до зовнішнього callback catch, тому новий Writer не підготує FOV. Інший шлях — allocation map node під час резервування observation після оцінки функціональної пропозиції, але до публікації фінального рішення. Allocation failure перериває цю транзакцію. Фізичний aspect effect до цього моменту міг відбутися. В обох випадках функціональна транзакція залежить від optional спостереження. [Closure у PRE](../../src/plugin/runtime.cpp#L7510) · [Копія Projection](../../src/plugin/lifecycle_authority_core.hpp#L794) · [Reservation](../../src/plugin/lifecycle_authority_core.hpp#L2019)

Це два різні наслідки однієї межі володіння. Optional records є частиною тієї самої копійованої projection, тієї самої revision та правил утримання scopes. Catch навколо `Close` не усуває залежність admission від token і не усуває allocation під час функціонального коміту.

## Мінімальне системне рішення

- Зберегти одного власника й наявний `CameraCorrectionGate`. Винести **лише production readback windows** із копійованої lifecycle projection в приватний, фіксований bounded storage тієї самої Authority. Повторно використати наявне обмеження `MaxEffects`. Запис містить identity, settings epoch, writer revision, очікуваний FOV і два результати. Сам запис не утримує scope.
- Спершу виконати функціональний `Accept(WriterEvent)` і підготувати або залишити нативний аргумент через чинний Writer port. Резервувати readback після фіналізації цього аргументу. Якщо сховище зайняте, віддати ознаку `observationUnavailable` зі збереженим результатом Writer. Використати окремий лічильник token, щоб optional записи не споживали production arm IDs.
- `Observe/Close` перевіряють identity в optional storage під тим самим gate, але не копіюють projection і не збільшують функціональну revision. Ці операції не алокують пам’ять. Для presentation джерелом effective readback є лише запис з актуальними scope/receiver/output/thread/invocation/epoch. Скасований, замінений або вже звільнений scope не відновлюється через readback. Якщо запис уже відповів на обидві межі, зберегти його лише поки він потрібен поточній presentation, без утримання lifecycle.
- Залишити окремі історичні `effects` і синхронний aspect readback за чинним функціональним контрактом. Видалити лише залежність функціонального reclaim від необов’язкового FOV post-store/post-helper. Існуючі public Camera State projections продовжують розрізняти planned FOV і підтверджений readback.

## Дві цільові перевірки для внесення цього виправлення

- **Scope pressure:** створити єдиний інакше придатний до звільнення scope з незакритим token. Прогнати той самий свіжий setter з token і без нього. До виправлення відрізняється admission, після — обидва проходять із валідним receiver та нативною траєкторією. Старий readback не відновлює звільнений scope.
- **Writer після optional failure:** ін’єктувати відмову reservation і closure на наявній boundary. Зафіксувати попередньо втрачений Writer або незаповнений аргумент. Після розділення перевірити підготовлений аргумент, фізичний FOV store і функціональну revision. Окремо перевірити повну optional storage та несумісний readback. Ці перевірки належать виправленню Authority і не додаються до експериментального ASI.

Обидва дефекти стосуються незалежності діагностики. Вони не встановлюють причини початкового збою, який проявлявся за Diagnostics OFF.

## Реалізація у звичайній збірці

Функціональна `Projection` більше не містить optional windows. Authority резервує фіксований запис після функціонального коміту. Ця операція не алокує пам'ять і повертає `observationUnavailable`, якщо вільних записів немає. Якщо PRE не фіналізує аргумент, локальний receipt звільняє запис. `WriterAdapterPort::Observe` та `Close` працюють безпосередньо з цим сховищем і зберігають перевірки identity, transaction і revision. Поточний корельований readback залишається доступним Camera State, тоді як запізніле спостереження не відновлює звільнений scope.

Сфокусовані перевірки заповнюють усі 64 scope slots, порівнюють admission із pending token і без нього, перевіряють незмінність функціональної revision після readback та closure, а також збереження 600 корекцій у кожному режимі. Визначений вище сценарій ін'єкції `bad_alloc` окремо не запускався.
