# Nemisis · Rendering und GPU-Ressourcen

[Gemeinsame Integration](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/README.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/README.md) · [Nemisis](../README.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/README.md)

1 Aufgabe · [Reihenfolge](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/ORDER.md) · [NovaCore Engine](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md) · [NovaCore Studio](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/studio/tasks/RND.md)

| Aufgabe | Nexus | Stufe | Direkte Voraussetzungen |
| --- | --- | ---: | ---: |
| [RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen](#nem-c7c82d17) | P1 · Offen | 7 | 4 |

<a name="nem-c7c82d17"></a>

## NEM · P1 | RND-08 · Nemisis-Render-Consumer schrittweise auf Engine-Verträge umstellen

**Offen** · Priorität `high` · Stufe 7 · [01 · Nemisis · Development-Liste](../reference/Entwicklung.md)

**Voraussetzungen**  [ENG · Persistente Render Scene und GPU Instance Storage einführen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-c4827120) · [ENG · Lineares HDR und gemeinsame PBR-Materialverträge schaffen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-751ff853) · [HQ · Revisionsregister vor Consumer-Test aktualisieren](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/INTEGRATION.md#hq-3d61414d) · [NEM · Nysa-3 Authoring-Roundtrip am Consumer prüfen](BASE.md#nem-49af50ae)

**Direkte Folgeaufgaben**  [ENG · Renderer-Produktionsgates und Hardware-Matrix abnehmen](https://github.com/YoungJibbit95/Novacore-Engine/blob/main/docs/development/nexus/engine/tasks/RND.md#eng-a0b24358) · [NEM · ANM-P08e · Local/Remote Animation Budgets und GPU-/CPU-Fallbacks im Game messen](ANM.md#nem-5fe179fa) · [NEM · WLD-P07e · Nemisis World-Presentation auf gemeinsame Instance-/Material-/LOD-Verträge migrieren](WLD.md#nem-158107bc)

GameApp.cpp und DevRangeRenderScene.cpp entflechten: World/Character/FirstPerson Presentation, Camera, Effects, SettingsBridge. RenderTuning und AssetBindings an stabile Engine-Handles/Scene-Updates anbinden. Gameplay/Map/Visual Style bleibt Game; keine Vulkan-Duplikate. Test am exakten Kandidaten, Produktionspin nur separat freigeben.

Abnahme:

- [ ] Engine und Game mit exakt gepaarten SHAs builden <!-- 9d27e7fd-4626-5a36-a509-abb526388931 -->
- [ ] Nysa/Nysa-3 Roundtrip und Match-Rendering <!-- 26b6fe9a-6d2d-5716-a278-c615933540e7 -->
- [ ] Keine Änderung autoritativer Simulation <!-- 48fa2f04-6e36-55d0-83f4-a4dd5bad5a5e -->
- [ ] Gleiche Silhouetten/Rauch/Sichtbarkeit zwischen Presets <!-- 797af5fc-911f-50ba-a43d-ac811d954cff -->
- [ ] Vorher/Nachher Frame-Time erfassen <!-- 7c96b7c5-afbe-5c79-b8d9-74023e38e50b -->

Planung 05.12.2026; kein Build-, Merge- oder Hardware-Nachweis. Vor Umsetzung Scope und exakten Consumer-Pin abgleichen.

Asset Deep Dive 05.12.2026 · Ergänzung:
AST-09 · Game-Asset-Loading separat über AST-P06; dieser Task besitzt Rendering-Presentation/Scene-Updates. Beide Consumer-Verträge am selben Pin prüfen.

World Deep Dive 06.12.2026 · Ergänzung (WLD, offen):
World Presentation migrations auf gemeinsame RenderWorld/geometry/material/LOD contracts, legacy TRS/lighting/near-far parity erhalten.

**Weitere Teilschritte**

- [ ] World Presentation migrations auf gemeinsame RenderWorld/geometry/material/LOD contracts, legacy TRS/lighting/near-far parity erhalten. <!-- fe6b0f92-8c3c-5d99-8040-39d89547409f -->

`c7c82d17-642c-5a5a-a9f2-da3d595bd45f` · `Nemisis` · `renderer` · `RND-08` · `aaa-plan`
<!-- Nexus 19e6c271-ecd8-55f0-b42a-3445996a1ac2 | 2026-12-05T10:26:56.556Z | 2026-12-06T13:18:24.828Z -->
