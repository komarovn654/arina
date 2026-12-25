# ARINA · PCB-03.8.8 · Final Audit

Разделы 1–10 и приложение фиксируют исходный аудит. Последующие проверки зафиксированы в разделах 11–22. Итог и оставшиеся проверки приведены в разделе 22.

**Исходный снимок.** Подтверждено одно расхождение с заданием. На плате три правила Routing Layers из четырёх ожидаемых, потому что USB и DIGITAL используют общий Scope. Послойные настройки и импедансные профили на момент этого снимка имели статус **NOT VERIFIED**. Снимок MCP подтверждает согласованные толщины меди, диэлектрики и Dk, а также включение и порядок всех восьми правил Clearance.

## 1. Источник и полнота

25.12.2026. Основная плата `C:\Altium\ARINA-Main_board_rev.1.0\project\MainBoard.PcbDoc`. Абсолютный путь подтверждён свежим ответом `pcb_get_design_rules`. HEAD `850c80c` (PCB-03.7 — Design Rules). SHA-256 платы на диске до и после аудита `A7A899704DE2005634BEBA6F6F3749DF3E9E36C35C6F71CED4A11631B045A6A4`. Снимок правил относится к открытому документу.

Altium Designer 26.9.1.10, EDA Agent 0.8.6, мост 2026.12.15.3. Сверены все 16 разрешённых имён, версии и расположение моста. Чтение выполнено с `READONLY=1`, `UI_AUTOMATION=0`. Плата, правила и конфигурация не изменялись. Batch DRC не запускался. Схема, ECO и PcbLib повторно не аудировались.

Считаны 81/81 правил, шесть слоёв, семь пользовательских классов и All Nets, 23/23 адресных разрешений, шесть адресных выборок PAD без ошибок и три полные выборки меди, `more=false`. Для сравнений использованы задание PCB-03.8.8 и итоговый снимок 81 правила после исправлений в PCB-03.7. [Итог PCB-03.7](PCB_03_7_FINAL_AUDIT_REPORT.md#11-проверка-после-исправления-query)

## 2. Layer Stack

Пересчёт из mil выполнен с коэффициентом 0,0254. В таблице пары «ожидалось → MCP». У Df и маски значения только из задания.

| Слой или промежуток | Толщина, мм | Dk | Df | Статус |
|---|---:|---:|---:|---|
| Top Solder | 0,025 → — | 3,50 → — | 0,040 → — | **NOT VERIFIED** |
| Top Signal | 0,045 → 0,045001 | — | — | **PASS** |
| Prepreg L1–L2 | 0,125 → 0,125001 | 5,07 → 5,07 | 0,016 → — | **PASS** толщина и Dk, **NOT VERIFIED** Df |
| GND1 | 0,015 → 0,015001 | — | — | **PASS** |
| Core L2–L3 | 0,510 → 0,509999 | 4,70 → 4,70 | 0,016 → — | **PASS** толщина и Dk, **NOT VERIFIED** Df |
| PWR1 | 0,015 → 0,015001 | — | — | **PASS** |
| Prepreg L3–L4 | 0,125 → 0,125001 | 5,07 → 5,07 | 0,016 → — | **PASS** толщина и Dk, **NOT VERIFIED** Df |
| PWR2 | 0,015 → 0,015001 | — | — | **PASS** |
| Core L4–L5 | 0,510 → 0,509999 | 4,70 → 4,70 | 0,016 → — | **PASS** толщина и Dk, **NOT VERIFIED** Df |
| GND2 | 0,015 → 0,015001 | — | — | **PASS** |
| Prepreg L5–L6 | 0,125 → 0,125001 | 5,07 → 5,07 | 0,016 → — | **PASS** толщина и Dk, **NOT VERIFIED** Df |
| Bottom Signal | 0,045 → 0,045001 | — | — | **PASS** |
| Bottom Solder | 0,025 → — | 3,50 → — | 0,040 → — | **NOT VERIFIED** |

- **PASS** порядок названий и идентификаторы проводящих слоёв 1/2/3/4/5/32. Четыре внутренних слоя также видны в данных Via как MidLayer1–4. Явное поле Layer Type для каждой позиции **NOT VERIFIED**.
- **PASS** арифметика 1,54501 мм по считанным слоям без маски. При двух ожидаемых слоях маски по 0,025 мм получается около 1,595 мм. Фактическая сумма с маской **NOT VERIFIED**.
- **PASS** симметрия наблюдаемой геометрии, толщин и Dk. Флажок Stack Symmetry и материал CF-004 **NOT VERIFIED**.
- **PASS** все 180 фактических Via имеют сквозной span TopLayer → BottomLayer и все шесть записей диаметров доступны в выборке. Все 180 принадлежат компонентам. Список настроенных Via Types, включая условие «только Thru 1:6», **NOT VERIFIED**.

## 3. Impedance Profiles

| Профиль | Тип и цель | Ожидаемые Width / Gap, мм | Ожидаемый результат | Факт MCP |
|---|---|---|---|---|
| `DIGITAL_50` | Single, 50 Ω | 0,17069 / — | 49,99 Ω | **NOT VERIFIED** |
| `USB_90` | Differential, 90 Ω | 0,15885 / 0,200 | 89,97 Ω | **NOT VERIFIED** |
| `RF_50` | Single-Coplanar, 50 Ω | 0,15445 / 0,200 | 50,02 Ω | **NOT VERIFIED** |

MCP не возвращает список профилей, Target Tolerance 10%, Use Solder Mask, Etch, Reference Layer и разрешение слоёв профиля. Эти настройки **NOT VERIFIED** для каждого из трёх профилей. Ожидаемые опоры GND1 для Top Signal и GND2 для Bottom Signal, внутренние слои профилей выключены. Возможность двух наружных слоёв у RF_50 согласована при ограничении реальной RF-трассировки верхним слоем отдельным правилом. Числа Ω в таблице относятся к заданной расчётной модели. [Layer Stack и профили Altium](https://www.altium.com/documentation/altium-designer/pcb/defining-layer-stack)

## 4. Rules Inventory и отличия от PCB-03.7

**PASS** по полноте, 81/81 правил, 81 уникальное имя, 35 типов. Добавленных и удалённых имён нет. Внутри типа дубликатов приоритета нет. Все записи имеют `enabled=true` и `drc_enabled=true`. В Scope всех 81 правил отсутствуют буквальные ссылки `Top Layer` / `Bottom Layer`. Единственная явная функция слоя в Scope, `OnLayer('Top Signal')`, ссылается на существующий слой. Ссылки в скрытых послойных матрицах **NOT VERIFIED**.

Сравнение с полным заключительным снимком PCB-03.7 по всем возвращаемым полям выявило ровно восемь изменений. Остальные 73 записи совпадают. Приоритеты, имена и все прочие возвращаемые Scope совпадают.

| Правила | Изменение от итогового PCB-03.7 | Оценка |
|---|---|---|
| `AR_Layers_RF`, `AR_Layers_USB_Digital` | Оба включены, приоритеты 1 и 2. | Включение ожидаемо. Отдельных USB и Digital по заданию пока нет. |
| `AR_W_RF`, `AR_W_Digital` | Включены. Max в сводке вырос с 0,150 до 0,154 и 0,171 мм соответственно. Min/Preferred в сводке 0,150. | Включение ожидаемо. Профиль и активная послойная ширина требуют ручной сверки. |
| `AR_W_USB` | Включено. Сводка Width 0,150/0,159/0,170 вместо 0,150/0,150/0,150. | Ожидаемое изменение в пределах точности сводки. |
| `AR_DP_USB_90` | Включено. Max Width 0,159 вместо 0,150 по сводке. Остальные сводные числа прежние. | Включение ожидаемо. Проверить профиль и послойный Preferred Width. |
| `AR_CLR_RF_GND`, `AR_CLR_Fast_External` | Оба включены. В RF_GND `Top Layer` заменён на `Top Signal`. | Согласованные изменения, **PASS**. |

## 5. Width и Differential Pairs Routing

Сводный дескриптор MCP округляет числа до тысячных мм. Поля Use Impedance Profile и послойная таблица недоступны. Min / Preferred / Max ниже переставлены в этот порядок из явно подписанных полей дескриптора.

| Приоритет и правило | Сводный MCP, мм | Проверка |
|---|---|---|
| 1 `AR_W_RF` | 0,150 / 0,150 / 0,154 | **PASS** включение, Scope `RF_50` и выбор для BT_RF_MOD. **NOT VERIFIED** профиль RF_50 и 0,15445 по слою. Сводный Max 0,154 близок к цели и требует точного значения из редактора. |
| 2 `AR_W_USB` | 0,150 / 0,159 / 0,170 | **PASS** включение, Scope `USB_90`, диапазон и согласованность Preferred 0,15885 с точностью MCP. **NOT VERIFIED** точное значение и Use Impedance Profile OFF. По Width на USB_D_P `found=false`, Differential Pairs Routing на той же цепи выбирает `AR_DP_USB_90`. |
| 3 `AR_W_Digital` | 0,150 / 0,150 / 0,171 | **PASS** включение, Scope `DIGITAL_50` и выбор для CODEC_SCKI. **NOT VERIFIED** профиль DIGITAL_50 и активная ширина 0,17069. Сводный Preferred 0,150 требует сопоставления с послойным полем. |
| 4 `AR_W_Power` | 0,300 / 0,600 / 5,000 | **PASS** параметры PCB-03.7, `POWER_RAILS Or LOAD_OUTPUTS`, выбрано для 12V_P. |
| 5 `AR_W_Default` | 0,150 / 0,250 / 5,000 | **PASS** параметры PCB-03.7, All, выбрано для GND. |

**PASS** для включения `AR_DP_USB_90`, приоритета 1, `InDifferentialPairClass('USB_90')`, выбора правила на USB_D_P и сводного Gap 0,200 / 0,200 / 0,200. Другого правила этого типа нет. Width из дескриптора 0,150 / 0,150 / 0,159. Профиль USB_90, Use Impedance Profile ON, послойный Width 0,15885 и Max Uncoupled Length **NOT VERIFIED**. Фраза «Uncoupled Length using the Gap Constraints» сообщает режим дескриптора без числовой длины.

**Потенциальное противоречие диапазонов.** Сводные интервалы USB Width и Differential Pairs Routing пересекаются на 0,150–0,159 мм. Номинал 0,15885 мм попадает в это пересечение по отображаемым границам. Точный предел 0,15885 и его применение на Top/Bottom требуют послойной проверки, поскольку Max пары показан округлённо. Верхняя часть обычного Width до 0,170 выходит за показанный предел пары. Кроме того, сводные Preferred различаются: 0,159 у Width и 0,150 у Differential Pairs Routing. Для дифпары Altium проверяет ширину по Differential Pairs Routing, а её электрический зазор по Clearance. Проверить профильный Preferred и запас до Max на обоих наружных слоях. [Правила Width и Differential Pairs Routing](https://www.altium.com/documentation/altium-designer/pcb/design-rule-types/routing)

**PASS** по назначениям P/N на текущих PAD. XT2.B6/B7 и R34.2/R35.2 совпали с `USB_D_CONN_P/N`, DD1.71/70 и R34.1/R35.1 с `USB_D_P/N`, DD2.37/38 и XT3.2/3 с `BT_USB_D_P/N`. **NOT VERIFIED** имена и P/N-свойства самих объектов пар, а также полный состав именно Differential Pair Class USB_90. Срабатывание правила пары на одной цепи подтверждает положительный случай для его Scope.

## 6. Routing Layers

**FAIL** по количеству и разделению правил. Считаны три записи типа Routing Layers, все включены. В задании четыре отдельные области. Проверенный приоритет 1 у RF, 2 у общего USB/Digital и 3 у Default, который срабатывает на GND. BT_RF_MOD выбрало `AR_Layers_RF`, USB_D_P и CODEC_SCKI выбрали общий `AR_Layers_USB_Digital`. Поскольку для USB и DIGITAL согласован одинаковый набор слоёв, из объединения самого по себе не следует неверный набор слоёв. Объединение объединяет управление двумя областями и расходится с прямо заданной структурой.

| Слой | RF ожидается | USB ожидается | DIGITAL ожидается | Default ожидается | Факт матрицы |
|---|---|---|---|---|---|
| Top Signal | Да | Да | Да | Да | **NOT VERIFIED** |
| GND1 | Нет | Нет | Нет | Нет | **NOT VERIFIED** |
| PWR1 | Нет | Нет | Нет | Нет | **NOT VERIFIED** |
| PWR2 | Нет | Нет | Нет | Нет | **NOT VERIFIED** |
| GND2 | Нет | Нет | Нет | Нет | **NOT VERIFIED** |
| Bottom Signal | Нет | Да | Да | Да | **NOT VERIFIED** |

Таблица разрешённых слоёв не возвращается. На Top Signal и Bottom Signal получено по 0 Track/Arc, обе выборки полные. Ограничение RF Top-only и запрет внутренних слоёв на реальной трассировке не подтверждены этим снимком.

## 7. Clearance

| Приоритет и правило | Ожидалось / получено, мм | Подтверждение и ограничение |
|---|---:|---|
| 1 `AR_CLR_NPTH` | 0,50 / 0,50 | **PASS** включение, приоритет, Scope NPTH/All. **NOT VERIFIED** Any Net и строки Hole-to-Copper. |
| 2 `AR_CLR_USB_Pair` | 0,15 / 0,15 | **PASS** включение, приоритет, USB_90/USB_90. Правило выбрано для XT2.B6/B7, DD1.71/70 и DD2.37/38. Между R34.1 и DD2.38 выбрано Default. **NOT VERIFIED** флажок Same Differential Pair и 0,20 для Track/Arc. |
| 3 `AR_CLR_RF_GND` | 0,20 / 0,20 | **PASS** включение, Scope RF_50 к GND InPoly на `Top Signal`, приоритет выше RF_External. **NOT VERIFIED** реальный выбор на боковой заливке. |
| 4 `AR_CLR_RF_External` | 0,50 / 0,50 | **PASS** включение, приоритет, RF Track/Arc ↔ All. **NOT VERIFIED** Connective Checking и фактическое доминирование на трассе. |
| 5 `AR_CLR_Fast_External` | 0,50 / 0,50 | **PASS** включение, приоритет, USB/DIGITAL Track/Arc вне полигона ↔ All. **NOT VERIFIED** Connective Checking и взаимодействие на реальных дорожках пары. |
| 6 `AR_CLR_Analog_Switched` | 0,50 / 0,50 | **PASS** включение, приоритет, Analog ↔ SW/Load и выбор на DA10.54/DA3.8. |
| 7 `AR_CLR_Polygon` | 0,20 / 0,20 | **PASS** включение, приоритет, InPoly/All. **NOT VERIFIED** эффективный выбор на заливке. |
| 8 `AR_CLR_Default` | 0,20 / 0,20 | **PASS** включение, приоритет, All/All, сводное число. **NOT VERIFIED** Pad-Pad 0,15, Hole-to-copper внутренних слоёв 0,25 и Ignore Pad to Pad within footprint. |

Сводное значение проверялось по дескриптору и `gap_mils` с пересчётом. Матрицы этим не проверены. У USB_Pair приоритет 2 выше Fast_External с приоритетом 5. Положительные и отрицательная пары PAD поддерживают ожидаемое различение сетей, а Fast_External на PAD не применяется по типу объекта. Для Track/Arc подтвердить оба правила и режим Same Differential Pair в редакторе и при первом контрольном участке. У RF_GND приоритет 3 выше RF_External с приоритетом 4. Полная выборка Polygon вернула 0 объектов, поэтому геометрия бокового зазора **NOT VERIFIED**. [Матрицы Clearance](https://www.altium.com/documentation/altium-designer/pcb/design-rule-types/electrical)

## 8. Net Classes

| Класс | Ожидалось / получено | Пропущено / лишних | Статус |
|---|---:|---:|---|
| USB_90 | 6 / 6 | 0 / 0 | **PASS** |
| RF_50 | 2 / 2 | 0 / 0 | **PASS** |
| DIGITAL_50 | 31 / 31 | 0 / 0 | **PASS** |
| POWER_RAILS | 17 / 17 | 0 / 0 | **PASS** |
| LOAD_OUTPUTS | 10 / 10 | 0 / 0 | **PASS** |
| BUCK_SW | 4 / 4 | 0 / 0 | **PASS** |
| ANALOG_AUDIO | 14 / 14 | 0 / 0 | **PASS** |

Все имена сравнены буквально со списками [PCB-03.7](PCB-03.7_REPORT.md#группы-и-объекты-для-query). Проверена 21 пара пользовательских классов, пересечений 0. All Nets вернул 334 имени, ошибки чтения участников отсутствуют у всех классов.

## 9. Остальные проверки до размещения

| Объект | Факт и статус |
|---|---|
| `AR_Poly_ThermalEP` | **PASS** Direct, приоритет 1, включено, второй Scope GND Polygon. Правило выбрано на DD4.EP, DA10.65, DA3.9 и исключило DD4.18. На реальном полигоне **NOT VERIFIED**. |
| `AR_Poly_Default` | **PASS** All/All, приоритет 2, сводно Relief, 4 спицы, 0,254 мм, 90°, Air Gap 0,20. Advanced и раздельные Via Direct / SMD Relief / PTH Relief **NOT VERIFIED**. |
| Tenting | **PASS** область `AR_Mask_ViaTented` охватывает только Via вне компонентов. Флаги Top/Bottom в правиле **NOT VERIFIED**. 180/180 существующих Via компонентные, у всех фактические флаги false/false. Обычных Via для положительного контроля нет. |
| `AR_ComponentGap` | **PASS** 1/1, All/All, XY/Z 0,254/0,254. Выбрано для DA9/XT9. Batch и Specified **NOT VERIFIED** в текущем снимке. Есть сообщение владельца по предыдущему этапу. |
| `AR_BoardEdge` | **PASS** All, приоритет 1, включено, выбрано на XT2.B6. Все 45 ячеек 0,50 мм **NOT VERIFIED**. `gap_mils=19.685` соответствует 0,50 мм, дескриптор возвращает 0 мм. Требуются значения матрицы, включая медь к краю платы и вырезам. |

## 10. Конфликты, ручные действия и отложенные проверки

**Подтверждённое расхождение.** Разделить `AR_Layers_USB_Digital` на два включённых правила с `InNetClass('USB_90')` и `InNetClass('DIGITAL_50')`. Порядок RF / USB / Digital / Default. Для RF разрешить только Top Signal, для остальных трёх только Top Signal и Bottom Signal. Повторить адресный контроль и сверить все четыре матрицы.

**Что проверить вручную в Altium**

1. **Layer Stack Manager.** Материал CF-004, Layer Type, Stack Symmetry, обе маски и их Dk/Df, список Via Types. На вкладке Impedance сверить три профиля целиком, включая оба опорных слоя, Target Tolerance, Use Solder Mask, Etch и рассчитанные Width/Gap/Ω.
2. **PCB Rules.** Послойные Width для RF/USB/DIGITAL и USB Differential Pairs Routing, связь правил с профилями и Max Uncoupled Length. Сверить четыре матрицы Routing Layers и настройки и ячейки Clearance из раздела 7. В PCB Panel открыть Differential Pairs Editor и проверить три пары, полярность и состав класса.
3. **Перед размещением.** В редакторе сверить 45 ячеек Board Edge, Advanced Polygon Connect, Tented Top/Bottom, Component Clearance Batch/Specified. Для открытых параметров сохраняется статус **NOT VERIFIED**.

**ACCEPTED LIMITATION.** Weight 1 oz при корректном Thickness, расчётный характер Df, Etch = 0, неподтверждённая шероховатость и отсутствие производственного контроля импеданса приняты как ограничения модели. Значения самих полей Weight/Df/Etch через MCP не прочитаны. RF_50 на двух наружных слоях профиля согласован при правильном ограничении фактической трассировки отдельной матрицей Routing Layers.

| Отложенная проверка | Момент контроля |
|---|---|
| ОП-07: производственный стек и допуски | При согласовании заказа. Расчётные Ω не заменяют подтверждение материала и геометрии изготовителем. |
| ОП-09 и ОП-11–ОП-13: действующие зазоры и Width на USB/RF/DIGITAL, переходы и длины | Первый контрольный участок и последующее ревью трассировки. |
| Полигоны и маска | После появления реальных заливок сверить Direct/Relief, RF боковой GND и возврат. При появлении обычных Via проверить tenting. Фактические апертуры по CAM. |
| ОП-10 и ОП-14: размещение, зазоры, полный Batch DRC | По окончании размещения и трассировки в соответствующих этапах. |

**Итог.** Закрытие PCB-03.8 ожидает разделения Routing Layers и ручной сверки матриц и профилей, которые задают геометрию будущей трассировки. Исторические FAIL PCB-03.7 не переносились. Результаты текущей проверки и условия подтверждения указаны выше.

## 11. Повторная проверка Routing Layers

**PASS** по разделению правил, именам, областям, флагам и приоритетам. На основной плате считаны 82/82 правила. Вместо `AR_Layers_USB_Digital` появились два отдельных правила, а приоритет `AR_Layers_Default` изменён с 3 на 4. Остальные возвращаемые поля и записи совпали с исходным снимком. SHA-256 платы до и после проверки `1A7830822902D0CEF0F9A5F00A83CCB29583CEA8AA57AF8435617A0A4F6D031D`.

| Приоритет | Правило | Scope | Контрольные цепи, на которых правило выбрано |
|---:|---|---|---|
| 1 | `AR_Layers_RF` | `InNetClass('RF_50')` | BT_RF_MOD, BT_RF_ANT |
| 2 | `AR_Layers_USB` | `InNetClass('USB_90')` | USB_D_P, USB_D_CONN_N, BT_USB_D_N |
| 3 | `AR_Layers_Digital` | `InNetClass('DIGITAL_50')` | CODEC_SCKI, AMP_I2S_SCK |
| 4 | `AR_Layers_Default` | `All` | GND, 12V_P |

Все четыре правила вернули флаги 1/1. Все 9 адресных проверок успешны. Подтверждённое расхождение из раздела 6 закрыто. Послойные матрицы и импедансные профили остаются **NOT VERIFIED** независимо через MCP. Следующее действие — сверить четыре матрицы в Altium, включая ограничение RF только на `Top Signal`.

**25.12.2026 · Routing Layers — PASS по ручной сверке владельца в Altium.** Для RF разрешён только `Top Signal`. Для USB, Digital и Default разрешены `Top Signal` и `Bottom Signal`. Во всех четырёх матрицах GND1, PWR1, PWR2 и GND2 запрещены. MCP подтвердил выбор правил на контрольных цепях. Значения ячеек подтверждены владельцем.

Для закрытия PCB-03.8 остаются проверки из раздела 10. Следующее действие — сверить три профиля на вкладке Impedance в Layer Stack Manager и их привязки к `AR_W_RF`, `AR_W_Digital` и `AR_DP_USB_90`.

## 12. Ручная сверка импедансных профилей

**25.12.2026 · PASS по ручной сверке владельца в Altium.** Владелец подтвердил соответствие трёх профилей, их параметров и опорных слоёв заданию. Подтверждены привязки `AR_W_RF` → `RF_50`, `AR_W_Digital` → `DIGITAL_50`, `AR_DP_USB_90` → `USB_90`. Для `AR_W_USB` профиль выключен, Min / Preferred / Max — 0,150 / 0,15885 / 0,170 мм. У `AR_DP_USB_90` на обоих наружных слоях Preferred Width 0,15885 мм и Preferred Gap 0,200 мм. **Max Uncoupled Length — 12,7 мм**, фактическое значение со слов владельца. Результаты симуляции остаются расчётными.

Следующее действие — сверить в редакторе `AR_BoardEdge`: по заданию все 45 ячеек должны иметь значение 0,50 мм. Через MCP матрица остаётся **NOT VERIFIED**.

## 13. Ручная сверка Board Outline Clearance

**25.12.2026 · `AR_BoardEdge` — PASS по ручной сверке владельца в Altium.** Во всех 45 ячейках матрицы выставлено 0,50 мм. Противоречие между сводными полями MCP разрешено по редактору правила. Доступ через MCP к отдельным ячейкам отсутствует.

Следующее действие — ручная сверка матриц и режимов проверки в `AR_CLR_USB_Pair`, `AR_CLR_NPTH` и `AR_CLR_Default` по разделу 7.

## 14. Сверка Clearance по снимкам редактора

| Правило | Данные со снимка | Статус |
|---|---|---|
| `AR_CLR_USB_Pair` | `USB_90` / `USB_90`, Same Differential Pair. Ячейка Track ↔ Track в Simple 0,20 мм, остальные показанные ячейки 0,15 мм. | **PASS** для режима и объединённой ячейки. Отдельные Track ↔ Arc и Arc ↔ Arc в Advanced **NOT VERIFIED**. Simple показывает максимум при различных значениях в объединяемых ячейках. |
| `AR_CLR_NPTH` | `IsPad And (HoleSize > 0) And (PadIsPlated = 'False')` / All. Any Net, вся видимая строка Hole 0,50 мм. | **PASS** по режиму, Scope и матрице Simple. |
| `AR_CLR_Default` | All / All, Different Nets Only. SMD ↔ SMD, SMD ↔ TH и TH ↔ TH 0,15 мм. Ignore Pad to Pad clearances within a footprint выключен. Строка Hole ↔ Track/SMD Pad/TH Pad/Via/Copper показывает 0,20 мм. | **PASS** для Pad ↔ Pad и проверки внутри footprint. **FAIL** по требованию 0,25 мм от металлизированного отверстия до чужой меди на внутренних слоях в показанной базовой матрице. Эффективный зазор конкретной пары объектов зависит от выбранного правила. |

Риск `AR_CLR_Default` — на внутренних слоях сочетания, попавшие под базовую строку Hole, могут пройти проверку при 0,20–0,25 мм. У отдельных правил Clearance, в частности Polygon, своя матрица. При выборе исправления сверить строку Hole и приоритет действующего правила для чужой меди на внутренних слоях, включая полигоны. [Матрица Clearance и области по слоям](https://www.altium.com/documentation/altium-designer/pcb/design-rule-types/electrical)

Снимок `AR_CLR_Polygon` подтвердил `InPoly` / All, Different Nets Only и 0,20 мм во всей видимой матрице, включая Hole ↔ Copper. **PASS** для обычного зазора полигона 0,20 мм. **FAIL** для Hole ↔ Copper, если правило действует на внутреннем слое, где требуется 0,25 мм. Приоритет Polygon 7 выше Default 8. Правка только Default не повысит порог для объектов, на которых выбран Polygon.

Предложение для текущего редактора — в `AR_CLR_Default` задать 0,25 мм в строке Hole для Track, SMD Pad, TH Pad, Via и Copper, а в `AR_CLR_Polygon` задать 0,25 мм в ячейке Hole ↔ Copper. Этот вариант распространяет новый порог также на наружные слои в пределах этих правил. Остальные ячейки сохраняют рабочие зазоры, а область NPTH сохраняет 0,50 мм. При подтверждении полного покрытия внутренних слоёв учитывать правила с приоритетами выше 7, включая отдельный допуск для отверстий в области USB_Pair, и сверять фактически применяемые ограничения на контрольных объектах.

## 15. Повторная сверка Hole Clearance

**PASS для исправленных ячеек в редакторе Altium.** На свежих снимках `AR_CLR_Polygon` имеет 0,25 мм в Hole ↔ Copper, остальные показанные ячейки 0,20 мм. У `AR_CLR_Default` строка Hole показывает 0,25 мм в колонках Track, SMD Pad, TH Pad, Via и Copper. Hole ↔ Text и Track ↔ Track равны 0,20 мм, Pad ↔ Pad — 0,15 мм. Снимки показывают значения в редакторе. Применение и сохранение этих настроек отдельно не проверялись.

`AR_CLR_USB_Pair` имеет приоритет 2. На его предыдущем снимке строка Hole показывает 0,15 мм. Правило может выбрать этот порог для объектов разных цепей одной USB-пары. Сквозные Via могут присутствовать на внутренних слоях, даже если маршруты проходят только снаружи. Следующее действие — сверить текущую строку Hole и отдельные ячейки Track/Arc в режиме Advanced этого правила. Контроль действующего зазора на реальных Via и заливке остаётся открытым.

Свежий снимок Advanced для `AR_CLR_USB_Pair`: **PASS** для Same Differential Pair и трёх ячеек Arc ↔ Arc, Track ↔ Arc, Track ↔ Track по 0,20 мм. **FAIL** для порога Hole к меди на внутренних слоях в области правила: все ячейки строки Hole имеют 0,15 мм. Чтобы выдержать 0,25 мм при выборе правила с приоритетом 2, предложено изменить только ячейки строки Hole в колонках Arc, Track, SMD Pad, TH Pad, Via, Fill, Poly и Region. Этот вариант действует на всех слоях в области правила. Hole ↔ Text и зазор между дорожками сохраняют прежние значения. Фактическое применение к паре сквозных Via проверяется при появлении переходов.

**Повторный снимок Advanced `AR_CLR_USB_Pair` — PASS по исправленным ячейкам.** Все восемь ячеек Hole ↔ медь показывают 0,25 мм, Hole ↔ Text — 0,15 мм. Arc ↔ Arc, Track ↔ Arc и Track ↔ Track показывают 0,20 мм. Scope USB_90 / USB_90 и Same Differential Pair сохранены. Фактический контроль на сквозных Via остаётся отложенным до появления переходов.

Следующее действие — сверить строку Hole в `AR_CLR_Analog_Switched`. Это правило выше Polygon и Default по приоритету, а его области по классам не ограничены наружными слоями.

**`AR_CLR_Analog_Switched` — PASS по снимку Advanced.** Scope `ANALOG_AUDIO` / `BUCK_SW Or LOAD_OUTPUTS`, Different Nets Only. Во всех видимых ячейках, включая всю строку Hole, 0,50 мм. При выборе этого правила порог для отверстия превышает требуемые 0,25 мм. Правка не требуется.

Для завершения сверки внешних зазоров требуется подтвердить режим Different Nets Only и строки Hole в `AR_CLR_RF_External` и `AR_CLR_Fast_External`. RF_GND ограничено по второй области полигоном GND на Top Signal и не задаёт зазор до заливки внутренних слоёв.

## 16. Контроль правил внешнего зазора через MCP

**25.12.2026 · PCB-03.8 остаётся открытым.** Свежий инвентарь `pcb_get_design_rules` подтвердил основной экземпляр `C:\Altium\ARINA-Main_board_rev.1.0\project\MainBoard.PcbDoc`, 82 записи из 82 и восемь правил Clearance. HEAD `850c80c`. SHA-256 платы на диске до и после чтения `F1FB5475988E513284B16B3E32030F0004D8DC79F90DA0FEB6920C1BABCC1EA1`. Инвентарь относится к открытому документу. Batch DRC не запускался.

| Правило | Приоритет | `enabled` / `drc_enabled` | Сводный зазор | Область |
|---|---:|---|---:|---|
| `AR_CLR_RF_External` | 4 | true / true | 19,685 mil ≈ 0,50 мм | `RF_50`, Track/Arc ↔ All |
| `AR_CLR_Fast_External` | 5 | true / true | 19,685 mil ≈ 0,50 мм | `USB_90` или `DIGITAL_50`, Track/Arc вне полигона ↔ All |

Для `AR_CLR_RF_External` вызов с `details=true`, точным именем и полным путём прервался на `Undeclared identifier: GetClearance_1`. `app_ping` подтвердил восстановление связи, а обычное чтение правил прошло. Оба правила имеют тип Clearance и используют один обработчик матрицы. Повторный запуск этого обработчика для Fast External пропущен. Для обеих записей `net_scope_id` и ячейки Hole ↔ медь остаются **NOT VERIFIED**. Сводные 0,50 мм сами по себе не подтверждают послойный результат для сквозного отверстия.

Если правило выбрано для отверстия и дорожки чужой цепи, отдельная ячейка Hole ↔ медь ниже 0,25 мм не обеспечит требуемый порог там, где он применяется. Следующее действие владельца — в Altium подтвердить для этих двух правил режим `Different Nets Only` и значения Hole ↔ медь в Advanced. Достаточно текстового подтверждения. Выбор правила на реальных переходах и заливках остаётся отложенным до появления контрольной трассировки.

## 17. Проверка исправленного чтения Clearance

**25.12.2026 · Чтение через MCP восстановлено.** `app_ping` подтвердил загруженный `PCB.pas` с меткой `5907f266a7f0`. Три детальных ответа подтвердили путь основной платы. HEAD `850c80c`, SHA-256 платы до и после чтения `0034A11F0332B489B81566207C59C58AB29D7EA2D14E5C0A3C28D2A04FFBABDF`. Этот хеш относится к новому снимку платы на диске. DRC не запускался.

| Правило | Режим | Ячейки для примитивов |
|---|---|---|
| `AR_CLR_RF_External` | `Different Nets Only` | 45/45 по 0,50 мм |
| `AR_CLR_Fast_External` | `Different Nets Only` | 45/45 по 0,50 мм |
| `AR_CLR_USB_Pair` | `Same Differential Pair` | 3 по 0,20 мм (`Arc–Arc`, `Arc–Track`, `Track–Track`) и 42 по 0,15 мм |

Пересчёт по `coord_per_mil=10000`, коэффициент 0,0254 мм/mil. Исходные значения 196850, 78740 и 59055 координатных единиц. Идентификаторы `net_scope_id` равны 0, 0 и 4 соответственно. Проверка USB подтвердила, что детальный ответ различает значения в матрице. У каждого правила вернулись 54 ключа, из них девять ячеек Hole содержат `null` при `hole_clearance_status="unsupported"`. [Коды `TNetScope` в SDK Altium](https://docs.developer.altium.com/ad-sdk-docs/reference/pcb/TNetScope/)

Для текущего контроля остаётся проверить в Altium только ячейки Hole ↔ медь для `AR_CLR_RF_External` и `AR_CLR_Fast_External`. Минимум на внутренних слоях 0,25 мм. Режим обоих правил подтверждён через MCP.

## 18. Строка Hole в правилах внешнего зазора

**PASS по двум снимкам Advanced из Altium.** У `AR_CLR_RF_External` и `AR_CLR_Fast_External` подтверждены `Different Nets Only` и 9/9 ячеек строки Hole по 0,50 мм. В каждом правиле восемь пар Hole ↔ медь и одна Hole ↔ Text. Порог для меди на 0,25 мм выше требуемых 0,25 мм при выборе одного из этих правил. Остальные 45 ячеек на каждом снимке также показывают 0,50 мм и совпадают с чтением MCP в разделе 17.

Проверка матриц этих двух правил завершена. Выбор правила на реальных дорожках, переходах и заливках остаётся в ОП-09. Следующий контроль PCB-03.8 — недоступные в MCP поля на вкладке Stack в Layer Stack Manager по разделам 2 и 10.

## 19. Сверка физического стека владельцем

Владелец сообщил о выполнении сверки на вкладке Stack в Layer Stack Manager по материалу CF-004, типам слоёв, флагу Stack Symmetry и параметрам обеих масок. Расхождений не сообщил. Источник этой отметки — сообщение владельца. Подтверждение производственных допусков изготовителем остаётся в ОП-07.

Следующий контроль — список Via Types. По заданию ожидается единственный сквозной тип `Thru 1:6`. MCP подтвердил сквозной span для 180 существующих Via, но состав настроенных типов из этой выборки не определяется.

**PASS по Via Types.** Владелец подтвердил, что в списке задан только `Thru 1:6`. Следующий контроль — в PCB Panel → Differential Pairs Editor проверить, что класс дифпар `USB_90` содержит три объекта с назначениями `USB_D_CONN_P/N`, `USB_D_P/N` и `BT_USB_D_P/N` соответственно. Назначения на PAD уже подтверждены в разделе 5.

## 20. Состав Differential Pair Class USB_90

**PASS по подтверждению владельца в Differential Pairs Editor.** Класс дифпар `USB_90` содержит ровно три объекта. Назначения P и N совпадают с `USB_D_CONN_P` / `USB_D_CONN_N`, `USB_D_P` / `USB_D_N` и `BT_USB_D_P` / `BT_USB_D_N`. Соответствие этих цепей площадкам ранее подтверждено в разделе 5.

Следующий контроль — режим Advanced в `AR_Poly_Default` и раздельные настройки Via Direct, SMD Relief и PTH Relief. Сводные 4 спицы, 90°, ширина 0,254 мм и Air Gap 0,20 мм уже считаны. При отдельных значениях для SMD и PTH проверить их назначение по [пакету правил](PCB-03.7_REPORT.md).

Проверен детальный вызов `pcb_get_design_rules` с точным именем `AR_Poly_Default` и полным путём основной платы. MCP подтвердил тип 20, приоритет 2, `enabled=true`, `drc_enabled=true`, All / All и вернул `details.status=unsupported_rule_kind`. Режим Advanced и настройки для Via, SMD и PTH остаются для сверки в редакторе.

## 21. Раздельные подключения AR_Poly_Default

**PASS по снимку редактора Altium.** У `AR_Poly_Default` подтверждены All / All и режим Advanced. Via использует Direct Connect. SMD и PTH используют Relief Connect, в каждом случае четыре спицы шириной 0,254 мм, угол 90° и Air Gap 0,20 мм. Настройки совпадают с [пакетом правил](PCB-03.7_REPORT.md). Контроль соединений на реальной заливке остаётся после её появления.

Следующий контроль — флаги Tented Top и Tented Bottom в `AR_Mask_ViaTented`. Область и приоритет этого правила ранее проверены. Для фактического контроля апертур нужен трассировочный Via.

## 22. Итог PCB-03.8.8

**Готово к закрытию с отложенными проверками.** Владелец подтвердил оба флага `Tented Top` и `Tented Bottom` в `AR_Mask_ViaTented`. Свежий инвентарь MCP на основной `project/MainBoard.PcbDoc`, HEAD `850c80c`, подтвердил 82/82 уникальных правил и `enabled=true`, `drc_enabled=true` у всех. Все поля инвентаря совпали с разделом 16. SHA-256 платы до и после чтения `360C0C1E08164F4657FF0F4DB92DE8D04394186B463DF53A918A45A9E8EF1C9C`. Сравнение инвентарей распространяется на поля, которые возвращает MCP.

- Routing Layers разделены на четыре правила. По сверке владельца RF разрешён только на Top Signal, USB, Digital и Default — на двух наружных слоях. Импедансные профили и привязки сверены владельцем. Фактический импеданс остаётся расчётным до производственного подтверждения.
- Подтверждены три USB-дифпары, матрица `AR_BoardEdge` 0,50 мм, проверенные ячейки Clearance, раздельные настройки `AR_Poly_Default` и единственный тип `Thru 1:6`. Основания приведены в разделах 11–21.
- Для `AR_ComponentGap` MCP подтвердил All / All, приоритет 1, включение и XY/Z 0,254/0,254 мм. Настройки Batch и Specified приняты по подтверждению владельца в PCB-03.7. Отдельных полей для их повторного чтения MCP не возвращает. [Предыдущее подтверждение](PCB_03_7_FINAL_AUDIT_REPORT.md#11-проверка-после-исправления-query)

ОП-07 остаётся для производственного подтверждения стека и допусков. ОП-08–ОП-10 остаются для проверок на реальных объектах. На первом контрольном участке проверить выбор правил Clearance, Width и Polygon Connect и апертуры обычных переходов. Фактические зазоры, размещение и полный Batch DRC проверяются на соответствующих этапах. DRC в PCB-03.8 не запускался. Следующий этап начинается по запросу владельца.

## Приложение. Полный инвентарь правил

Флаги E/D — исходные `enabled/drc_enabled`. Отдельные Online и Batch инструмент не возвращает.

| ID типа | Имя | Приоритет | E/D | Scope 1 / Scope 2 |
|---:|---|---:|---|---|
| 0 | `AR_CLR_NPTH` | 1 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'False')` / `All` |
| 0 | `AR_CLR_USB_Pair` | 2 | 1/1 | `InNetClass('USB_90')` / `InNetClass('USB_90')` |
| 0 | `AR_CLR_RF_GND` | 3 | 1/1 | `InNetClass('RF_50')` / `InPoly And InNet('GND') And OnLayer('Top Signal')` |
| 0 | `AR_CLR_RF_External` | 4 | 1/1 | `InNetClass('RF_50') And (IsTrack Or IsArc)` / `All` |
| 0 | `AR_CLR_Fast_External` | 5 | 1/1 | `(InNetClass('USB_90') Or InNetClass('DIGITAL_50')) And (IsTrack Or IsArc) And Not InPoly` / `All` |
| 0 | `AR_CLR_Analog_Switched` | 6 | 1/1 | `InNetClass('ANALOG_AUDIO')` / `InNetClass('BUCK_SW') Or InNetClass('LOAD_OUTPUTS')` |
| 0 | `AR_CLR_Polygon` | 7 | 1/1 | `InPoly` / `All` |
| 0 | `AR_CLR_Default` | 8 | 1/1 | `All` / `All` |
| 2 | `AR_W_RF` | 1 | 1/1 | `InNetClass('RF_50')` / `All` |
| 2 | `AR_W_USB` | 2 | 1/1 | `InNetClass('USB_90')` / `All` |
| 2 | `AR_W_Digital` | 3 | 1/1 | `InNetClass('DIGITAL_50')` / `All` |
| 2 | `AR_W_Power` | 4 | 1/1 | `InNetClass('POWER_RAILS') Or InNetClass('LOAD_OUTPUTS')` / `All` |
| 2 | `AR_W_Default` | 5 | 1/1 | `All` / `All` |
| 6 | `PlaneConnect` | 1 | 1/1 | `All` / `All` |
| 7 | `RoutingTopology` | 1 | 1/1 | `All` / `All` |
| 8 | `RoutingPriority` | 1 | 1/1 | `All` / `All` |
| 9 | `AR_Layers_RF` | 1 | 1/1 | `InNetClass('RF_50')` / `All` |
| 9 | `AR_Layers_USB_Digital` | 2 | 1/1 | `InNetClass('USB_90') Or InNetClass('DIGITAL_50')` / `All` |
| 9 | `AR_Layers_Default` | 3 | 1/1 | `All` / `All` |
| 10 | `RoutingCorners` | 1 | 1/1 | `All` / `All` |
| 11 | `AR_Via_Component` | 1 | 1/1 | `IsComponentVia` / `All` |
| 11 | `AR_Via_Power` | 2 | 1/1 | `(InNetClass('POWER_RAILS') Or InNetClass('LOAD_OUTPUTS')) And Not IsComponentVia` / `All` |
| 11 | `AR_Via_Default` | 3 | 1/1 | `Not IsComponentVia` / `All` |
| 12 | `PlaneClearance` | 1 | 1/1 | `All` / `All` |
| 13 | `AR_Mask_ViaTented` | 1 | 1/1 | `IsVia And Not IsComponentVia` / `All` |
| 13 | `AR_Mask_Special` | 2 | 1/1 | `IsPad And ((InComponent('DD4') And Not HasPad('DD4-EP')) Or InComponent('XT2'))` / `All` |
| 13 | `AR_Mask_FinePitch` | 3 | 1/1 | `IsPad And InComponent('VD4','VD8','VD9','VD10','VD11','VD12','DD1','DD6','DD8','DA4','DA10','DA12')` / `All` |
| 13 | `AR_Mask_Default` | 4 | 1/1 | `IsPad` / `All` |
| 13 | `SolderMaskExpansion` | 5 | 1/1 | `All` / `All` |
| 14 | `AR_Paste_SMD` | 1 | 1/1 | `IsSMTPin` / `All` |
| 15 | `ShortCircuit` | 1 | 1/1 | `All` / `All` |
| 16 | `UnRoutedNet` | 1 | 1/1 | `All` / `All` |
| 19 | `AR_Ring_Via` | 1 | 1/1 | `IsVia` / `All` |
| 19 | `AR_Ring_PTH` | 2 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'True')` / `All` |
| 20 | `AR_Poly_ThermalEP` | 1 | 1/1 | `IsPad And ( HasPad('DD4-EP') Or HasPad('DA10-65') Or HasPad('DA3-9') )` / `IsPoly And InNet('GND')` |
| 20 | `AR_Poly_Default` | 2 | 1/1 | `All` / `All` |
| 22 | `U_Tape` | 1 | 1/1 | `InComponentClass('U_Tape')` / `All` |
| 22 | `U_Power` | 2 | 1/1 | `InComponentClass('U_Power')` / `All` |
| 22 | `U_MCU` | 3 | 1/1 | `InComponentClass('U_MCU')` / `All` |
| 22 | `U_Interfaces` | 4 | 1/1 | `InComponentClass('U_Interfaces')` / `All` |
| 22 | `U_Bluetooth` | 5 | 1/1 | `InComponentClass('U_Bluetooth')` / `All` |
| 22 | `U_AudioMCU` | 6 | 1/1 | `InComponentClass('U_AudioMCU')` / `All` |
| 22 | `U_Amplifier` | 7 | 1/1 | `InComponentClass('U_Amplifier')` / `All` |
| 24 | `AR_ComponentGap` | 1 | 1/1 | `All` / `All` |
| 41 | `Schematic Supply Nets_17` | 1 | 1/1 | `InNet('1V2')` / `All` |
| 41 | `Schematic Supply Nets_16` | 2 | 1/1 | `InNet('3V2_BT')` / `All` |
| 41 | `Schematic Supply Nets_15` | 3 | 1/1 | `InNet('5V_A')` / `All` |
| 41 | `Schematic Supply Nets_14` | 4 | 1/1 | `InNet('3V3_MCU')` / `All` |
| 41 | `Schematic Supply Nets_13` | 5 | 1/1 | `InNet('3V3')` / `All` |
| 41 | `Schematic Supply Nets_10` | 6 | 1/1 | `InNet('VDDA_MCU')` / `All` |
| 41 | `Schematic Supply Nets_9` | 7 | 1/1 | `InNet('7V_TAPE')` / `All` |
| 41 | `Schematic Supply Nets_8` | 8 | 1/1 | `InNet('12V_P')` / `All` |
| 41 | `Schematic Supply Nets_7` | 9 | 1/1 | `InNet('GND')` / `All` |
| 41 | `Schematic Supply Nets_6` | 10 | 1/1 | `InNet('5V_D')` / `All` |
| 41 | `Schematic Supply Nets_5` | 11 | 1/1 | `InNet('6V')` / `All` |
| 41 | `Schematic Supply Nets_3` | 12 | 1/1 | `InNet('AVDD')` / `All` |
| 41 | `Schematic Supply Nets_2` | 13 | 1/1 | `InNet('B/U')` / `All` |
| 41 | `Schematic Supply Nets_1` | 14 | 1/1 | `InNet('PVDD')` / `All` |
| 42 | `AR_Hole_Via` | 1 | 1/1 | `IsVia` / `All` |
| 42 | `AR_Hole_PTH` | 2 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'True')` / `All` |
| 42 | `AR_Hole_NPTH` | 3 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'False')` / `All` |
| 43 | `FabricationTestpoint` | 1 | 1/1 | `All` / `All` |
| 44 | `FabricationTestPointUsage` | 1 | 1/1 | `All` / `All` |
| 48 | `LayerPairs` | 1 | 1/1 | `All` / `All` |
| 49 | `Fanout_BGA` | 1 | 1/1 | `IsBGA` / `All` |
| 49 | `Fanout_LCC` | 2 | 1/1 | `IsLCC` / `All` |
| 49 | `Fanout_SOIC` | 3 | 1/1 | `IsSOIC` / `All` |
| 49 | `Fanout_Small` | 4 | 1/1 | `(CompPinCount < 5)` / `All` |
| 49 | `Fanout_Default` | 5 | 1/1 | `All` / `All` |
| 50 | `Height` | 1 | 1/1 | `All` / `All` |
| 51 | `AR_DP_USB_90` | 1 | 1/1 | `InDifferentialPairClass('USB_90')` / `All` |
| 52 | `AR_HoleGap` | 1 | 1/1 | `All` / `All` |
| 53 | `AR_MaskSliver` | 1 | 1/1 | `All` / `All` |
| 54 | `SilkToSolderMaskClearance` | 1 | 1/1 | `IsPad` / `All` |
| 55 | `SilkToSilkClearance` | 1 | 1/1 | `All` / `All` |
| 56 | `NetAntennae` | 1 | 1/1 | `All` / `All` |
| 57 | `AssemblyTestpoint` | 1 | 1/1 | `All` / `All` |
| 58 | `AssemblyTestPointUsage` | 1 | 1/1 | `All` / `All` |
| 59 | `SilkToBoardRegionClearance` | 1 | 1/1 | `All` / `All` |
| 62 | `UnpouredPolygon` | 1 | 1/1 | `All` / `All` |
| 63 | `AR_BoardEdge` | 1 | 1/1 | `All` / `All` |
