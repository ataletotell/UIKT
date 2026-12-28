# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Fixed (UI library prototype, STOR-273)

These fixes change behaviour. See `Docs/PIPELINE_ADDITIONS.md`.

- `UELMTProgressBar` draws the fill colour of a style asset one time, not two times.
- `UELMTTabBar` selects a tab on click and sets `Selected`. A tab index counts `ELMTButton` children only.
- `UELMTFocusPanel` shows its content and focuses the first focusable widget in it.
- `UELMTModal` closes on `Confirm()` and `Cancel()` and stays in its parent.

### Added (STOR-273)

- `UELMTModal`: `Open`, `Close`, `IsOpen`, `GetInitialFocusTarget`, `OnBackRequested`.
- `UELMTButtonStyle`: colour, border, corner radius and padding fields, enabled by `bUseStyleColors`.
- Automation tests (`UIKT.*`).

### Previous additions

All additions are backwards compatible: existing properties, defaults and behaviour are unchanged.

### Added (UI pipeline patches G1, G2, G3, G9, G10)

- **G1 `UELMTButton` states.** `EELMTState` bitflag enum (`Focused, Selected, Locked, New`), `SetStateFlag`, `HasStateFlag`, `GetStateFlags`, `NotifyFocus`, `OnStateChanged(int32 NewFlags)`. `Focused` is driven from the underlying `SButton` focus events (hooked in `RebuildWidget`). `UELMTButtonStyle` gains optional `StateBrushes` (`TMap<EELMTState, FSlateBrush>`, priority Locked > Selected > Focused > New, replaces the Normal brush) and `StateTint`. Empty/white defaults leave visuals unchanged.
- **G2 locked-with-hint.** While `Locked` is set the button stays focusable but activation fires `OnLockedActivated(FText Hint)` (from `LockHint`) instead of `OnClicked`.
- **G3 per-state style resolution.** `UArnawaComponentStyle::StateSuffixRule` (default `.{state}`), `GetBoxForState`, `GetTextForState`, `MakeStateVariantName`; `UArnawaStyleBox/Text::SetState` (+ `StyleState`). Resolution: `variant.state`, then `variant`, then base. New override fields that win over the style on every re-apply: Box `bOverrideColor/ColorOverride`, `bOverridePadding/PaddingOverride`; Text `bOverrideColor/ColorOverride`, `bOverrideFontSize/FontSizeOverride`.
- **G9 `UUiStageImage`** (`Core/Elements/UiStageImage.h/.cpp`): image that shows a placeholder until its render target has been written (`NotifyFrameWritten()`, optional `bPollRenderTime`), with `HasFrame()`, `OnFirstFrame`, `SetStageTarget`, `TestId`.
- **G10 `TestId`** (`FName`, category Testing) on `UArnawaStyleBox`, `UArnawaStyleText` and `UUiStageImage`, same name/type as `UELMTButton::TestId`.

See `Docs/PIPELINE_ADDITIONS.md`.

## [1.1.0] - 2026-06-23

### Changed (UE 5.6 Port)

- **Focus system removed from primitive widget subclasses.** UE 5.6 removed `NativeOnFocusReceived` and `NativeOnFocusLost` from the `UWidget` hierarchy. These virtual methods now exist only on `UUserWidget`. All ELMT classes that inherit from primitive widgets (`USlider`, `UButton`, `UCheckBox`, `UComboBoxString`, `UEditableTextBox`, `UImage`) no longer override focus events.
  - Affected: `ELMTSlider`, `ELMTButton`, `ELMTIconButton`, `ELMTCombo`, `ELMTTextBox`, `ELMTToggle`
- **`ELMTSpinner` lifecycle replaced.** `NativeConstruct`/`NativeDestruct` were `UUserWidget`-only APIs. Auto-play now triggers inside `SynchronizeProperties` (game world only, guarded against re-entry). Cleanup uses `BeginDestroy` instead of `NativeDestruct`.
- **`ELMTFocusPanel` focus delegation simplified.** `UWidget::GetDesiredFocusTarget()` was removed in 5.6. `GetDesiredFocusTarget()` now returns the direct content widget rather than recursing into it. `NativeConstruct` override removed; navigation rules still apply via `SynchronizeProperties`.
- **`CommonButtonStyle.h` include replaced.** Header was renamed/moved in CommonUI for UE 5.6. All includes now use `CommonButtonBase.h` which transitively provides `UCommonButtonStyle`.
- **`ScrollBarStyle` removed from `UScrollBox`.** In UE 5.6, `UScrollBox` no longer exposes a top-level `ScrollBarStyle` property. `ELMTScrollBox` now writes the scroll bar style into `WidgetStyle.VerticalScrollbarStyle` and `WidgetStyle.HorizontalScrollbarStyle`.
- **`ScrollBarStyle` removed from `UComboBoxString`.** No equivalent write-path exists on `FComboBoxStyle`. `ELMTCombo` scroll bar style assignment has been removed; the combo dropdown uses the engine default scroll bar style.
- **Build.cs**: `UMG` and `CommonUI` moved from `PrivateDependencyModuleNames` to `PublicDependencyModuleNames` so that modules depending on UIKT public headers can resolve CommonUI and UMG types without additional setup.

### Known Regressions (UE 5.6)

- Gamepad/keyboard **focus visual feedback** is inactive for all primitive widget subclasses (handle tint on `ELMTSlider`, simulated hover on `ELMTButton`/`ELMTIconButton`/`ELMTCombo`, style swap on `ELMTToggle`, background change on `ELMTTextBox`). These require a Slate-level delegate approach to re-implement under the new API.
- `ELMTFocusPanel::bAutoFocusFirstChild` no longer triggers automatically on widget construction (no `NativeConstruct` hook available on `UContentWidget`). Call `FocusFirstChild()` explicitly from the owning `UUserWidget::NativeConstruct` instead.

## [1.0.0] - 2026-04-18
### Added
- **ELMT Widget Suite**: Modular set of enhanced UMG widgets including `ELMTCombo`, `ELMTProgressBar`, and `ELMTRichText`.
- **Animated Texture Support**: Custom decoding system for `GIF` and `WebP` formats in UMG.
- **Common UI Integration**: Deep integration with Epic's Common UI for cross-platform input and styling.
- **Modular Styling System**: Centralized "Theme" support for global aesthetic updates across all `ELMT` components.
- **Asynchronous Decoding**: Performance-optimized background decoding for animated UI assets.
- **Custom DPI Scaling**: Advanced DPI curve implementation for desktop-style app behavior.
- **Documentation**: Professional technical overview and walkthrough guides.

### Changed
- Refined `ELMTRichText` to support dynamic style overrides and project-wide typography settings.
- Standardized plugin structure for Unreal Engine 5.6 compatibility.
