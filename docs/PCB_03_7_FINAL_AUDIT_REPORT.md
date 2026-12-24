# ARINA · PCB-03.7.10 · Final PCB Rules Audit

## 1. Executive Summary

Разделы 1–8 фиксируют исходный аудит. Повторные проверки приведены в разделах 9–11. Актуальный вывод в разделе 11.

**CORRECTIONS REQUIRED.** Обнаружены два действующих специальных правила Routing Layers, которые по заданию должны быть отключены. Области двух правил маски отличаются от заданных. У `AR_ComponentGap` MCP показывает отключённую проверку, отдельный флаг Batch недоступен. Контроль стека также не пройден по данным MCP. Часть остальных параметров, включая матрицы Clearance и Board Edge, требует чтения в Altium.

Подтверждены 546 компонентов, 334 цепи, 1 558 уникальных назначений PAD по NET и точный состав семи пользовательских классов. Считана полная выборка 81 правила. Повторный снимок правил в конце аудита совпал с исходным. Запрос Track/Arc на Top и Bottom вернул по 0 объектов, обе выборки полные. Отсутствие трассировки в критерии отказа не входит.

## 2. Project Baseline

24.12.2026, HEAD `c9876a7`, Altium Designer 26.9.1.10, EDA Agent 0.8.6, мост 2026.12.15.3. Состав 16 инструментов совпал с [допуском проекта](EDA_AGENT.md). `app_ping` подтвердил версии и расположение моста, списки устаревших и непомеченных модулей пусты. Правила вернули точный путь к основной плате `C:\Altium\ARINA-Main_board_rev.1.0\project\MainBoard.PcbDoc`. SHA-256 сохранённой PCB `47E491393E0FFD3A2C02AC51A8C97A9EBBCF4723C0F6F4CEE4356B32903DFF4A`. Наличие несохранённых правок по этому хешу не определяется. При сравнении применялось задание PCB-03.7.10 с приоритетом над [пакетом PCB-03.7](PCB-03.7_REPORT.md).

| Показатель | Требование | Факт и статус |
|---|---|---|
| Components | 546 | **PASS.** 546 записей и 546 уникальных обозначений. |
| Fitted / DNP | 518 / 28 | **NOT VERIFIED.** Цифры приведены в handoff и историческом BOM от 22.12.2026. Текущая PCB-выборка не содержит признаков монтажа и активного варианта. |
| Nets | 334 | **PASS.** 334 имени All Nets совпали с базовым `Power.NET` буквально. |
| Connections | 1 558 | **PASS** для логических назначений. Считано 1 720 PAD, 546/546 компонентов, шесть полных пачек 100/100/100/100/100/46, ошибок нет. Из 1 562 именованных записей получено 1 558 уникальных троек «обозначение, PAD, цепь», все совпали с NET. Повторные физические площадки записаны отдельно ниже. |
| Stack | 6 Signal, Top Signal / GND1 / PWR1 / PWR2 / GND2 / Bottom Signal | **FAIL для контрольного снимка.** `pcb_get_layer_stackup` вернул Top Layer и Bottom Layer по 1,4 mil, или 35,56 мкм. Отдельный запрос по `GND1` вернул `Unknown layer name` и перечень без внутренних слоёв. Физический стек и причина расхождения требуют подтверждения в Layer Stack Manager. |

`Power.NET` от 22.12.2026, SHA-256 `C25F71F966E5B45596EC85AE745325BFAAE0C74B54A44B8AF1A7AE8D23DFBFC0`. Повторные записи PCB перед группировкой, каждая встречается дважды: XT10.2 `GND`, VT5.2 `1V2`, VT2.2 `VS_INPUT`, VT1.2 `VS_INPUT`. Ещё 158 PAD без имени цепи. Их классификация как NC, механических или DNP выходит за пределы аудита правил. Суммарная толщина из нулевых значений диэлектрика не вычислялась.

## 3. Rules Inventory

Инвентарь `pcb_get_design_rules`: 81/81 записей, 35 типов. Дубликатов приоритета внутри одного типа нет. Ниже строки пакета, семь комнат и существующий резерв для Solder Mask. Флаги показаны как `enabled/drc_enabled` в сыром ответе. Отдельных колонок Online и Batch MCP не выдаёт. Параметры дескрипторов и фактические выборки приведены в разделе 4. Единицы размеров в отчёте — мм, если явно не указано mil.

| Тип | Имя | Приоритет | Флаги E/D | Scope 1 / Scope 2 |
|---|---|---:|---|---|
| Clearance | `AR_CLR_NPTH` | 1 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'False')` / `All` |
| Clearance | `AR_CLR_USB_Pair` | 2 | 1/1 | `InNetClass('USB_90')` / `InNetClass('USB_90')` |
| Clearance | `AR_CLR_RF_GND` | 3 | 1/0 | `InNetClass('RF_50')` / `InPoly And InNet('GND') And OnLayer('Top Layer')` |
| Clearance | `AR_CLR_RF_External` | 4 | 1/1 | `InNetClass('RF_50') And (IsTrack Or IsArc)` / `All` |
| Clearance | `AR_CLR_Fast_External` | 5 | 1/0 | `(InNetClass('USB_90') Or InNetClass('DIGITAL_50')) And (IsTrack Or IsArc) And Not InPoly` / `All` |
| Clearance | `AR_CLR_Analog_Switched` | 6 | 1/1 | `InNetClass('ANALOG_AUDIO')` / `InNetClass('BUCK_SW') Or InNetClass('LOAD_OUTPUTS')` |
| Clearance | `AR_CLR_Polygon` | 7 | 1/1 | `InPoly` / `All` |
| Clearance | `AR_CLR_Default` | 8 | 1/1 | `All` / `All` |
| Width | `AR_W_RF` | 1 | 1/0 | `InNetClass('RF_50')` / `All` |
| Width | `AR_W_USB` | 2 | 1/0 | `InNetClass('USB_90')` / `All` |
| Width | `AR_W_Digital` | 3 | 1/0 | `InNetClass('DIGITAL_50')` / `All` |
| Width | `AR_W_Power` | 4 | 1/1 | `InNetClass('POWER_RAILS') Or InNetClass('LOAD_OUTPUTS')` / `All` |
| Width | `AR_W_Default` | 5 | 1/1 | `All` / `All` |
| Routing Layers | `AR_Layers_RF` | 1 | 1/1 | `InNetClass('RF_50')` / `All` |
| Routing Layers | `AR_Layers_USB_Digital` | 2 | 1/1 | `InNetClass('USB_90') Or InNetClass('DIGITAL_50')` / `All` |
| Routing Layers | `AR_Layers_Default` | 3 | 1/1 | `All` / `All` |
| Via Style | `AR_Via_Component` | 1 | 1/1 | `IsComponentVia` / `All` |
| Via Style | `AR_Via_Power` | 2 | 1/1 | `(InNetClass('POWER_RAILS') Or InNetClass('LOAD_OUTPUTS')) And Not IsComponentVia` / `All` |
| Via Style | `AR_Via_Default` | 3 | 1/1 | `Not IsComponentVia` / `All` |
| Solder Mask | `AR_Mask_ViaTented` | 1 | 1/1 | `IsVia And Not IsComponentVia` / `All` |
| Solder Mask | `AR_Mask_Special` | 2 | 1/1 | `IsPad And ((InComponent('DD4') And (Name <> 'DD4-EP')) Or InComponent('XT2'))` / `All` |
| Solder Mask | `AR_Mask_FinePitch` | 3 | 1/1 | `IsPad And InComponent('VD4','VD8','VD9','VD10','VD11','VD12','DD1','DD6','DD8','DA4','DA10','DA12')` / `All` |
| Solder Mask | `AR_Mask_Default` | 4 | 1/1 | `InPadClass('All Pads')` / `All` |
| Solder Mask | `SolderMaskExpansion` | 5 | 1/1 | `All` / `All` |
| Paste Mask | `AR_Paste_SMD` | 1 | 1/1 | `IsSMTPin` / `All` |
| Annular Ring | `AR_Ring_Via` | 1 | 1/1 | `IsVia` / `All` |
| Annular Ring | `AR_Ring_PTH` | 2 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'True')` / `All` |
| Polygon Connect | `AR_Poly_ThermalEP` | 1 | 1/1 | `IsPad And ( HasPad('DD4-EP') Or HasPad('DA10-65') Or HasPad('DA3-9') )` / `IsPoly And InNet('GND')` |
| Polygon Connect | `AR_Poly_Default` | 2 | 1/1 | `All` / `All` |
| Room Definition | `U_Tape` | 1 | 1/1 | `InComponentClass('U_Tape')` / `All` |
| Room Definition | `U_Power` | 2 | 1/1 | `InComponentClass('U_Power')` / `All` |
| Room Definition | `U_MCU` | 3 | 1/1 | `InComponentClass('U_MCU')` / `All` |
| Room Definition | `U_Interfaces` | 4 | 1/1 | `InComponentClass('U_Interfaces')` / `All` |
| Room Definition | `U_Bluetooth` | 5 | 1/1 | `InComponentClass('U_Bluetooth')` / `All` |
| Room Definition | `U_AudioMCU` | 6 | 1/1 | `InComponentClass('U_AudioMCU')` / `All` |
| Room Definition | `U_Amplifier` | 7 | 1/1 | `InComponentClass('U_Amplifier')` / `All` |
| Component Clearance | `AR_ComponentGap` | 1 | 1/0 | `All` / `All` |
| Hole Size | `AR_Hole_Via` | 1 | 1/1 | `IsVia` / `All` |
| Hole Size | `AR_Hole_PTH` | 2 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'True')` / `All` |
| Hole Size | `AR_Hole_NPTH` | 3 | 1/1 | `IsPad And (HoleSize > 0) And (PadIsPlated = 'False')` / `All` |
| Differential Pairs | `AR_DP_USB_90` | 1 | 1/0 | `InDifferentialPairClass('USB_90')` / `All` |
| Hole to Hole | `AR_HoleGap` | 1 | 1/1 | `All` / `All` |
| Mask Sliver | `AR_MaskSliver` | 1 | 1/1 | `All` / `All` |
| Board Outline | `AR_BoardEdge` | 1 | 1/1 | `All` / `All` |

Остальные 37 записей включают унаследованные правила и директивы схемы. Из них 14 `Schematic Supply Nets_*`. Остальные: `UnpouredPolygon`, `NetAntennae`, `SilkToBoardRegionClearance`, `SilkToSilkClearance`, `SilkToSolderMaskClearance`, `Fanout_BGA`, `Fanout_LCC`, `Fanout_SOIC`, `Fanout_Small`, `Fanout_Default`, `LayerPairs`, `Height`, `AssemblyTestpoint`, `AssemblyTestPointUsage`, `FabricationTestpoint`, `FabricationTestPointUsage`, `RoutingTopology`, `RoutingCorners`, `RoutingPriority`, `PlaneClearance`, `PlaneConnect`, `UnRoutedNet`, `ShortCircuit`.

## 4. Verification Results

### Net Classes и Differential Pair Class

| Класс PCB | Требование / получено | Статус |
|---|---:|---|
| `USB_90` | 6 / 6 | **PASS** |
| `RF_50` | 2 / 2 | **PASS** |
| `DIGITAL_50` | 31 / 31 | **PASS** |
| `POWER_RAILS` | 17 / 17 | **PASS** |
| `LOAD_OUTPUTS` | 10 / 10 | **PASS** |
| `BUCK_SW` | 4 / 4 | **PASS** |
| `ANALOG_AUDIO` | 14 / 14 | **PASS** |

У всех восьми классов, включая All Nets, `members_read=true`, `probe_errors=0`. Имена каждого из семи пользовательских классов сравнены с полным перечислением в базовом отчёте. Пропущенных и лишних членов 0.

**PASS** для буквальных P/N назначений на PCB. `USB_D_CONN_P/N` совпадают на XT2.B6/B7 и R34.2/R35.2, `USB_D_P/N` на DD1.71/70 и R34.1/R35.1, `BT_USB_D_P/N` на DD2.37/38 и XT3.2/3. **NOT VERIFIED** для имён объектов пар, их P/N-свойств и состава именно Differential Pair Class `USB_90`. Инструмент чтения классов видит Net Classes. Действие правила Clearance на трёх парах PAD проверено отдельно.

### Clearance

| Приоритет и правило | Состояние и параметр | Контроль |
|---|---|---|
| 1 `AR_CLR_NPTH` | **PASS** по Query, приоритету, флагам и сводным 0,50. | **NOT VERIFIED** по Any Net, строке Hole-to-Copper и применимости к конкретному свободному NPTH. |
| 2 `AR_CLR_USB_Pair` | **PASS** по приоритету, двум областям, флагам и сводным 0,15. | Правило выбрано для XT2.B6/B7, DD1.71/70, R34.1/R35.1 и DD2.37/38. Для R34.1/R34.2, R34.2/R35.1 и R34.1 ↔ DD2.37/38 сработал Default. **NOT VERIFIED** по параметру Same Differential Pair в редакторе и ячейкам Track/Arc ↔ Track/Arc 0,20. |
| 3 `AR_CLR_RF_GND` | **PASS** по Query, приоритету, 0,20 и пометке `(Disabled)` в дескрипторе. | **NOT VERIFIED** флажок Enabled в редакторе. MCP одновременно возвращает 1/0. Применение к RF Track и боковой GND проверяется после создания заливки и настройки импеданса. |
| 4 `AR_CLR_RF_External` | **PASS** по приоритету, включению, 0,50 и области RF_50 Track/Arc ↔ All. | **NOT VERIFIED** режим проверки сетевой принадлежности и фактический выбор на Track/Arc. После включения RF_GND проверить, что приоритет 3 даёт 0,20 именно до боковой GND, а приоритет 4 сохраняет 0,50 до прочей меди. |
| 5 `AR_CLR_Fast_External` | **PASS** по Query, приоритету, 0,50 и пометке `(Disabled)`. | **NOT VERIFIED** флажок Enabled в редакторе при сыром 1/0. |
| 6 `AR_CLR_Analog_Switched` | **PASS** по Query, приоритету, включению и 0,50. | Правило выбрано для DA10.54 ↔ DA3.8. |
| 7 `AR_CLR_Polygon` | **PASS** по Query, приоритету, включению и 0,20. | **DEFERRED** выбор на примитивах заливки. В полной выборке Polygon 0, `more=false`. |
| 8 `AR_CLR_Default` | **PASS** по All/All, приоритету, включению и общим 0,20. | Default выбрано для R34.1 ↔ XT2.S1 и контрольных PAD разных USB-пар. **NOT VERIFIED** ячейки Pad ↔ Pad 0,15, Hole ↔ чужая медь на внутренних слоях 0,25 и Ignore Pad to Pad within footprint. |

Восемь приоритетов последовательны. Положительные и отрицательные пары подтверждают отсутствие перекрытия общего правила в проверенных случаях. Полные матрицы и режимы Same/Different/Any Net требуют сверки редактора. [Правила Electrical и матрица Clearance](https://www.altium.com/documentation/altium-designer/pcb/design-rule-types/electrical)

### Width и Routing Via Style

| Правило | Проверенный Min / Preferred / Max | Статус |
|---|---|---|
| `AR_W_RF`, `AR_W_USB`, `AR_W_Digital` | У всех 0,15/0,15/0,15. Приоритеты 1/2/3 и области соответствуют классам. | **PASS** по числам, областям и пометке `(Disabled)`. На BT_RF_MOD/DD2.51 и CODEC_SCKI/DD4.23 найден Default. Для USB_D_P, DD1.71, R34.1/2 ответ `found=false` по Width. **NOT VERIFIED** буквальный Enabled в редакторе при 1/0 и поведение Width на будущем участке USB. |
| `AR_W_Power` | 0,30/0,60/5,00 | **PASS.** Приоритет 4, правило включено и выбрано на `12V_P`. |
| `AR_W_Default` | 0,15/0,25/5,00 | **PASS.** All, приоритет 5, правило включено и выбрано на GND. |
| `AR_Via_Component` | Ø0,40/0,50/1,00, отверстие 0,20/0,20/0,50 | **PASS** по диапазонам, приоритету 1, Query и флагам. |
| `AR_Via_Power` | Ø0,80/0,80/1,00, отверстие 0,40/0,40/0,50 | **PASS** по диапазонам, приоритету 2, Query и флагам. |
| `AR_Via_Default` | Ø0,60/0,70/0,70, отверстие 0,30/0,30/0,30 | **PASS** по диапазонам, приоритету 3, Query и флагам. |

**PASS** по разделению областей в тексте правил. Оба трассировочных правила содержат `Not IsComponentVia`. Считано 180/180 Via, `more=false`, все 180 имеют владельца-компонент. Номинальный минимум отверстия 0,20, минимум пояска 0,10 на видимых Top/Bottom, 48 Via достигают минимального пояска с обеих сторон. Координатная шкала 10 000 на mil. **NOT VERIFIED** фактическое доминирование Via Style и Annular Ring на отдельном объекте Via, внутренние диаметры и типы переходов. Разрешение доминирующего правила по Via или полигону как конкретному второму объекту недоступно.

### High Speed

| Проверка | Статус и данные |
|---|---|
| `AR_Layers_RF` и `AR_Layers_USB_Digital` | **FAIL.** Области и порядок совпадают с заданием, но флаги 1/1. Именно эти правила MCP возвращает для RF и USB/DIGITAL. Разрешённые по каждому правилу слои **NOT VERIFIED**. |
| `AR_Layers_Default` | **PASS** для All, приоритета 3, включения и выбора на GND. Top/Bottom в матрице **NOT VERIFIED**. |
| `AR_DP_USB_90` | **PASS** для Scope, приоритета 1, Width 0,15/0,15/0,15, Gap 0,20/0,20/0,20 и пометки `(Disabled)`. **NOT VERIFIED** флажок Enabled и поле Use Impedance Profile. |
| Устаревший общий Differential Pairs Routing | **PASS.** В инвентаре ровно одно правило этого типа, `AR_DP_USB_90`. |
| USB 90 Ом, DIGITAL и RF 50 Ом | **DEFERRED.** После подтверждения шести слоёв проверить параметры материалов, опоры и рассчитанные профили. Текущий снимок импедансы не подтверждает. |

### Solder Mask и Paste Mask

| Правило или объект | Статус и данные |
|---|---|
| `AR_Mask_ViaTented` | **PASS** по Scope, флагам и приоритету 1. **NOT VERIFIED** флаги Tented Top/Bottom в самом правиле. В полной выборке нет обычных Via для положительного контроля. |
| `AR_Mask_Special` | **FAIL** по буквальному Query, в PCB используется `Name <> 'DD4-EP'`. **PASS** по приоритету 2, включению и +0,030. Положительный контроль DD4.18 и XT2.B6, отрицательный DD4.EP, для которого выбрано `AR_Mask_Default`. Все четыре XT2.S1–S4 разрешаются в `AR_Mask_Special`. |
| `AR_Mask_FinePitch` | **PASS.** Query, приоритет 3 и +0,040 совпали. DA10.1 разрешается в это правило. |
| `AR_Mask_Default` | **FAIL** по буквальному Query, в PCB используется `InPadClass('All Pads')`. **PASS** для приоритета 4, +0,075 и контрольных R34.1, DD4.EP, DA2.13. Эквивалентность `IsPad` на всех PAD, включая свободные, **NOT VERIFIED**. |
| Дополнительный `SolderMaskExpansion` | **PASS** для порядка. Приоритет 5, All, 0,000. Он ниже всех заданных правил. **NOT VERIFIED** его фактическое влияние на компонентные Via с источником Rule и свободные PAD. |
| `AR_Paste_SMD` | **PASS** для `IsSMTPin`, приоритета 1, включения и 0,000. Правило выбрано для R34.1, DA10.65 и DA2.13, для XT2.S1 `found=false`. Выбор правила сам по себе не подтверждает автоматическую апертуру. |
| Явные окна Paste | **PASS** для наличия. Top Paste вернул 31 Region/Fill, Bottom Paste 0, обе выборки полные. На DD4 — 9, DA2 — 2, DA10 и DA12 — по 1. Геометрия PcbLib повторно не аудировалась. |
| Локальные Manual, автоматические окна EP, компонентные Via | **NOT VERIFIED** источники и значения локальных PAD, подавление автоматической пасты EP, итоговые объединения. У 180/180 компонентных Via фактические флаги tenting false/false, как в снимке PCB-03.7. Проверка таких Via по маске и проверка нового трассировочного Via требуют Properties и результирующих слоёв. |

Для `HasPad` справочник задаёт полное имя вида «компонент-площадка». В текущем Mask_Special эта функция отсутствует, поэтому проверено фактическое исключение через `Name`. PCB Filter нужен для подсчёта реальных совпадений масочных правил и проверки ручных переопределений. [HasPad](https://www.altium.com/documentation/altium-designer/pcb/query-functions/membership-checks) · [Name](https://www.altium.com/documentation/altium-designer/pcb/query-functions/fields) · [Mask rules](https://www.altium.com/documentation/altium-designer/pcb/design-rule-types/mask)

### Polygon Connect Style

- **PASS** для `AR_Poly_ThermalEP`: Direct, приоритет 1, флаги 1/1, обе области совпали. По полному набору PAD каждым из трёх полных имён обозначена ровно одна площадка. На DD4.EP, DA10.65 и DA3.9 MCP выбрал `AR_Poly_ThermalEP`, на DD4.18 — Default. Это положительная и отрицательная проверка действия `HasPad` по первой области.
- **PASS** для `AR_Poly_Default` по приоритету 2, All/All, флагам, 4 спицам, 0,254, 90° и Air Gap 0,20. **NOT VERIFIED** режим Advanced и отдельные значения Via Direct, SMD Relief и PTH Relief. Дескриптор возвращает общее Relief Connect.
- **DEFERRED** применение второй области `IsPoly And InNet('GND')` к реальному объекту и геометрия после заливки. Чтение вернуло 0 полигонов при `more=false`.

### Manufacturing

| Правило | Статус, фактическое значение и предел проверки |
|---|---|
| `AR_Hole_Via`, `AR_Hole_PTH`, `AR_Hole_NPTH` | **PASS** для 0,20–0,50 / 0,30–4,00 / 0,50–8,00, приоритетов 1/2/3, флагов и Query. PTH разрешилось для DA9.7, XT9.2, XT2.S1–S4. R34.1 дал `found=false`. **NOT VERIFIED** контрольное свободное NPTH и способ проверки габарита отверстия слота. |
| `AR_Ring_Via`, `AR_Ring_PTH` | **PASS** для 0,10 и 0,15, приоритетов 1/2, флагов и Query. XT2.S1 разрешается в PTH Ring. Область `IsVia` включает компонентные Via по типу. **NOT VERIFIED** кольца внутренних слоёв и применение к конкретному слоту. |
| `AR_HoleGap`, `AR_MaskSliver` | **PASS** для 0,20 и 0,10, All/All, приоритета 1 и флагов. Итоговые CAM-отступы **DEFERRED**. |
| `AR_BoardEdge` | **PASS** по наличию, All, приоритету 1, включению и выбору на XT2.B6. **NOT VERIFIED** минимум 0,50 для медных объектов. Структурированное `gap_mils=19.685` соответствует 0,50 мм, дескриптор пишет `Gap=0mm`. То же 0 мм повторилось при разрешении на XT2.B6. Проверить каждую нужную ячейку Copper → Board Edge/Cutout в матрице. |

В положительной выборке `PadIsPlated` отличает выбранные PTH от обычного SMD. Форма отверстия, металлизация свободных отверстий и фактические матрицы края платы из считывания PAD недоступны. [Поля Query](https://www.altium.com/documentation/altium-designer/pcb/query-functions/fields) · [Manufacturing](https://www.altium.com/documentation/altium-designer/pcb/design-rule-types/manufacturing)

### Placement и сохранённые нарушения

- **PASS** по наличию `AR_ComponentGap`, All/All, приоритету 1 и XY/Z 0,254/0,254. **FAIL** по контрольному состоянию проверки: `drc_enabled=false`, дескриптор `(Disabled)`, для DA9/XT9, R34/R35 и DD4/DA10 `found=false`. **NOT VERIFIED** отдельно Batch, Online и режим Specified. Эти поля следует сверить в редакторе правил и Rules to Check. [Настройка DRC](https://www.altium.com/documentation/altium-designer/pcb/drc/setting-up-running)
- **PASS** для семи активных Room Definition `U_*` с приоритетами 1–7. Фактическое размещение относится к PCB-05.
- **DEFERRED** для разбора трёх сохранённых маркеров. `pcb_get_clearance_violations` вернул 3/3 без следующих страниц, `drc_triggered=false`. `U_Power` — DA6 (0436), DA8 (0438). `SilkToSilkClearance` — Text/Arc (0446), TopOverlay, 0 мм, точка маркера около 308,971 × 98,681 мм в координатах ответа. Дата прогона и полный набор тестов не установлены. Локальные HTML от 14 и 16 декабря относятся к предупреждению совместимости PCB и сообщениям схемы. Актуального отдельного отчёта Batch DRC среди доступных экспортов нет.

## 5. Confirmed Issues

| Rule Name / объект | Expected | Actual | Evidence | Severity | Recommended correction |
|---|---|---|---|---|---|
| PCB Layer Stack | 6 Signal в согласованном порядке | MCP видит 2, `GND1` не распознан | Layer Stackup и адресная проверка слоя `GND1` на основной плате | Высокая для импеданса | Сверить Layer Stack Manager. Если там два слоя, задать согласованный стек. Если шесть, приложить снимок порядка и типов слоёв к аудиту. |
| `AR_Layers_RF` | Disabled | 1/1, правило выбирается | BT_RF_MOD и DD2.51 | Высокая для трассировки RF | Отключить правило в редакторе и повторить чтение. Оставить отключённым до подтверждения профиля. |
| `AR_Layers_USB_Digital` | Disabled | 1/1, правило выбирается | USB_D_P, R34.1 и DD4.23 | Высокая для трассировки интерфейсов | Отключить правило в редакторе до подтверждения стека и профилей. |
| `AR_Mask_Special` | Исключение DD4.EP через `Not HasPad('DD4-EP')` | `Name <> 'DD4-EP'` | Scope и 7 адресных разрешений, включая исключённую EP | Низкая, контрольные объекты дают ожидаемое действие | Привести Query к заданию или принять эквивалент после сравнения результатов двух фильтров на PCB. |
| `AR_Mask_Default` | `IsPad` | `InPadClass('All Pads')` | Scope, выборка R34.1, DD4.EP и DA2.13 | Средняя для полноты маски | Использовать `IsPad` или подтвердить равенство областей включая свободные PAD и зафиксировать эквивалент. |
| `AR_ComponentGap` | Проверка активна, Batch DRC Enabled | MCP видит `drc_enabled=false`, `(Disabled)`, доминирование не найдено у трёх пар | Снимок правила и три проверки доминирования | Средняя | Проверить флажок правила, вертикальный режим Specified и отдельный Batch для Component Clearance. Исправить обнаруженное отключение и повторить чтение. |

## 6. MCP Limitations

- Доступны Scope, приоритет, сводный дескриптор, два сырых флага и выбор правила на именованном PAD, компоненте или цепи. Полная компиляция произвольных Query, счётчик совпадений самого движка, выбор по ID Via или Polygon, Differential Pair Classes, послойные матрицы, полные свойства локальных апертур, вариант сборки и отдельные Online/Batch текущими инструментами не раскрыты. Проверка каждого из этих полей имеет свой статус.
- У семи правил `enabled=true` и `drc_enabled=false`, в соответствующих дескрипторах `(Disabled)`. Отдельные UI-флажки проверяются в Altium. Эффективный выбор Routing Layers подтверждён независимо от интерпретации флагов. [Области и приоритеты](https://www.altium.com/documentation/altium-designer/pcb/defining-scoping-managing-design-rules) · [Online и Batch](https://www.altium.com/documentation/altium-designer/pcb/drc/setting-up-running)
- Чтение сохранённых маркеров выполнено в READONLY. DRC, ECO, компиляция BOM и изменение документов не выполнялись.

## 7. Deferred Checks

| Момент | Проверка |
|---|---|
| При согласовании исправлений PCB-03.7 | Вручную подтвердить стек и матрицы Routing Layers / Clearance / Board Edge, три объекта Differential Pair Class `USB_90`, расширенные параметры Polygon Connect, Tented Top/Bottom и Batch для Component Clearance. Для открытых параметров текущего аудита сохраняется **NOT VERIFIED**. |
| До трассировки USB, RF и контролируемых цифровых цепей | Профили 90/50 Ом, выходы из корпусов, отдельное поведение 0,20 внутри USB и 0,50 до посторонней меди, RF Top с опорой и переходами земли. |
| PCB-05 и заливка | Сохранённые маркеры комнат и шелкографии, зазоры корпусов, первый трассировочный Via с tenting, соединения EP/Via/SMD/PTH с полигонами после пользовательской заливки. |
| Контроль выпуска | Актуальный Batch DRC, CAM маски и пасты, PTH/NPTH и пазы по NC Drill, все слои колец и подтверждённый вариант сборки. |

## 8. Final Verdict

**CORRECTIONS REQUIRED.**

Следующее действие владельца — пройти пакет подтверждённых расхождений в Altium по разделу 5. Для повторной сверки приложить состояния спорных полей из редактора и Layer Stack Manager, затем проверить обновлённый снимок правил через MCP.

## 9. Повторная проверка замечаний раздела 5

**CORRECTIONS REQUIRED. Три из шести замечаний закрыты.** Повторно считана основная плата `C:\Altium\ARINA-Main_board_rev.1.0\project\MainBoard.PcbDoc` в Altium 26.9.1.10. Получена 81 запись правил из 81 и 15 из 15 успешных адресных запросов. SHA-256 платы на диске до и после чтения `25F6621B2065C6A1FAFB5EE34FEEEADF4F104E2F2AFCE8A19549B84103CDFD55`.

| Объект | Статус | Наблюдение и проверка |
|---|---|---|
| PCB Layer Stack | **PASS** по числу и порядку | MCP возвращает шесть слоёв в согласованном порядке: Top Signal / GND1 / PWR1 / PWR2 / GND2 / Bottom Signal. |
| `AR_Layers_RF` | **PASS** по отключению | Дескриптор `(Disabled)`, `drc_enabled=false`. Для `BT_RF_MOD` выбрано `AR_Layers_Default`. |
| `AR_Layers_USB_Digital` | **PASS** по отключению | Дескриптор `(Disabled)`, `drc_enabled=false`. Для `USB_D_P` и `CODEC_SCKI` выбрано `AR_Layers_Default`. |
| `AR_Mask_Special` | **FAIL** | Scope по-прежнему использует `Name <> 'DD4-EP'`. Правило теперь помечено `(Disabled)`. На DD4.18, XT2.B6 и XT2.S1–S4 разрешился общий `SolderMaskExpansion` с 0 мм вместо +0,030 мм для площадок в режиме Rule. Включить правило с согласованным Scope и повторно проверить DD4.18, DD4.EP и XT2. |
| `AR_Mask_Default` | **FAIL** | Scope остался `InPadClass('All Pads')`. Правило теперь `(Disabled)`. Для R34.1, DD4.EP и DA2.13 выбран общий `SolderMaskExpansion` с 0 мм вместо +0,075 мм для площадок в режиме Rule. Включить правило с `IsPad` и повторно проверить контрольные PAD. Фактические апертуры могут зависеть от локального Manual Expansion. |
| `AR_ComponentGap` | **FAIL** | Значения XY/Z 0,254/0,254 мм сохранены. Дескриптор `(Disabled)`, `drc_enabled=false`, ни для одной из трёх контрольных пар правило не найдено. Проверить включение правила и отдельно Batch и режим Specified в Altium. |

Шестислойный стек в PCB содержит медь 18 мкм на всех слоях, препрег 0,12954 мм с Dk 4,3 и core 0,508 мм с Dk 4,6. Эти поля отличаются от предварительной импедансной модели в handoff. Профили требуют расчёта по подтверждённому стеку. У отключённого `AR_CLR_RF_GND` в Query осталось `OnLayer('Top Layer')` после переименования слоя в `Top Signal`. Перед включением проверить совпадение запроса на боковом полигоне GND в PCB Filter.

Следующее действие владельца — включить два правила маски с согласованными областями и `AR_ComponentGap` с Batch DRC, затем повторить адресную сверку. Новая проверка DRC не запускалась.

## 10. Проверка после включения правил

**Включение трёх правил подтверждено.** Свежий снимок привязан к пути основной платы. Получена 81 запись правил из 81, все 15 адресных проверок успешны. SHA-256 файла платы до и после чтения `1EDA07C5819CAE4D63E39867DC6EAAECFB8C64A9DF29495AADB97E2CEEAE2CB4`.

| Правило | Подтверждено | Осталось |
|---|---|---|
| `AR_Mask_Special` | **PASS.** Включено, +0,030 мм. Altium выбирает его для DD4.18, XT2.B6 и XT2.S1–S4. Для DD4.EP выбирается Default. | **FAIL** по буквальному требованию к Query. В Scope осталось `Name <> 'DD4-EP'` вместо `Not HasPad('DD4-EP')`. Контрольные совпадения ожидаемые. Для формального закрытия ввести согласованный Query или принять эквивалент после сравнения выборок PCB Filter. |
| `AR_Mask_Default` | **PASS.** Включено, +0,075 мм. Altium выбирает его для DD4.EP, R34.1 и DA2.13. | **FAIL** по буквальному требованию к Query. В Scope осталось `InPadClass('All Pads')` вместо `IsPad`. Равенство на свободных площадках **NOT VERIFIED**. |
| `AR_ComponentGap` | **PASS.** Флаги MCP 1/1, All/All, XY/Z 0,254/0,254. Правило выбрано для DA9/XT9, R34/R35 и DD4/DA10. | **NOT VERIFIED** отдельно Batch и вертикальный режим Specified. |
| `AR_Layers_RF`, `AR_Layers_USB_Digital` | **PASS.** Остались отключены. Для BT_RF_MOD, USB_D_P и CODEC_SCKI выбрано `AR_Layers_Default`. | Проверка импедансных профилей остаётся отложенной. |

Вердикт **CORRECTIONS REQUIRED** по буквальному заданию до закрытия областей двух правил маски. Следующее действие — сверить эти области в PCB Filter и проверить Batch/Specified для Component Clearance в Altium. DRC не запускался.

## 11. Проверка после исправления Query

**READY TO CLOSE PCB-03.7 WITH DEFERRED CHECKS.** Все шесть замечаний раздела 5 закрыты по доступным данным и подтверждению владельца. Снимок основной платы содержит 81 правило. Все 15 адресных проверок успешны. SHA-256 платы до и после чтения `3205A0488D92A86A38C62A65D8FB6EB8092719E268EF5A2DC7B288325A48052C`.

- **PASS** для обоих Query маски. `AR_Mask_Special` использует `Not HasPad('DD4-EP')`, даёт +0,030 мм для DD4.18, XT2.B6 и XT2.S1–S4. `AR_Mask_Default` использует `IsPad`, даёт +0,075 мм для DD4.EP, R34.1 и DA2.13. Значения относятся к правилам. Фактические апертуры с ручными переопределениями остаются предметом CAM-контроля.
- **PASS** для включения и выбора `AR_ComponentGap` с XY/Z 0,254/0,254 мм на всех трёх контрольных парах. Владелец сообщил о выполнении настроек, включая Batch и Specified. Эти два поля остаются **NOT VERIFIED** независимо через MCP.
- **PASS** для отключения специальных Routing Layers. На BT_RF_MOD, USB_D_P и CODEC_SCKI выбрано `AR_Layers_Default`. Подтверждение шести слоёв записано в разделе 9.

Ограничения из разделов 6–7 сохраняются. В частности, **NOT VERIFIED** матрица `AR_BoardEdge`: сводное поле соответствует 0,50 мм, дескриптор по-прежнему возвращает 0 мм. Импеданс и Query переименованного верхнего слоя для RF подлежат проверке до включения соответствующих правил. DRC не запускался.

Следующее действие — сверить в редакторе `AR_BoardEdge` для меди к краю платы и вырезам перед размещением у контура.
